// @ts-check
const { expect, test } = require("@playwright/test");

for (const littleEndian of [true, false]) {
  test(`X11 byte stream handles fragments, grabs and serials (${littleEndian ? "LSB" : "MSB"})`, async ({ page }) => {
    await page.goto("/");
    const result = await page.evaluate(async (le) => {
      const { createX11Server } = await import(new URL("/index.js", location.href).href);
      const server = await createX11Server();
      const a = server.openConnection();
      const b = server.openConnection();
      const bytes = (n) => new Uint8Array(n);
      const view = (p) => new DataView(p.buffer, p.byteOffset, p.byteLength);
      const setup = bytes(12);
      setup[0] = le ? 108 : 66;
      view(setup).setUint16(2, 11, le);
      const read = (c) => {
        const data = bytes(c.pending);
        c.readInto(data, 0, 5);
        c.readInto(data, 5, Math.max(0, data.length - 5));
        return data;
      };
      const req = (opcode, size, arg = 0) => {
        const p = bytes(size);
        p[0] = opcode;
        view(p).setUint16(2, size / 4, le);
        if (size >= 8) view(p).setUint32(4, arg, le);
        return p;
      };
      a.write(setup.subarray(0, 11));
      const partial = a.pending;
      a.write(setup.subarray(11));
      b.write(setup);
      const sa = read(a), sb = read(b);
      const base = view(sa).getUint32(12, le);
      const firstScreen = 40 + ((view(sa).getUint16(24, le) + 3) & ~3) + 8 * sa[29];
      const root = view(sa).getUint32(firstScreen, le);
      const id = base + 15;
      const create = req(53, 16, id);
      create[1] = 1;
      view(create).setUint32(8, root, le);
      view(create).setUint16(12, 10, le);
      view(create).setUint16(14, 20, le);
      // A incomplete request and an active server grab both defer visibility.
      a.write(create.subarray(0, 12));
      b.write(req(14, 8, id));
      const absent = read(b);
      a.write(create.subarray(12));
      a.write(req(36, 4));
      b.write(req(14, 8, id));
      const blocked = b.pending;
      const wake = b.waitReadable();
      a.write(req(37, 4));
      await wake;
      const geometry = read(b);
      b.write(create);
      const badId = read(b);
      const batch = bytes(12);
      batch.set(req(43, 4));
      batch.set(req(126, 4), 4);
      batch.set(req(14, 4), 8);
      b.write(batch);
      const packets = read(b);
      const serial = (p, start = 0) => view(p).getUint16(start + 2, le);
      const noops = bytes(65536 * 4);
      for (let i = 0; i < noops.length; i += 4) noops.set(req(127, 4), i);
      b.write(noops);
      a.write(req(36, 4));
      b.write(req(43, 4));
      a.close();
      const afterClose = read(b);
      b.close();
      const rejected = server.openConnection();
      view(setup).setUint16(2, 10, le);
      rejected.write(setup);
      const failure = read(rejected);
      const disconnected = rejected.closed;
      rejected.close();
      return {
        partial, success: sa[0], independent: base !== view(sb).getUint32(12, le),
        blocked, absent: [absent[1], serial(absent)], size: [view(geometry).getUint16(16, le),
          view(geometry).getUint16(18, le)], serial: serial(geometry),
        duplicate: [badId[1], badId[10], serial(badId)],
        batch: [packets[0], packets[33], packets[42], packets[65], packets[74]],
        afterClose: [afterClose[0], serial(afterClose)], disconnected, failure: failure[0],
      };
    }, littleEndian);
    expect(result).toEqual({
      partial: 0, success: 1, independent: true, blocked: 0, absent: [9, 1], size: [10, 20],
      serial: 2, duplicate: [14, 53, 3], batch: [1, 1, 126, 16, 14],
      afterClose: [1, 7], disconnected: true, failure: 0,
    });
  });
}

test("wire clients preserve binary atoms, property lengths and synthetic event payloads", async ({ page }) => {
  await page.goto("/");
  const values = await page.evaluate(async () => {
    const { createX11Server } = await import(new URL("/index.js", location.href).href);
    const server = await createX11Server();
    const client = server.openConnection();
    const send = (op, length, words = {}) => {
      const bytes = new Uint8Array(length);
      const view = new DataView(bytes.buffer);
      bytes[0] = op;
      view.setUint16(2, length / 4, true);
      for (const [offset, value] of Object.entries(words))
        view.setUint32(Number(offset), value, true);
      return bytes;
    };
    const read = () => {
      const bytes = new Uint8Array(client.pending);
      client.readInto(bytes);
      return new DataView(bytes.buffer);
    };
    client.write(Uint8Array.of(108, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0));
    const setup = read(), win = setup.getUint32(12, true) + 7;
    const firstScreen = 40 + ((setup.getUint16(24, true) + 3) & ~3) + 8 * setup.getUint8(29);
    const root = setup.getUint32(firstScreen, true);
    const name = send(16, 12, { 4: 3 });
    name.set([84, 0, 65], 8);
    client.write(name);
    const atom = read().getUint32(8, true);
    client.write(send(17, 8, { 4: atom }));
    const reply = read();
    const create = send(1, 32, { 4: win, 8: root, 16: (10 << 16) + 10 });
    client.write(create);
    const prop = send(18, 28, { 4: win, 8: atom, 12: 31, 16: 8, 20: 3 });
    prop.set([255, 0, 1], 24);
    client.write(prop);
    client.write(send(20, 24, { 4: win, 8: atom, 20: 0xffffffff }));
    const property = read();
    const event = send(25, 44, { 4: win, 16: root, 20: atom, 24: 0x12345678 });
    event[12] = 33;  // ClientMessage
    event[13] = 32;
    client.write(event);
    const synthetic = read();
    client.close();
    return {
      name: Array.from(new Uint8Array(reply.buffer, 32, reply.getUint16(8,true))),
      property: Array.from(new Uint8Array(property.buffer, 32, property.getUint32(16, true))),
      synthetic: [synthetic.getUint8(0), synthetic.getUint32(4, true) === root,
        synthetic.getUint32(12, true)],
    };
  });
  expect(values).toEqual({ name: [84, 0, 65], property: [255, 0, 1], synthetic: [161, true, 0x12345678] });
});

