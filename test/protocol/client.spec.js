const { test, expect } = require("@playwright/test");

test("upstream Xlib and XCB buffer requests and share the browser display", async ({ page }) => {
  await page.goto("/");
  await page.addScriptTag({ url: "/protocol-test.js" });
  const result = await page.evaluate(async () => {
    const { createX11Server } = await import(new URL("/index.js", location.href).href);
    const server = await createX11Server();
    const a = await server.connectClient(createX11Client);
    const b = await server.connectClient(createX11Client);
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
