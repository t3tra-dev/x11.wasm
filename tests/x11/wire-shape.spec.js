// @ts-check
const { expect, test } = require("@playwright/test");

for (const littleEndian of [true, false]) {
  test(`SHAPE 1.1 round-trips requests and cross-client events (${littleEndian ? "LSB" : "MSB"})`, async ({ page }) => {
    await page.goto("/");
    const result = await page.evaluate(async (littleEndian) => {
      const { createX11Server } = await import(new URL("/index.js", location.href).href);
      const server = await createX11Server();
      const SHAPE = 131;

      function client(le) {
        const connection = server.openConnection();
        function read() {
          const bytes = new Uint8Array(connection.pending);
          connection.readInto(bytes);
          return new DataView(bytes.buffer);
        }
        function send(packet) { connection.write(new Uint8Array(packet.buffer)); }
        function request(major, minor, size) {
          const p = new DataView(new ArrayBuffer(size));
          p.setUint8(0, major);
          p.setUint8(1, minor);
          p.setUint16(2, size / 4, le);
          return p;
        }
        function shape(minor, size, window) {
          const p = request(SHAPE, minor, size);
          if (window !== undefined) p.setUint32(4, window, le);
          return p;
        }
        function rect(p, i) {
          return [p.getInt16(i, le), p.getInt16(i + 2, le),
            p.getUint16(i + 4, le), p.getUint16(i + 6, le)];
        }
        function rectangles(window, kind) {
          const p = shape(8, 12, window);
          p.setUint8(8, kind);
          send(p);
          const reply = read(), count = reply.getUint32(8, le);
          if (reply.byteLength !== 32 + count * 8 || reply.getUint32(4, le) !== count * 2)
            throw new Error("Invalid GetRectangles reply length");
          return Array.from({length: count}, (_, i) => rect(reply, 32 + 8 * i));
        }
        function selected(window) {
          send(shape(7, 8, window));
          return read().getUint8(1);
        }
        function error(p) {
          send(p);
          const reply = read();
          if (reply.byteLength !== 32 || reply.getUint8(0) !== 0)
            throw new Error("Expected one X11 error packet");
          return [reply.getUint8(1), reply.getUint8(10), reply.getUint16(8, le), reply.getUint32(4, le)];
        }
        const setup = new DataView(new ArrayBuffer(12));
        setup.setUint8(0, le ? 108 : 66);
        setup.setUint16(2, 11, le);
        send(setup);
        const reply = read();
        const rootOffset = 40 + ((reply.getUint16(24, le) + 3) & ~3) + 8 * reply.getUint8(29);
        return {
          connection, le, send, read, request, shape, rect, rectangles, selected, error,
          root: reply.getUint32(rootOffset, le), base: reply.getUint32(12, le),
        };
      }

      const owner = client(littleEndian), observer = client(!littleEndian);
      const le = owner.le, window = owner.base + 1;
      const query = owner.request(98, 0, 16);
      query.setUint16(4, 5, le);
      new Uint8Array(query.buffer, 8, 5).set(new TextEncoder().encode("SHAPE"));
      owner.send(query);
      const info = owner.read();
      const extension = [8, 9, 10, 11].map(i => info.getUint8(i));

      const create = owner.request(1, 0, 32);
      create.setUint32(4, window, le);
      create.setUint32(8, owner.root, le);
      create.setUint16(16, 800, le);
      create.setUint16(18, 600, le);
      owner.send(create);
      owner.send(owner.shape(0, 4));
      const versionReply = owner.read();
      const version = [versionReply.getUint16(8, le), versionReply.getUint16(10, le)];

      const select = observer.shape(6, 12, window);
      select.setUint8(8, 1);
      observer.send(select);
      const selections = [owner.selected(window), observer.selected(window)];
      const set = owner.shape(1, 32);
      set.setUint32(8, window, le);
      set.setInt16(12, -5, le);
      set.setInt16(14, 2, le);
      [-2, 0x101, 9, 2, 22, 0x117, 3, 4].forEach((v, i) => set.setInt16(16 + 2 * i, v, le));
      owner.send(set);
      const notice = observer.read();
      if (notice.byteLength !== 32) throw new Error("Expected a single ShapeNotify");
      const notify = [notice.getUint8(0), notice.getUint8(1), notice.getUint16(2, observer.le),
        notice.getUint32(4, observer.le) === window, ...observer.rect(notice, 8), notice.getUint8(20)];
      select.setUint8(8, 0);
      observer.send(select);
      selections.push(observer.selected(window));
      const bounding = owner.rectangles(window, 0);

      const combine = owner.shape(3, 20);
      combine.setUint8(5, 1); // Set clip from bounding
      combine.setUint32(8, window, le);
      combine.setInt16(12, 3, le);
      combine.setInt16(14, -4, le);
      combine.setUint32(16, window, le);
      owner.send(combine);
      const offset = owner.shape(4, 16);
      offset.setUint8(4, 1);
      offset.setUint32(8, window, le);
      offset.setInt16(12, 2, le);
      offset.setInt16(14, 1, le);
      owner.send(offset);
      owner.send(owner.shape(5, 8, window));
      const ext = owner.read();
      const extents = [ext.getUint8(8), ext.getUint8(9), ...owner.rect(ext, 12), ...owner.rect(ext, 20)];

      // An explicit empty input shape and a None mask (default shape) are distinct.
      const empty = owner.shape(1, 16);
      empty.setUint8(5, 2);
      empty.setUint32(8, window, le);
      owner.send(empty);
      const emptyInput = owner.rectangles(window, 2);
      const mask = owner.shape(2, 20);
      mask.setUint8(5, 2);
      mask.setUint32(8, window, le);
      owner.send(mask);
      const defaultInput = owner.rectangles(window, 2);

      // Nonzero mask IDs name a depth-one pixmap on the same connection.
      const bitmap = owner.base + 2, gc = owner.base + 3;
      const pixmap = owner.request(53, 1, 16);
      pixmap.setUint32(4, bitmap, le);
      pixmap.setUint32(8, window, le);
      pixmap.setUint16(12, 1, le);
      pixmap.setUint16(14, 2, le);
      owner.send(pixmap);
      const makeGC = owner.request(55, 0, 20);
      makeGC.setUint32(4, gc, le);
      makeGC.setUint32(8, bitmap, le);
      makeGC.setUint32(12, 4, le); // GCForeground
      makeGC.setUint32(16, 1, le);
      owner.send(makeGC);
      const fill = owner.request(70, 0, 20);
      fill.setUint32(4, bitmap, le);
      fill.setUint32(8, gc, le);
      fill.setUint16(16, 1, le);
      fill.setUint16(18, 2, le);
      owner.send(fill);
      mask.setInt16(12, -3, le);
      mask.setInt16(14, 4, le);
      mask.setUint32(16, bitmap, le);
      owner.send(mask);
      const bitmapInput = owner.rectangles(window, 2);

      // Core SendEvent carries the extension event in the sender's order.
      const synthetic = observer.request(25, 0, 44);
      synthetic.setUint32(4, window, observer.le);
      synthetic.setUint8(12, 81);
      synthetic.setUint8(13, 2);
      synthetic.setUint32(16, window, observer.le);
      synthetic.setInt16(20, -300, observer.le);
      synthetic.setInt16(22, 300, observer.le);
      synthetic.setUint16(24, 0xabcd, observer.le);
      synthetic.setUint16(26, 7, observer.le);
      synthetic.setUint32(28, 0x12345678, observer.le);
      synthetic.setUint8(32, 1);
      observer.send(synthetic);
      const event = owner.read();
      const sent = [event.getUint8(0), event.getUint8(1), event.getUint32(4, le) === window,
        ...owner.rect(event, 8), event.getUint32(16, le), event.getUint8(20)];

      select.setUint8(8, 2);
      const errors = [
        owner.error(owner.shape(0, 8)),
        owner.error(owner.shape(1, 20)),
        observer.error(select),
        owner.error(owner.shape(8, 12, 0xdeadbeef)),
        owner.error(owner.shape(99, 4)),
      ];
      const stillUsable = owner.rectangles(window, 0);
      observer.connection.close();
      owner.connection.close();
      return { extension, version, selections, notify, bounding, extents, emptyInput, defaultInput,
        bitmapInput, sent, errors, stillUsable };
    }, littleEndian);

    const bounding = [[-7, 259, 9, 2], [17, 281, 3, 4]];
    expect(result).toEqual({
      extension: [1, 131, 81, 0], version: [1, 1], selections: [0, 1, 0], notify: [81, 0, 2, true, -7, 259, 27, 26, 1],
      bounding, extents: [1, 1, -7, 259, 27, 26, -2, 256, 27, 26],
      emptyInput: [], defaultInput: [[0, 0, 800, 600]], bitmapInput: [[-3, 4, 1, 2]],
      sent: [0x80 | 81, 2, true, -300, 300, 0xabcd, 7, 0x12345678, 1],
      errors: [[16, 131, 0, 0], [16, 131, 1, 0], [2, 131, 6, 2],
        [3, 131, 8, 0xdeadbeef], [1, 131, 99, 0]],
      stillUsable: bounding,
    });
  });
}