for (const senderLSB of [true, false]) {
  const direction = senderLSB ? "LSB to MSB" : "MSB to LSB";
  test(`ClientMessage preserves all payload values from ${direction}`, async ({ page }) => {
    await page.goto("/");
    const payload = Array.from({ length: 20 }, (_, i) => 0x80 + i);
    const received = await page.evaluate(async ({ senderLSB, payload }) => {
      const { createX11Server } = await import(new URL("/index.js", location.href).href);
      const server = await createX11Server();
      function read(connection) {
        const bytes = new Uint8Array(connection.pending);
        connection.readInto(bytes);
        return new DataView(bytes.buffer);
      }
      function open(lsb) {
        const connection = server.openConnection();
        const setup = new Uint8Array(12);
        setup[0] = lsb ? 108 : 66;
        new DataView(setup.buffer).setUint16(2, 11, lsb);
        connection.write(setup);
        const reply = read(connection);
        if (reply.getUint8(0) !== 1) throw new Error("X11 connection setup failed");
        const firstScreen = 40 + ((reply.getUint16(24, lsb) + 3) & ~3) + 8 * reply.getUint8(29);
        return { connection, base: reply.getUint32(12, lsb), root: reply.getUint32(firstScreen, lsb) };
      }

      const receiverLSB = !senderLSB;
      const sender = open(senderLSB);
      const receiver = open(receiverLSB);
      const target = receiver.base + 7;
      const create = new DataView(new ArrayBuffer(32));
      create.setUint8(0, 1); // CreateWindow
      create.setUint16(2, 8, receiverLSB);
      create.setUint32(4, target, receiverLSB);
      create.setUint32(8, receiver.root, receiverLSB);
      create.setUint16(16, 10, receiverLSB);
      create.setUint16(18, 10, receiverLSB);
      receiver.connection.write(new Uint8Array(create.buffer));

      const messages = [];
      for (const format of [8, 16, 32]) {
        const send = new DataView(new ArrayBuffer(44));
        send.setUint8(0, 25); // SendEvent to the owner of target (NoEventMask)
        send.setUint16(2, 11, senderLSB);
        send.setUint32(4, target, senderLSB);
        send.setUint8(12, 33); // ClientMessage
        send.setUint8(13, format);
        send.setUint32(16, target, senderLSB);
        send.setUint32(20, 39, senderLSB); // XA_WM_NAME
        new Uint8Array(send.buffer, 24).set(payload);
        sender.connection.write(new Uint8Array(send.buffer));

        const event = read(receiver.connection);
        if (event.byteLength !== 32) throw new Error(`Expected one ClientMessage for format ${format}`);
        messages.push({ type: event.getUint8(0), format: event.getUint8(1),
          window: event.getUint32(4, receiverLSB), atom: event.getUint32(8, receiverLSB),
          bytes: Array.from(new Uint8Array(event.buffer, 12)) });
      }
      sender.connection.close();
      receiver.connection.close();
      return { target, messages };
    }, { senderLSB, payload });

    for (const [i, format] of [8, 16, 32].entries()) {
      const width = format / 8;
      const bytes = [];
      for (let offset = 0; offset < payload.length; offset += width) {
        bytes.push(...payload.slice(offset, offset + width).reverse());
      }
      expect(received.messages[i]).toEqual({ type: 0x80 | 33, format, window: received.target, atom: 39, bytes });
    }
  });
}

