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
