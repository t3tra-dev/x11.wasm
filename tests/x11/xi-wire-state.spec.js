// @ts-check
const { expect, test } = require("@playwright/test");

for (const writerLSB of [true, false]) {
  test(`XI1 shares valuators and feedback across opposite byte orders (writer ${writerLSB ? "LSB" : "MSB"})`, async ({ page }) => {
    await page.goto("/");
    const result = await page.evaluate(async (writerLSB) => {
      const { createX11Server } = await import(new URL("/index.js", location.href).href);
      const server = await createX11Server();
      function open(lsb) {
        const conn = server.openConnection();
        function send(bytes) {
          conn.write(bytes);
          const out = new Uint8Array(conn.pending);
          conn.readInto(out);
          return new DataView(out.buffer);
        }
        function packet(op, minor, size) {
          const v = new DataView(new ArrayBuffer(size));
          v.setUint8(0, op);
          v.setUint8(1, minor);
          v.setUint16(2, size / 4, lsb);
          return v;
        }
        const setup = new Uint8Array(12);
        setup[0] = lsb ? 108 : 66;
        new DataView(setup.buffer).setUint16(2, 11, lsb);
        if (send(setup).getUint8(0) !== 1) throw new Error("X11 setup failed");
        const name = new TextEncoder().encode("XInputExtension");
        const query = packet(98, 0, 8 + ((name.length + 3) & ~3));
        query.setUint16(4, name.length, lsb);
        new Uint8Array(query.buffer).set(name, 8);
        const extension = send(new Uint8Array(query.buffer));
        if (!extension.getUint8(8)) throw new Error("XI1 unavailable");
        const opcode = extension.getUint8(9);
        function request(minor, size, fill = (v) => {}) {
          const v = packet(opcode, minor, size);
          fill(v);
          return send(new Uint8Array(v.buffer));
        }
        return { conn, request, opcode };
      }
      const writer = open(writerLSB);
      const reader = open(!writerLSB);
      const devices = writer.request(2, 4);
      let pointer = 0;
      for (let i = 0; i < devices.getUint8(8); i++) {
        const device = 32 + 8 * i;
        if (devices.getUint8(device + 6) < 2) continue;
        const id = devices.getUint8(device + 4);
        const classes = writer.request(3, 8, v => v.setUint8(4, id));
        for (let j = 0; j < classes.getUint8(8); j++) {
          if (classes.getUint8(32 + 2 * j) === 2) pointer = id; // ValuatorClass
        }
        if (pointer) break;
      }
      if (!pointer) throw new Error("No XI1 valuator device");
      reader.request(3, 8, v => v.setUint8(4, pointer));
      function setAxes(count, x, y) {
        return writer.request(33, 16, v => {
          v.setUint8(4, pointer);
          v.setUint8(6, count);
          v.setInt32(8, x, writerLSB);
          v.setInt32(12, y, writerLSB);
        });
      }
      const applied = setAxes(2, 0x123, 0x201);
      const badLength = setAxes(1, 12, 24);
      const state = reader.request(30, 8, v => v.setUint8(4, pointer));
      const axes = [];
      for (let i = 0, at = 32; i < state.getUint8(8); i++) {
        if (state.getUint8(at) === 2) {
          for (let j = 0; j < state.getUint8(at + 2); j++)
            axes.push(state.getInt32(at + 4 + 4 * j, !writerLSB));
        }
        at += state.getUint8(at + 1);
      }
      const changed = writer.request(23, 24, v => {
        v.setUint32(4, 7, writerLSB); // DvAccelNum | DvAccelDenom | DvThreshold
        v.setUint8(8, pointer);
        v.setUint8(9, 1);  // PtrFeedbackClass
        v.setUint8(12, 1);
        v.setUint16(14, 12, writerLSB);
        v.setInt16(18, 257, writerLSB);
        v.setInt16(20, 3, writerLSB);
        v.setInt16(22, 128, writerLSB);
      });
      const feedback = reader.request(22, 8, v => v.setUint8(4, pointer));
      const settings = [];
      for (let i = 0, at = 32; i < feedback.getUint16(8, !writerLSB); i++) {
        if (feedback.getUint8(at) === 1)
          settings.push(...[6, 8, 10].map(off => feedback.getUint16(at + off, !writerLSB)));
        at += feedback.getUint16(at + 2, !writerLSB);
      }
      writer.conn.close();
      reader.conn.close();
      return {
        status: [applied.getUint8(0), applied.getUint8(1), applied.getUint8(8)],
        error: [badLength.getUint8(1), badLength.getUint16(8, writerLSB),
          badLength.getUint8(10) === writer.opcode],
        axes, changedBytes: changed.byteLength, settings,
      };
    }, writerLSB);
    expect(result).toEqual({ status: [1, 33, 0], error: [16, 33, true],
      axes: [0x123, 0x201], changedBytes: 0, settings: [257, 3, 128] });
  });
}
