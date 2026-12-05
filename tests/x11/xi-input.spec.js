const { expect, test, waitForX11Runtime } = require("../support/x11");

test("a wire client receives physical browser keys and buttons as XI device events", async ({ page }) => {
  await page.goto("/");
  const observe = await page.evaluateHandle(async () => {
    const { createX11Server } = await import(new URL("/index.js", location.href).href);
    const host = document.body.appendChild(document.createElement("section"));
    host.style.cssText = "position:fixed;inset:0";
    const server = await createX11Server({ root: host });
    const display = server.openDisplay();
    const window = display.createWindow({ width: 200, height: 120 });
    window.map();
    const client = server.openConnection();
    function read() {
      const data = new Uint8Array(client.pending);
      client.readInto(data);
      return data;
    }
    function request(major, minor, size) {
      const data = new Uint8Array(size);
      const fields = new DataView(data.buffer);
      data[0] = major;
      data[1] = minor;
      fields.setUint16(2, size / 4, true);
      return { data, fields };
    }
    const setup = new Uint8Array(12);
    setup[0] = 108;
    setup[2] = 11;
    client.write(setup);
    read();
    const query = request(98, 0, 24);
    const name = new TextEncoder().encode("XInputExtension");
    query.fields.setUint16(4, name.length, true);
    query.data.set(name, 8);
    client.write(query.data);
    const extension = read();
    const major = extension[9];
    client.write(request(major, 2, 4).data);
    const devices = read();
    const selected = [];
    const types = {};
    for (let i = 0; i < devices[8]; i++) {
      const at = 32 + 8 * i;
      if (devices[at + 6] !== 2) continue; // IsXExtensionDevice
      const id = devices[at + 4];
      const open = request(major, 3, 8);
      open.data[4] = id;
      client.write(open.data);
      const classes = read();
      for (let j = 0; j < classes[8]; j++) {
        const cls = classes[32 + 2 * j];
        const base = classes[33 + 2 * j];
        if (cls !== 0 && cls !== 1) continue; // KeyClass or ButtonClass
        for (let n = 0; n < 2; n++) {
          selected.push((id << 8) | (base + n));
          types[base + n] = { id, label: (cls === 0 ? "key" : "button") + (n ? "up" : "down") };
        }
      }
      const focus = request(major, 21, 16);
      focus.fields.setUint32(4, window.id, true);
      focus.data[13] = id;
      client.write(focus.data);
    }
    const select = request(major, 6, 12 + 4 * selected.length);
    select.fields.setUint32(4, window.id, true);
    select.fields.setUint16(8, selected.length, true);
    selected.forEach((cls, i) => select.fields.setUint32(12 + 4 * i, cls, true));
    client.write(select.data);
    return () => {
      const packets = read();
      const events = [];
      for (let i = 0; i < packets.length; i += 32) {
        const type = types[packets[i]];
        if (!type) {
          if (packets[i] === 0) throw new Error("X error " + packets[i + 1]);
          continue; // DeviceValuator continuation
        }
        const fields = new DataView(packets.buffer, i, 32);
        events.push([type.label, packets[i + 1], (packets[i + 31] & 127) === type.id,
          fields.getUint32(12, true) === window.id]);
      }
      client.close();
      display.close();
      return events;
    };
  });

  await page.mouse.click(30, 30);
  await page.locator("textarea.x11-wasm-input").focus();
  await page.keyboard.press("a");
  await page.keyboard.insertText("文");
  const events = await observe.evaluate(read => read());
  expect(events).toEqual([
    ["buttondown", 1, true, true], ["buttonup", 1, true, true],
    ["keydown", 65, true, true], ["keyup", 65, true, true],
  ]);
});

test("XI requests advance only their caller's serial and after-function", async ({ page }) => {
  await waitForX11Runtime(page);
  const result = await page.evaluate(() => {
    const app = /** @type {Window & { Module?: { _X11WasmTestXIRequestAccounting(): number } }} */ (window);
    return app.Module?._X11WasmTestXIRequestAccounting();
  });
  expect(result).toBe(0);
});
