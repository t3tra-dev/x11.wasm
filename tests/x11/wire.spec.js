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
      const root = view(sa).getUint32(64, le);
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
    const setup = read(), win = setup.getUint32(12, true) + 7, root = setup.getUint32(64, true);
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
        return { connection, base: reply.getUint32(12, lsb), root: reply.getUint32(64, lsb) };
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