test("GC tiles and fonts survive owner close and reuse of freed XIDs", async ({ page }) => {
  await page.goto("/");
  const result = await page.evaluate(async () => {
    const { createX11Server } = await import(new URL("/index.js", location.href).href);
    const server = await createX11Server();
    function read(client) {
      const bytes = new Uint8Array(client.pending);
      client.readInto(bytes);
      return new DataView(bytes.buffer);
    }
    function open() {
      const client = server.openConnection();
      client.write(Uint8Array.of(108, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0));
      const setup = read(client);
      const firstScreen = 40 + ((setup.getUint16(24, true) + 3) & ~3) + 8 * setup.getUint8(29);
      return { client, root: setup.getUint32(firstScreen, true), base: setup.getUint32(12, true) };
    }
    function send(client, opcode, argument, ...words) {
      const packet = new DataView(new ArrayBuffer(4 + words.length * 4));
      packet.setUint8(0, opcode);
      packet.setUint8(1, argument);
      packet.setUint16(2, packet.byteLength / 4, true);
      words.forEach((word, index) => packet.setUint32(4 + 4 * index, word, true));
      client.write(new Uint8Array(packet.buffer));
    }
    const owner = open(), user = open();
    function openFont(client, id, name) {
      const encoded = new TextEncoder().encode(name);
      const packet = new Uint8Array(12 + ((encoded.length + 3) & ~3));
      const view = new DataView(packet.buffer);
      packet[0] = 45; // OpenFont
      view.setUint16(2, packet.length / 4, true);
      view.setUint32(4, id, true);
      view.setUint16(8, encoded.length, true);
      packet.set(encoded, 12);
      client.write(packet);
    }
    function fontAscent(client, id) {
      send(client, 47, 0, id); // QueryFont accepts either a Font or a GContext.
      return read(client).getInt16(52, true);
    }
    const tile = owner.base + 1, painter = owner.base + 2, font = owner.base + 3;
    const target = user.base + 1, first = user.base + 2, copy = user.base + 3;
    const oneByOne = 0x00010001, twoByOne = 0x00010002;
    const fillStyle = 1 << 8, gcTile = 1 << 10, foreground = 1 << 2;
    const tiled = 1, gcFont = 1 << 14;
    openFont(owner.client, font, "-browser-helvetica-medium-r-normal--12-0-0-0-p-0-iso8859-1");
    const small = fontAscent(owner.client, font);
    send(owner.client, 53, 24, tile, owner.root, oneByOne); // CreatePixmap
    send(owner.client, 55, 0, painter, tile, foreground, 0x123456); // CreateGC
    send(owner.client, 70, 0, tile, painter, 0, oneByOne); // PolyFillRectangle
    send(user.client, 53, 24, target, user.root, twoByOne);
    send(user.client, 55, 0, first, target, fillStyle | gcTile | gcFont, tiled, tile, font);
    send(user.client, 55, 0, copy, target, 0);
    send(owner.client, 54, 0, tile); // FreePixmap
    send(user.client, 56, 0, first, gcTile, tile); // ChangeGC with freed XID
    const error = read(user.client);
    send(owner.client, 46, 0, font); // CloseFont
    send(user.client, 56, 0, first, gcFont, font);
    const fontError = read(user.client);
    openFont(owner.client, font, "-browser-helvetica-medium-r-normal--24-0-0-0-p-0-iso8859-1");
    const large = fontAscent(owner.client, font);

    send(owner.client, 53, 24, tile, owner.root, oneByOne); // Reuse the same XID.
    send(owner.client, 56, 0, painter, foreground, 0xabcdef);
    send(owner.client, 70, 0, tile, painter, 0, oneByOne);
    send(user.client, 57, 0, first, copy, fillStyle | gcTile | gcFont); // CopyGC retains the original resources.
    send(user.client, 56, 0, first, gcTile, tile); // Resolve the new tile by its public XID.
    send(user.client, 56, 0, first, gcFont, font);
    owner.client.close();
    const copied = fontAscent(user.client, copy), changed = fontAscent(user.client, first);
    send(user.client, 70, 0, target, first, 1, oneByOne);
    send(user.client, 60, 0, first); // FreeGC
    send(user.client, 70, 0, target, copy, 0, oneByOne);
    send(user.client, 73, 2, target, 0, twoByOne, 0xffffff); // GetImage, ZPixmap
    const image = read(user.client);
    user.client.close();
    return { error: [error.getUint8(0), error.getUint8(1), error.getUint8(10)],
      fontError: [fontError.getUint8(0), fontError.getUint8(1), fontError.getUint8(10)],
      small, large, copied, changed,
      pixels: [image.getUint32(32, true), image.getUint32(36, true)] };
  });
  expect(result.error).toEqual([0, 4, 56]); // BadPixmap, ChangeGC
  expect(result.fontError).toEqual([0, 7, 56]); // BadFont, ChangeGC
  expect(result.pixels).toEqual([0x123456, 0xabcdef]);
  expect(result.small).toBeLessThan(result.large);
  expect(result.copied).toBe(result.small);
  expect(result.changed).toBe(result.large);
});

