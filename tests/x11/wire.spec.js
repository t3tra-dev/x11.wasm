// @ts-check
const { expect, test } = require("@playwright/test");

for (const littleEndian of [true, false]) {
  test(`X11 byte stream handles fragments, grabs and serials (${littleEndian ? "LSB" : "MSB"})`, async ({ page }) => {
    await page.goto("/");
    await page.addScriptTag({ url: "/x11-server.js" });
    const result = await page.evaluate(async (le) => {
      const server = await /** @type {any} */ (window).createX11Server();
      const a = server.openX11Connection();
      const b = server.openX11Connection();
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
      const rejected = server.openX11Connection();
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
  await page.addScriptTag({ url: "/x11-server.js" });
  const values = await page.evaluate(async () => {
    const server = await /** @type {any} */ (window).createX11Server();
    const client = server.openX11Connection();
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
