// @ts-check
const { expect, test } = require("../support/x11");

test("a statically linked Xlib client receives a close-button click", async ({ page }) => {
  await page.goto("/");
  await page.evaluate(async () => {
    const root = document.createElement("div");
    root.style.cssText = "width:400px;height:300px";
    document.body.replaceChildren(root);
    const { createX11App } = await import(new URL("/index.js", location.href).href);
    const { default: factory } = await import(new URL("/sdk-client.mjs", location.href).href);
    await createX11App(factory, { root, windowManager: true });
  });
  const close = page.locator('button[aria-label="Close"]');
  await close.click();
  await expect(close).toHaveCount(0);
});