for (const littleEndian of [true, false]) {
  test(`indexed colormap wire replies and allocation errors (${littleEndian ? "LSB" : "MSB"})`, async ({ page }) => {
    await page.goto("/");
    const result = await page.evaluate(async le => {
      const { createX11Server } = await import(new URL("/index.js", location.href).href);
      const server = await createX11Server({ screens: [{ root: document.body, defaultVisual: "PseudoColor" }] });
      const client = server.openConnection();
      function request(opcode, size) {
        const packet = new DataView(new ArrayBuffer(size));
        packet.setUint8(0, opcode);
        packet.setUint16(2, size / 4, le);
        return packet;
      }
      function send(view) { client.write(new Uint8Array(view.buffer)); }
      function read() {
        const bytes = new Uint8Array(client.pending);
        client.readInto(bytes);
        return new DataView(bytes.buffer);
      }
      const prefix = new DataView(new ArrayBuffer(12));
      prefix.setUint8(0, le ? 108 : 66);
      prefix.setUint16(2, 11, le);
      send(prefix);
      const setup = read();
      const rootOffset = 40 + ((setup.getUint16(24, le) + 3) & ~3) + 8 * setup.getUint8(29);
      const cmap = setup.getUint32(12, le) + 1;
      const create = request(78, 16); // CreateColormap, AllocNone
      create.setUint32(4, cmap, le);
      create.setUint32(8, setup.getUint32(rootOffset, le), le);
      create.setUint32(12, setup.getUint32(rootOffset + 32, le), le);
      send(create);

      const planes = request(87, 16); // AllocColorPlanes
      planes.setUint32(4, cmap, le);
      planes.setUint16(8, 2, le);
      for (const off of [10, 12, 14]) planes.setUint16(off, 1, le);
      send(planes);
      const planeReply = read();
      const masks = [12, 16, 20].map(off => planeReply.getUint32(off, le));
      const bases = [32, 36].map(off => planeReply.getUint32(off, le));
      const union = masks.reduce((a, b) => a | b, 0);
      const free = request(88, 20); // FreeColors
      free.setUint32(4, cmap, le);
      free.setUint32(8, union, le);
      bases.forEach((base, i) => free.setUint32(12 + 4 * i, base, le));
      send(free);

      const cells = request(86, 12); // AllocColorCells, allocating the entire 8-bit palette
      cells.setUint32(4, cmap, le);
      cells.setUint16(8, 64, le);
      cells.setUint16(10, 2, le);
      send(cells);
      const cellReply = read();
      const mask1 = cellReply.getUint32(32 + 4 * 64, le), mask2 = cellReply.getUint32(36 + 4 * 64, le);
      const allocated = new Set();
      for (let i = 0; i < 64; ++i) {
        const base = cellReply.getUint32(32 + 4 * i, le);
        for (const subset of [0, mask1, mask2, mask1 | mask2]) allocated.add(base | subset);
      }

      const pixel = cellReply.getUint32(32, le);
      const store = request(89, 20); // StoreColors
      store.setUint32(4, cmap, le);
      store.setUint32(8, pixel, le);
      [0x1111, 0x7777, 0xeeee].forEach((channel, i) => store.setUint16(12 + 2 * i, channel, le));
      store.setUint8(18, 0xff); // All three channels, with the five unused bits set.
      send(store);
      const query = request(91, 12); // QueryColors
      query.setUint32(4, cmap, le);
      query.setUint32(8, pixel, le);
      send(query);
      const color = read();

      function namedError(name) {
        const text = new TextEncoder().encode(name);
        const named = request(85, 12 + ((text.length + 3) & ~3)); // AllocNamedColor
        named.setUint32(4, cmap, le);
        named.setUint16(8, text.length, le);
        new Uint8Array(named.buffer, 12).set(text);
        send(named);
        const error = read();
        return [error.getUint8(0), error.getUint8(1), error.getUint8(10)];
      }
      const errors = [namedError("red"), namedError("no-such-color")];
      client.close();
      return {
        planes: [planeReply.getUint8(0), planeReply.getUint32(4, le), planeReply.getUint16(8, le)],
        masksValid: new Set(masks).size === 3 && masks.every(m => m && !(m & (m - 1))),
        basesValid: bases[0] !== bases[1] && bases.every(pixel => !(pixel & union)),
        cells: [cellReply.getUint8(0), cellReply.getUint32(4, le), cellReply.getUint16(8, le),
          cellReply.getUint16(10, le), allocated.size, Math.max(...allocated)],
        rgb: [32, 34, 36].map(off => color.getUint16(off, le)),
        errors,
      };
    }, littleEndian);
    expect(result).toEqual({ planes: [1, 2, 2], masksValid: true, basesValid: true,
      cells: [1, 66, 64, 2, 256, 255], rgb: [0x1111, 0x7777, 0xeeee], errors: [[0, 11, 85], [0, 15, 85]] });
  });
}

