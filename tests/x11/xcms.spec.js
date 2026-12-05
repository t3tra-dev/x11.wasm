const { test, expect } = require("@playwright/test");

test("Xcms returns the visual of a shared indexed colormap on each connection", async ({ page }) => {
  await page.goto("/");
  const result = await page.evaluate(async () => {
    const { default: createModule } = await import(new URL("/x11.mjs", location.href).href);
    const module = await createModule({
      noInitialRun: true,
      x11WasmScreens: [{ root: document.body, defaultVisual: "PseudoColor" }],
    });
    return module._X11WasmTestXcmsVisual();
  });
  expect(result).toBe(0);
});
