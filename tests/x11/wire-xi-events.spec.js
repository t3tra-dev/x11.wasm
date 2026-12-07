// @ts-check
const { test, expect } = require("@playwright/test");

for (const senderLE of [true, false]) {
  test(`XI synthetic event packets survive ${senderLE ? "LSB to MSB" : "MSB to LSB"} delivery`, async ({ page }) => {
    await page.goto("/");
    const result = await page.evaluate(async (senderLE) => {
      const { createX11Server } = await import(new URL("/core.js", location.href).href);
      const { xinput } = await import(new URL("/extensions/xinput.js", location.href).href);
      const server = await createX11Server({ extensions: [xinput] });
      function connect(le) {
        const connection = server.openConnection();
        const write = (p) => connection.write(new Uint8Array(p.buffer));
        function read() {
          const bytes = new Uint8Array(connection.pending);
          connection.readInto(bytes);
          return new DataView(bytes.buffer);
        }
        const setup = new DataView(new ArrayBuffer(12));
        setup.setUint8(0, le ? 108 : 66);
        setup.setUint16(2, 11, le);
        write(setup);
        const info = read();
        function packet(op, size, minor = 0) {
          const p = new DataView(new ArrayBuffer(size));
          p.setUint8(0, op);
          p.setUint8(1, minor);
          p.setUint16(2, size / 4, le);
          return p;
        }
        return { write, read, packet, connection, base: info.getUint32(12, le),
          root: info.getUint32(40 + ((info.getUint16(24, le) + 3) & ~3) + 8 * info.getUint8(29), le) };
      }
      const rxLE = !senderLE;
      const tx = connect(senderLE), rx = connect(rxLE);
      const query = tx.packet(98, 24);
      const name = new TextEncoder().encode("XInputExtension");
      query.setUint16(4, name.length, senderLE);
      new Uint8Array(query.buffer).set(name, 8);
      tx.write(query);
      const extension = tx.read();
      const opcode = extension.getUint8(9), eventBase = extension.getUint8(10);
      tx.write(tx.packet(opcode, 4, 2));
      const list = tx.read();
      let device = 0;
      for (let i = 0; i < list.getUint8(8); i++) {
        if (list.getUint8(38 + 8 * i) === 2) {
          device = list.getUint8(36 + 8 * i);
          break;
        }
      }
      if (!device) throw Error("missing extension device");
      const open = tx.packet(opcode, 8, 3);
      open.setUint8(4, device);
      tx.write(open);
      if (tx.read().getUint8(0) !== 1) throw Error("XI OpenDevice failed");

      const win = rx.base + 1;
      const create = rx.packet(1, 32);
      create.setUint32(4, win, rxLE);
      create.setUint32(8, rx.root, rxLE);
      create.setUint16(16, 8, rxLE);
      create.setUint16(18, 9, rxLE);
      rx.write(create);
      rx.write(rx.packet(43, 4)); // Keep the receiver's previous reply in the buffer.

      const send = tx.packet(opcode, 80, 31);
      send.setUint32(4, win, senderLE);
      send.setUint8(8, device);
      send.setUint8(12, 2);
      send.setUint8(16, eventBase + 5); // DeviceMotionNotify
      send.setUint8(17, 1);
      send.setUint32(20, 0xf1234567, senderLE);
      send.setUint32(24, rx.root, senderLE);
      send.setUint32(28, win, senderLE);
      send.setInt16(36, -103, senderLE);
      send.setUint16(44, 0x1234, senderLE);
      send.setUint8(46, 1);
      send.setUint8(47, device | 0x80); // MORE_EVENTS
      send.setUint8(48, eventBase); // DeviceValuator
      send.setUint8(49, device);
      send.setUint16(52, 0xa54b, senderLE);
      send.setUint8(54, 2);
      send.setUint8(55, 3);
      send.setInt32(56, -123456, senderLE);
      send.setInt32(60, 0x71abcdef, senderLE);
      // Unused valuator slots are client-supplied payload in SendExtensionEvent.
      send.setUint32(76, 0xdeaffeed, senderLE);
      tx.write(send);
      const result = rx.read();
      tx.connection.close();
      rx.connection.close();
      if (result.byteLength !== 96) throw Error(`expected reply and two XI events, received ${result.byteLength} bytes`);
      return [
        result.getUint8(0), result.getUint16(2, rxLE),
        result.getUint8(32) === (0x80 | (eventBase + 5)), result.getUint16(34, rxLE),
        result.getUint32(36, rxLE), result.getUint32(40, rxLE) === rx.root,
        result.getUint32(44, rxLE) === win, result.getInt16(52, rxLE),
        result.getUint16(60, rxLE), result.getUint8(63) === (device | 0x80),
        result.getUint8(64) === eventBase, result.getUint8(65) === device,
        result.getUint16(66, rxLE), result.getUint16(68, rxLE),
        result.getUint8(70), result.getUint8(71), result.getInt32(72, rxLE),
        result.getInt32(76, rxLE), result.getUint32(92, rxLE),
      ];
    }, senderLE);
    expect(result).toEqual([1, 2, true, 2, 0xf1234567, true, true, -103,
      0x1234, true, true, true, 2, 0xa54b, 2, 3, -123456, 0x71abcdef, 0xdeaffeed]);
  });
}