test("an indexed wire window preserves its visual and pixels and enforces reparent depth rules", async ({ page }) => {
  await page.goto("/");
  const result = await page.evaluate(async () => {
    const { createX11Server } = await import(new URL("/index.js", location.href).href);
    const server = await createX11Server();
    const client = server.openConnection();
    const read = () => {
      const data = new Uint8Array(client.pending);
      client.readInto(data);
      return new DataView(data.buffer);
    };
    const send = (opcode, detail, ...words) => {
      const bytes = new Uint8Array(4 + words.length * 4);
      const view = new DataView(bytes.buffer);
      bytes[0] = opcode;
      bytes[1] = detail;
      view.setUint16(2, bytes.length / 4, true);
      words.forEach((word, i) => view.setUint32(4 + i * 4, word, true));
      client.write(bytes);
    };
    const setupRequest = new Uint8Array(12);
    setupRequest[0] = 108;
    setupRequest[2] = 11;
    client.write(setupRequest);
    const setup = read();
    const base = setup.getUint32(12, true);
    const screen = 40 + ((setup.getUint16(24, true) + 3) & ~3) + 8 * setup.getUint8(29);
    const root = setup.getUint32(screen, true);
    let visual = 0, position = screen + 40;
    for (let i = 0; i < setup.getUint8(screen + 39); i++) {
      const depth = setup.getUint8(position);
      const count = setup.getUint16(position + 2, true);
      position += 8;
      for (let j = 0; j < count; j++, position += 24) {
        if (depth === 8 && setup.getUint8(position + 4) === 3)
          visual = setup.getUint32(position, true); // PseudoColor
      }
    }
    if (!visual) throw new Error("Setup did not advertise an 8-bit PseudoColor visual");
    const map = base + 1, windowId = base + 2, gc = base + 3;
    send(78, 1, map, root, visual); // CreateColormap AllocAll
    send(1, 8, windowId, root, 0, 2 | (1 << 16), 1 << 16, visual,
         (1 << 3) | (1 << 13), 0, map); // CreateWindow with border pixel and colormap
    send(8, 0, windowId); // MapWindow
    send(55, 0, gc, windowId, 0); // CreateGC
    send(72, 2, windowId, gc, 2 | (1 << 16), 0, 8 << 8, 0xf227); // PutImage ZPixmap
    send(73, 2, windowId, 0, 2 | (1 << 16), 0xffffffff); // GetImage
    const reply = read();

    // ParentRelative restricts reparenting across depths until replaced by a solid background.
    const child = base + 4;
    send(1, 0, child, root, 0, 1 | (1 << 16), 1 << 16, 0, 1, 1);
    send(7, 0, child, windowId, 0);
    const rejected = read();
    send(2, 0, child, 1 << 1, 0);
    send(7, 0, child, windowId, 0);
    send(15, 0, child); // QueryTree
    const tree = read();
    client.close();
    return [reply.getUint8(0), reply.getUint8(1), reply.getUint32(8, true) === visual,
            reply.getUint8(32), reply.getUint8(33), rejected.getUint8(1),
            tree.getUint8(0) === 1 && tree.getUint32(12, true) === windowId];
  });
  expect(result).toEqual([1, 8, true, 0x27, 0xf2, 8, true]);
});

for (const littleEndian of [true, false]) {
  test(`XI discovery describes the wire devices and their classes (${littleEndian ? "LSB" : "MSB"})`, async ({ page }) => {
    await page.goto("/");
    const result = await page.evaluate(async (le) => {
      const { createX11Server } = await import(new URL("/index.js", location.href).href);
      const server = await createX11Server();
      const client = server.openConnection();
      const view = (bytes) => new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
      const read = () => {
        const data = new Uint8Array(client.pending);
        client.readInto(data);
        return data;
      };
      const write = (major, minor, size) => {
        const p = new Uint8Array(size);
        p[0] = major;
        p[1] = minor;
        view(p).setUint16(2, size / 4, le);
        return p;
      };
      const exchange = (request) => { client.write(request); return read(); };
      const setup = new Uint8Array(12);
      setup[0] = le ? 108 : 66;
      view(setup).setUint16(2, 11, le);
      exchange(setup);
      const names = exchange(write(99, 0, 4));
      const extensions = [];
      const decoder = new TextDecoder();
      for (let offset = 32, i = 0; i < names[1]; ++i) {
        const len = names[offset++];
        extensions.push(decoder.decode(names.subarray(offset, offset + len)));
        offset += len;
      }
      const query = (name) => {
        const chars = new TextEncoder().encode(name);
        const p = write(98, 0, 8 + ((chars.length + 3) & ~3));
        view(p).setUint16(4, chars.length, le);
        p.set(chars, 8);
        return exchange(p);
      };
      const absent = query("XInputExtension\x00suffix")[8];
      const [, opcode, eventBase, errorBase] = query("XInputExtension").slice(8);
      const packet = exchange(write(opcode, 2, 4));
      const devices = [];
      let offset = 32 + 8 * packet[8];
      for (let i = 0; i < packet[8]; ++i) {
        const header = 32 + i * 8;
        const classes = [];
        for (let c = 0; c < packet[header + 5]; ++c) {
          const kind = packet[offset], length = packet[offset + 1];
          if (length < 2 || offset + length > packet.length) throw Error("invalid XI device class");
          if (kind === 0) {
            classes.push(["keys", packet[offset + 2], packet[offset + 3], view(packet).getUint16(offset + 4, le)]);
          } else if (kind === 1) {
            classes.push(["buttons", view(packet).getUint16(offset + 2, le)]);
          } else if (kind === 2) {
            classes.push(["axes", packet[offset + 2], length]);
          }
          offset += length;
        }
        devices.push({ id: packet[header + 4], use: packet[header + 6], classes, name: "" });
      }
      for (const device of devices) {
        const length = packet[offset++];
        device.name = decoder.decode(packet.subarray(offset, offset + length));
        offset += length;
      }
      const keyboard = devices.find((device) => device.use === 2 && device.classes[0]?.[0] === "keys");
      if (!keyboard) throw Error("extension keyboard missing");
      const request = write(opcode, 3, 8);
      request[4] = keyboard.id;
      const open = exchange(request);
      const unknown = exchange(write(opcode, 250, 4));
      client.close();
      return { listed: extensions.includes("XInputExtension"), absent,
        replyType: packet[1], openType: open[1], keysEvent: open[33] - eventBase,
        error: [unknown[1], unknown[10] === opcode, view(unknown).getUint16(8, le)],
        errorBase: errorBase > 0, classes: devices.filter((d) => d.use === 2).map((d) => [d.name, d.classes]) };
    }, littleEndian);
    expect(result).toEqual({ listed: true, absent: 0, replyType: 2, openType: 3, keysEvent: 1,
      error: [1, true, 250], errorBase: true, classes: [
        ["Browser pointer", [["buttons", 5], ["axes", 2, 32]]],
        ["Browser keyboard", [["keys", 8, 255, 248]]],
      ] });
  });
}

