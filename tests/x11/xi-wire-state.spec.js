// @ts-check
const { expect, test } = require("@playwright/test");

for (const writerLSB of [true, false]) {
  test(`XI1 shares device state across opposite byte orders (writer ${writerLSB ? "LSB" : "MSB"})`, async ({ page }) => {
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
      let pointer = 0, keyboard = 0;
      for (let i = 0; i < devices.getUint8(8); i++) {
        const device = 32 + 8 * i;
        if (devices.getUint8(device + 6) < 2) continue;
        const id = devices.getUint8(device + 4);
        const classes = writer.request(3, 8, v => v.setUint8(4, id));
        for (let j = 0; j < classes.getUint8(8); j++) {
          const kind = classes.getUint8(32 + 2 * j);
          if (kind === 2) pointer = id; // ValuatorClass
          if (kind === 0) keyboard = id; // KeyClass
        }
      }
      if (!pointer || !keyboard) throw new Error("Missing XI1 input devices");
      reader.request(3, 8, v => v.setUint8(4, keyboard));
      const keys = [255, 0, 27, 128, 0, 43, 198, 0, 0, 0, 97, 12, 0, 173, 98, 0];
      const setMap = writer.request(27, 8 + keys.length, v => {
        v.setUint8(4, keyboard);
        v.setUint8(5, 2);
        new Uint8Array(v.buffer, 8).set(keys);
      });
      const getMap = reader.request(26, 8, v => v.setUint8(4, keyboard));
      const mapRoundTrip = setMap.getUint8(0) === 1 && setMap.getUint8(8) === 0 &&
        getMap.getUint8(0) === 1 && getMap.getUint8(8) === 2 &&
        keys.every((key, i) => getMap.getUint8(32 + i) === key);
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
      // XTS cannot exercise a byte-swapped resolution control or a correctly
      // sized STRINGCTL with keysyms. Encode each nested field on the wire.
      function resolution(value, nestedLength) {
        return writer.request(35, 20, v => {
          v.setUint16(4, 1, writerLSB); // DEVICE_RESOLUTION
          v.setUint8(6, pointer);
          v.setUint16(8, 1, writerLSB);
          v.setUint16(10, nestedLength, writerLSB);
          v.setUint8(13, 1); // one axis, starting at zero
          v.setInt32(16, value, writerLSB);
        });
      }
      const setResolution = resolution(0x123, 12);
      const badResolution = resolution(0x234, 8);
      const getResolution = reader.request(34, 8, v => {
        v.setUint16(4, 1, !writerLSB);
        v.setUint8(6, pointer);
      });
      const displayed = [];
      document.addEventListener("x11wasmdevicefeedback", event => {
        const detail = /** @type {CustomEvent} */ (event).detail;
        if (detail.deviceId === keyboard && detail.feedbackClass === 2) displayed.push(detail.value);
      });
      function stringFeedback(nestedLength) {
        return writer.request(23, 28, v => {
          v.setUint32(4, 1, writerLSB); // DvString
          v.setUint8(8, keyboard);
          v.setUint8(9, 2); // StringFeedbackClass
          v.setUint8(12, 2);
          v.setUint16(14, nestedLength, writerLSB);
          v.setUint16(18, 2, writerLSB);
          v.setUint32(20, 0x41, writerLSB);
          v.setUint32(24, 0x42, writerLSB);
        });
      }
      const stringBytes = stringFeedback(16).byteLength;
      const badString = stringFeedback(8);
      writer.conn.close();
      reader.conn.close();
      return {
        status: [applied.getUint8(0), applied.getUint8(1), applied.getUint8(8)],
        error: [badLength.getUint8(1), badLength.getUint16(8, writerLSB),
          badLength.getUint8(10) === writer.opcode],
        axes, changedBytes: changed.byteLength, settings, mapRoundTrip,
        resolution: [setResolution.getUint8(0), setResolution.getUint8(8),
          getResolution.getInt32(40, !writerLSB)],
        controlErrors: [badResolution, badString].map(reply => [reply.getUint8(0),
          reply.getUint8(1), reply.getUint16(8, writerLSB)]),
        stringBytes, displayed,
      };
    }, writerLSB);
    expect(result).toEqual({ status: [1, 33, 0], error: [16, 33, true],
      axes: [0x123, 0x201], changedBytes: 0, settings: [257, 3, 128], mapRoundTrip: true,
      resolution: [1, 0, 0x123], controlErrors: [[0, 16, 35], [0, 16, 23]],
      stringBytes: 0, displayed: ["AB"] });
  });
}
