const { test, expect } = require("@playwright/test");

test("JavaScript clients create and release windows in the requested display", async ({ page }) => {
  await page.goto("/");
  const result = await page.evaluate(async () => {
    const { createX11Server } = await import(new URL("/index.js", location.href).href);
    const root = document.body.appendChild(document.createElement("section"));
    const server = await createX11Server({ root });
    const a = server.openDisplay(), b = server.openDisplay();
    const one = a.createWindow({ width: 120, height: 80, title: "Example", background: 0x456789 });
    const two = b.createWindow({ width: 40, height: 30 });
    const element = id => root.querySelector(`[data-x11-wasm-xid="${id}"]`);
    one.map();
    two.map();
    const both = !!element(one.id) && !!element(two.id) && one.id !== two.id;
    one.unmap();
    one.map();
    a.close();
    let closed;
    try { one.map(); } catch (e) { closed = e instanceof Error ? e.message : String(e); }
    const separate = !element(one.id) && !!element(two.id);
    one.destroy();
    two.destroy();
    two.destroy();
    b.close();
    b.close();
    return { both, separate, closed, removed: !element(two.id) };
  });
  expect(result).toEqual({ both: true, separate: true, closed: "Window is closed", removed: true });
});

test("JavaScript clients use independent canvases on two X screens", async ({ page }) => {
  await page.goto("/");
  const result = await page.evaluate(async () => {
    const { createX11Server } = await import(new URL("/index.js", location.href).href);
    const roots = [0, 1].map(screen => {
      const root = document.body.appendChild(document.createElement("section"));
      root.id = `screen-${screen}`;
      root.style.cssText = `width:${200 + 40 * screen}px;height:120px`;
      root.appendChild(document.createElement("canvas"));
      return root;
    });
    const canvases = roots.map(root => root.querySelector("canvas"));
    const server = await createX11Server({ screens: [{ root: roots[0] }, { root: "#screen-1" }] });
    const displays = [server.openDisplay(), server.openDisplay({ screen: 1 })];
    try {
      const windows = displays.map((display, i) => display.createWindow({
        width: 35, height: 28, background: [0x123456, 0xcdab89][i],
      }));
      windows.forEach(win => win.map());
      await new Promise(requestAnimationFrame);
      function pixel(root, id) {
        const canvas = root.querySelector(`[data-x11-wasm-xid="${id}"] canvas`);
        return Array.from(canvas.getContext("2d").getImageData(0, 0, 1, 1).data);
      }
      return {
        distinct: roots[0].dataset.x11WasmXid !== roots[1].dataset.x11WasmXid,
        reused: roots.every((root, i) => root.querySelector(":scope > canvas") === canvases[i]),
        sizes: canvases.map(canvas => canvas?.width),
        pixels: windows.map((win, i) => pixel(roots[i], win.id)),
        separate: windows.every((win, i) =>
          !roots[1 - i].querySelector(`[data-x11-wasm-xid="${win.id}"]`)),
      };
    } finally {
      displays.forEach(display => display.close());
    }
  });
  expect(result).toEqual({ distinct: true, reused: true, sizes: [200, 240],
    pixels: [[18, 52, 86, 255], [205, 171, 137, 255]], separate: true });
});