for (const le of [true, false]) {
  test(`XTEST preserves input state and delays only its issuing connection (${le ? "LSB" : "MSB"})`, async ({page}) => {
    await page.goto("/");
    const result = await page.evaluate(async (le) => {
      const { createX11Server } = await import(new URL("index.js", location.href).href);
      const screens = [0, 1].map(() => {
        const root = document.createElement("div");
        root.style.cssText = "width:320px;height:240px";
        document.body.appendChild(root);
        return { root };
      });
      const server = await createX11Server({ screens });
      const view = (bytes) => new DataView(bytes.buffer);
      const packet = (op, length, data = 0) => {
        const bytes = new Uint8Array(length);
        bytes[0] = op; bytes[1] = data;
        view(bytes).setUint16(2, length / 4, le);
        return bytes;
      };
      const read = (client) => {
        const bytes = new Uint8Array(client.pending);
        client.readInto(bytes);
        return view(bytes);
      };
      const setup = new Uint8Array(12);
      setup[0] = le ? 108 : 66;
      view(setup).setUint16(2, 11, le);
      const input = server.openConnection(), watch = server.openConnection();
      input.write(setup); watch.write(setup);
      const inputSetup = read(input);
      const firstScreen = 40 + ((inputSetup.getUint16(24, le) + 3) & ~3) + 8 * inputSetup.getUint8(29);
      const root = inputSetup.getUint32(firstScreen, le);
      read(watch);
      const query = packet(98, 16);
      view(query).setUint16(4, 5, le);
      query.set(new TextEncoder().encode("XTEST"), 8);
      input.write(query);
      const extension = read(input);
      const xtest = extension.getUint8(9);
      const version = packet(xtest, 8);
      input.write(version);
      const v = read(input);
      const fake = (type, detail, delay = 0, x = 0, y = 0) => {
        const p = packet(xtest, 36, 2);
        p[4] = type; p[5] = detail;
        view(p).setUint32(8, delay, le);
        view(p).setInt16(24, x, le); view(p).setInt16(26, y, le);
        return p;
      };
      const pointer = packet(38, 8);
      view(pointer).setUint32(4, root, le);
      const mask = (d) => d.getUint16(24, le);
      input.write(fake(6, 0, 0, 45, 80));
      input.write(fake(6, 1, 0, 9, -10));
      input.write(fake(4, 1, 70));
      input.write(pointer);
      const blocked = input.pending;
      watch.write(pointer);
      const first = read(watch);
      await input.waitReadable();
      const next = read(input);
      input.write(fake(5, 1));
      input.write(fake(2, 65));
      input.write(packet(44, 4));
      const keys = read(input).getUint8(8 + (65 >> 3));
      input.write(fake(3, 65));
      input.write(fake(2, 1));
      const error = read(input);
      const control = packet(xtest, 8, 3);
      control[4] = 1;
      input.write(control);
      watch.write(packet(36, 4));
      input.write(pointer);
      const independent = read(input);
      control[4] = 0; input.write(control);
      input.write(pointer);
      const grabbed = input.pending;
      watch.write(packet(37, 4));
      const resumed = read(input);
      input.write(packet(130, 4)); // BIG-REQUESTS Enable
      if (read(input).getUint32(8, le) <= 65535) throw Error("missing extended request support");
      const otherRoot = Number(screens[1].root.dataset.x11WasmXid);
      const motion = fake(6, 0, 40, 29, 19);
      view(motion).setUint32(12, otherRoot, le);
      const long = new Uint8Array(40);
      long.set(motion.subarray(0, 2)); long.set(motion.subarray(4), 8);
      view(long).setUint32(4, long.length / 4, le);
      input.write(long);
      input.write(fake(6, 1, 0, 3, -4)); // stay on the current screen
      input.write(fake(4, 2));
      input.write(pointer);
      const extendedBlocked = input.pending;
      await input.waitReadable();
      const moved = read(input);
      input.write(fake(5, 2));
      input.write(fake(6, 0, 15, 200, 300));
      input.close();
      await new Promise(resolve => setTimeout(resolve, 25));
      watch.write(pointer);
      const afterClose = read(watch);
      watch.close();
      return {
        extension: [extension.getUint8(8), xtest, extension.getUint8(10), extension.getUint8(11)],
        version: [v.getUint8(1), v.getUint16(8, le)],
        pointer: [first.getInt16(16, le), first.getInt16(18, le), mask(first), mask(next)],
        blocked, keys, error: [error.getUint8(1), error.getUint32(4, le),
          error.getUint16(8, le), error.getUint8(10)],
        grab: [mask(independent), grabbed, resumed.getUint8(0)],
        extended: [extendedBlocked, moved.getUint8(1), moved.getUint32(8, le) === otherRoot,
          moved.getInt16(16, le), moved.getInt16(18, le), mask(moved)], afterClose: afterClose.getInt16(16, le),
      };
    }, le);
    expect(result).toEqual({
      extension: [1, 133, 0, 0], version: [2, 2], pointer: [54, 70, 0, 256],
      blocked: 0, keys: 2, error: [2, 1, 2, 133], grab: [0, 0, 1], extended: [0, 0, true, 32, 15, 512], afterClose: 32,
    });
  });
}

