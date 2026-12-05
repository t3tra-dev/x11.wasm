const { test, expect } = require("@playwright/test");

test("upstream Xlib and XCB buffer requests and share the browser display", async ({ page }) => {
  await page.goto("/");
  await page.addScriptTag({ url: "/x11-server.js" });
  await page.addScriptTag({ url: "/protocol-test.js" });
  const result = await page.evaluate(async () => {
    const server = await createX11Server();
    const a = await createX11Client({ x11WasmServer: server });
    const b = await createX11Client({ x11WasmServer: server });
    const buffering = a._check_buffers();
    if (buffering) return { buffering };
    const window = a._watch_window();
    if (!window) return { window };
    const event = a.ccall("wait_for_property", "number", [], [], { async: true });
    const change = b._change_property(window);
    return { buffering, change, event: await event };
  });
  expect(result).toEqual({ buffering: 0, change: 0, event: 0 });
});
