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