for (const configuration of ["LSB", "MSB", "XTEST + XI", "XI + XTEST"]) {
  test(`XTEST decodes XI1 valuators and validates device classes (${configuration})`, async ({page}) => {
    await page.goto("/");
    const result = await page.evaluate(async configuration => {
      const le = configuration !== "MSB";
      let server;
      if (configuration.includes("+")) {
        const { createX11Server } = await import(new URL("core.js", location.href).href);
        const { xinput } = await import(new URL("extensions/xinput.js", location.href).href);
        const { xtest } = await import(new URL("extensions/xtest.js", location.href).href);
        server = await createX11Server({ extensions: configuration.startsWith("XI +") ? [xinput, xtest] : [xtest, xinput] });
      } else {
        const { createX11Server } = await import(new URL("index.js", location.href).href);
        server = await createX11Server();
      }
      const client = server.openConnection();
      const send = (p) => client.write(new Uint8Array(p.buffer));
      const read = () => {
        const bytes = new Uint8Array(client.pending);
        client.readInto(bytes);
        return new DataView(bytes.buffer);
      };
      const packet = (opcode, minor, length) => {
        const p = new DataView(new ArrayBuffer(length));
        p.setUint8(0, opcode); p.setUint8(1, minor); p.setUint16(2, length / 4, le);
        return p;
      };
      const setup = new DataView(new ArrayBuffer(12));
      setup.setUint8(0, le ? 108 : 66); setup.setUint16(2, 11, le);
      send(setup); read();
      function extension(name) {
        const p = packet(98, 0, 8 + Math.ceil(name.length / 4) * 4);
        p.setUint16(4, name.length, le);
        new Uint8Array(p.buffer).set(new TextEncoder().encode(name), 8);
        send(p);
        return read();
      }
      const xi = extension("XInputExtension");
      const opcode = xi.getUint8(9), event = xi.getUint8(10), errorBase = xi.getUint8(11);
      const xtest = extension("XTEST").getUint8(9);
      send(packet(opcode, 2, 4));
      const list = read();
      let pointer = 0;
      for (let i = 0; i < list.getUint8(8); i++) {
        const at = 32 + i * 8;
        if (list.getUint8(at + 6) === 2 && pointer === 0) pointer = list.getUint8(at + 4);
      }
      const open = packet(opcode, 3, 8);
      open.setUint8(4, pointer); send(open); read();
      const mode = packet(opcode, 5, 8);
      mode.setUint8(4, pointer); mode.setUint8(5, 1); send(mode); read();
      function motion(detail, firstAxis, values) {
        const p = packet(xtest, 2, 68);
        p.setUint8(4, event + 5); p.setUint8(5, detail); p.setUint8(35, pointer | 128);
        p.setUint8(36, event); p.setUint8(37, pointer);
        p.setUint8(42, values.length); p.setUint8(43, firstAxis);
        values.forEach((v, i) => p.setInt32(44 + 4 * i, v, le));
        send(p);
      }
      motion(0, 0, [123, 87]);
      motion(1, 1, [-52]);
      const snapshot = packet(opcode, 30, 8);
      snapshot.setUint8(4, pointer); send(snapshot);
      const state = read(), axes = [];
      for (let i = 0, at = 32; i < state.getUint8(8); i++, at += state.getUint8(at + 1)) {
        if (state.getUint8(at) === 2)
          axes.push(state.getInt32(at + 4, le), state.getInt32(at + 8, le));
      }
      motion(0, 1, [7, 8]);
      const range = read();
      const bad = packet(xtest, 2, 36);
      bad.setUint8(35, pointer); bad.setUint8(4, event + 8); send(bad);
      const proximity = read();
      bad.setUint8(35, 127); send(bad);
      const device = read();
      client.close();
      return {axes, range: [range.getUint8(1), range.getUint16(8, le)],
        proximity: [proximity.getUint8(1), proximity.getUint32(4, le) === event + 8],
        device: [device.getUint8(1) === errorBase, device.getUint32(4, le)]};
    }, configuration);
    expect(result).toEqual({ axes: [123, 35], range: [2, 2],
      proximity: [2, true], device: [true, 127] });
  });
}

