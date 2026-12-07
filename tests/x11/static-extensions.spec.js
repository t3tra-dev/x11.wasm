const { test, expect } = require("@playwright/test");

test("each static Xlib application selects its extensions before opening a display", async ({ page }) => {
  await page.goto("/");
  const statuses = await page.evaluate(async () => {
    const { createX11App } = await import(new URL("/index.js", location.href).href);
    const { default: factory } = await import(new URL("/static-extensions.mjs", location.href).href);
    return Promise.all([0, 1].map(async selected => {
      const root = document.body.appendChild(document.createElement("section"));
      const app = await createX11App(factory, { root });
      return app._CheckStaticExtensions(selected);
    }));
  });
  expect(statuses).toEqual([0, 0]);
});