test("Pointer queries, motion history and grab events keep the physical screen", async ({ page }) => {
  await page.goto("/");
  const result = await page.evaluate(async () => {
    const { createX11Server } = await import(new URL("/index.js", location.href).href);
    const roots = [0, 1].map(screen => {
      const root = document.body.appendChild(document.createElement("section"));
      root.style.cssText = `width:180px;height:100px;margin-left:${screen * 140}px`;
      return root;
    });
    const server = await createX11Server({ screens: roots.map(root => ({ root })) });
    const displays = [server.openDisplay(), server.openDisplay({ screen: 1 })];
    const client = server.openConnection();
    const read = () => {
      const bytes = new Uint8Array(client.pending);
      client.readInto(bytes);
      return new DataView(bytes.buffer);
    };
    try {
      client.write(Uint8Array.of(108, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0));
      if (read().getUint8(0) !== 1) throw new Error("X11 setup failed");
      const ids = roots.map(root => Number(root.dataset.x11WasmXid));
      const rect = roots[1].getBoundingClientRect();
      const move = (x, y) => roots[1].dispatchEvent(new PointerEvent("pointermove", {
        bubbles: true, clientX: rect.left + x, clientY: rect.top + y,
      }));
      const request = (opcode, length, id) => {
        const packet = new DataView(new ArrayBuffer(length));
        packet.setUint8(0, opcode);
        packet.setUint16(2, length / 4, true);
        packet.setUint32(4, id, true);
        return packet;
      };
      move(41, 32);
      const queries = ids.map(id => {
        const packet = request(38, 8, id); // QueryPointer
        client.write(new Uint8Array(packet.buffer));
        const reply = read();
        return [reply.getUint8(0), reply.getUint8(1), reply.getUint32(8, true) === ids[1],
          reply.getInt16(16, true), reply.getInt16(18, true)];
      });
      const history = ids.map(id => {
        const packet = request(39, 16, id); // GetMotionEvents
        packet.setUint32(8, 1, true); // From startup through CurrentTime.
        client.write(new Uint8Array(packet.buffer));
        const reply = read();
        return Array.from({ length: reply.getUint32(8, true) }, (_, i) => [
          reply.getInt16(36 + i * 8, true), reply.getInt16(38 + i * 8, true),
        ]);
      });
      const events = ids.map((id, index) => {
        const grab = request(26, 24, id); // GrabPointer, owner_events = False
        grab.setUint16(8, 1 << 6, true); // PointerMotionMask
        grab.setUint8(10, 1); // Both devices remain asynchronous.
        grab.setUint8(11, 1);
        client.write(new Uint8Array(grab.buffer));
        if (read().getUint8(1) !== 0) throw new Error("GrabPointer failed");
        move(42 + index, 33);
        const event = read();
        return [event.getUint8(0), event.getUint32(8, true) === ids[1],
          event.getUint32(12, true) === id, event.getUint8(30),
          event.getInt16(20, true), event.getInt16(22, true),
          event.getInt16(24, true), event.getInt16(26, true)];
      });
      return { queries, history, events };
    } finally {
      client.close();
      displays.forEach(display => display.close());
    }
  });
  expect(result).toEqual({
    queries: [[1, 0, true, 41, 32], [1, 1, true, 41, 32]],
    history: [[], [[41, 32]]],
    events: [[6, true, true, 0, 42, 33, 0, 0], [6, true, true, 1, 43, 33, 43, 33]],
  });
});

test("the browser window manager iconifies windows on the requested screen", async ({ page }) => {
  await page.goto("/");
  const states = await page.evaluate(async () => {
    const { createX11Server } = await import(new URL("/index.js", location.href).href);
    const roots = [0, 1].map(() => {
      const root = document.body.appendChild(document.createElement("section"));
      root.style.cssText = "width:320px;height:220px";
      return root;
    });
    const server = await createX11Server({ screens: roots.map(root => ({ root })), windowManager: true });
    const displays = roots.map((_, screen) => server.openDisplay({ screen }));
    try {
      const windows = displays.map(display => display.createWindow({ width: 120, height: 80 }));
      windows.forEach(win => win.map());
      await new Promise(requestAnimationFrame);
      const minimize = roots[1].querySelector(".x11-wasm-minimize");
      if (!(minimize instanceof HTMLButtonElement)) throw new Error("missing minimize button");
      minimize.click();
      return windows.map((win, screen) => roots[screen].querySelector(
        `[data-x11-wasm-xid="${win.id}"]`)?.getAttribute("data-x11-wasm-wm-state"));
    } finally {
      displays.forEach(display => display.close());
    }
  });
  expect(states).toEqual(["normal", "iconic"]);
});