test("a server grab orders a disconnected client's queued requests before its close-down", async ({ page }) => {
  await page.goto("/");
  const result = await page.evaluate(async () => {
    const { createX11Server } = await import(new URL("/index.js", location.href).href);
    const server = await createX11Server();
    function open() {
      const stream = server.openConnection();
      function read() {
        const bytes = new Uint8Array(stream.pending);
        stream.readInto(bytes);
        return new DataView(bytes.buffer);
      }
      function send(p) { stream.write(new Uint8Array(p.buffer)); }
      const setup = new DataView(new ArrayBuffer(12));
      setup.setUint8(0, 108);
      setup.setUint16(2, 11, true);
      send(setup);
      const reply = read();
      const rootOffset = 40 + ((reply.getUint16(24, true) + 3) & ~3) + 8 * reply.getUint8(29);
      return { stream, read, send, base: reply.getUint32(12, true), root: reply.getUint32(rootOffset, true) };
    }
    function request(op, len, id) {
      const p = new DataView(new ArrayBuffer(len));
      p.setUint8(0, op);
      p.setUint16(2, len / 4, true);
      if (len >= 8) p.setUint32(4, id, true);
      return p;
    }

    const grabber = open(), victim = open(), pixmap = victim.base + 1;
    const create = request(53, 16, pixmap);
    create.setUint8(1, 1);
    create.setUint32(8, victim.root, true);
    create.setUint16(12, 7, true);
    create.setUint16(14, 8, true);
    victim.send(create);
    grabber.send(request(36, 4)); // GrabServer
    const prop = request(18, 28, victim.root); // ChangeProperty
    prop.setUint32(8, 39, true); // XA_WM_NAME
    prop.setUint32(12, 31, true); // XA_STRING
    prop.setUint8(16, 8);
    prop.setUint32(20, 1, true);
    prop.setUint8(24, 65);
    victim.send(prop);
    const closeWake = victim.stream.waitReadable();
    victim.stream.close();
    await closeWake;

    const get = request(20, 24, grabber.root);
    get.setUint32(8, 39, true);
    get.setUint32(20, 1, true);
    grabber.send(get);
    const beforeType = grabber.read().getUint32(8, true);
    grabber.send(request(14, 8, pixmap)); // GetGeometry
    const beforeWidth = grabber.read().getUint16(16, true);
    grabber.send(request(37, 4)); // UngrabServer
    grabber.send(get);
    const afterValue = grabber.read().getUint8(32);
    grabber.send(request(14, 8, pixmap));
    const afterError = grabber.read().getUint8(1);
    grabber.stream.close();
    return { beforeType, beforeWidth, afterValue, afterError };
  });
  expect(result).toEqual({ beforeType: 0, beforeWidth: 7, afterValue: 65, afterError: 9 });
});


for (const coreMasks of [false, true]) {
  test(`wire window event masks ${coreMasks ? "reject" : "accept"} the browser wheel bit`, async ({ page }) => {
    await page.goto("/");
    const result = await page.evaluate(async coreMasks => {
      const { createX11Server } = await import(new URL("/index.js", location.href).href);
      const rootElement = document.body.appendChild(document.createElement("div"));
      const server = await createX11Server(coreMasks
        ? { root: rootElement, browserWheelEvents: false } : { root: rootElement });
      const client = server.openConnection();
      const read = () => {
        const bytes = new Uint8Array(client.pending);
        client.readInto(bytes);
        return new DataView(bytes.buffer);
      };
      const send = (opcode, ...words) => {
        const packet = new Uint8Array(4 + words.length * 4);
        const view = new DataView(packet.buffer);
        packet[0] = opcode;
        view.setUint16(2, packet.length / 4, true);
        words.forEach((word, i) => view.setUint32(4 + 4 * i, word, true));
        client.write(packet);
      };
      const readError = () => {
        const reply = read();
        return reply.byteLength ? [reply.getUint8(1), reply.getUint8(10), reply.getUint32(4, true)] : [];
      };
      const setup = new Uint8Array(12);
      setup[0] = 108;
      setup[2] = 11;
      client.write(setup);
      const reply = read();
      const screen = 40 + ((reply.getUint16(24, true) + 3) & ~3) + 8 * reply.getUint8(29);
      const root = reply.getUint32(screen, true), windowId = reply.getUint32(12, true) + 1;
      const eventAttribute = 1 << 11, exposure = 1 << 15, wheel = 1 << 28;
      const create = mask => send(1, windowId, root, 0, 1 | (1 << 16), 0, 0, eventAttribute, mask);
      create(wheel);
      const createError = readError();
      if (coreMasks) create(exposure); // A rejected creation leaves its XID available.
      send(2, windowId, eventAttribute, wheel | exposure);
      const changeError = readError();
      send(3, windowId); // GetWindowAttributes
      const selected = read().getUint32(36, true);
      const scroll = new WheelEvent("wheel", { deltaY: 120, bubbles: true, cancelable: true });
      rootElement.dispatchEvent(scroll);
      client.close();
      return { createError, changeError, selected, intercepted: scroll.defaultPrevented };
    }, coreMasks);
    const wheel = 1 << 28, exposure = 1 << 15;
    expect(result).toEqual(coreMasks
      ? { createError: [2, 1, wheel], changeError: [2, 2, wheel | exposure],
          selected: exposure, intercepted: false }
      : { createError: [], changeError: [], selected: wheel | exposure, intercepted: true });
  });
}
