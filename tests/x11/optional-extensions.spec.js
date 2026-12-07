const { test, expect } = require("@playwright/test");

test("XTEST injects core keys without XI and BIG-REQUESTS is enabled per client", async ({ page }) => {
  await page.goto("/");
  const result = await page.evaluate(async () => {
    const { createX11Server } = await import(new URL("/core.js", location.href).href);
    const { xtest } = await import(new URL("/extensions/xtest.js", location.href).href);
    const { bigRequests } = await import(new URL("/extensions/big-requests.js", location.href).href);
    const { screenSaver } = await import(new URL("/extensions/screensaver.js", location.href).href);
    const { x11Wasm } = await import(new URL("/extensions/x11-wasm.js", location.href).href);

    function request(opcode, words, minor = 0) {
      const bytes = new Uint8Array(4 * words);
      bytes[0] = opcode;
      bytes[1] = minor;
      new DataView(bytes.buffer).setUint16(2, words, true);
      return bytes;
    }
    function exchange(connection, bytes) {
      connection.write(bytes);
      const reply = new Uint8Array(connection.pending);
      connection.readInto(reply);
      return reply;
    }
    function connect(server) {
      const connection = server.openConnection();
      const hello = new Uint8Array(12);
      hello[0] = 108;
      hello[2] = 11;
      if (exchange(connection, hello)[0] !== 1) throw new Error("X11 setup failed");
      return connection;
    }
    function query(connection, name) {
      const bytes = request(98, 2 + Math.ceil(name.length / 4));
      bytes[4] = name.length;
      bytes.set(new TextEncoder().encode(name), 8);
      const reply = exchange(connection, bytes);
      return reply[8] ? reply[9] : 0;
    }
    const root = () => document.body.appendChild(document.createElement("section"));
    const testServer = await createX11Server({ root: root(), extensions: [xtest, screenSaver, x11Wasm] });
    const bigServer = await createX11Server({ root: root(), extensions: [bigRequests] });
    const input = connect(testServer), big = connect(bigServer), other = connect(bigServer);
    try {
      const testOpcode = query(input, "XTEST"), bigOpcode = query(big, "BIG-REQUESTS");
      const fake = request(testOpcode, 9, 2);
      fake[4] = 2; // KeyPress
      fake[5] = 65;
      input.write(fake);
      const keys = exchange(input, request(44, 1)); // QueryKeymap
      fake[4] = 83; // XI DeviceKeyPress
      fake[35] = 5;
      const deviceError = exchange(input, fake);
      const unavailable = exchange(input, request(bigOpcode, 1)); // Disabled here
      const enabled = exchange(big, request(bigOpcode, 1));
      const extended = new Uint8Array([43, 0, 0, 0, 2, 0, 0, 0]); // GetInputFocus
      const extendedReply = exchange(big, extended);
      const shortError = exchange(other, extended.subarray(0, 4));
      return {
        testOpcode, bigOpcode,
        inputExtensions: ["XInputExtension", "BIG-REQUESTS", "MIT-SCREEN-SAVER", "X11-WASM"]
          .map(name => query(input, name)),
        xtestOnBigServer: query(big, "XTEST"),
        keyIsDown: Boolean(keys[8 + (65 >> 3)] & (1 << (65 & 7))),
        deviceError: [deviceError[0], deviceError[1], deviceError[10]],
        unavailable: [unavailable[0], unavailable[1], unavailable[10]],
        maximumWords: new DataView(enabled.buffer).getUint32(8, true),
        enabledReply: extendedReply[0],
        otherError: [shortError[0], shortError[1], shortError[10]],
      };
    } finally {
      input.close();
      big.close();
      other.close();
    }
  });
  expect(result).toEqual({
    testOpcode: 133, bigOpcode: 130, inputExtensions: [0, 0, 0, 0], xtestOnBigServer: 0,
    keyIsDown: true, deviceError: [0, 2, 133], unavailable: [0, 1, 130],
    maximumWords: 4194303, enabledReply: 1, otherError: [0, 16, 43],
  });
});
