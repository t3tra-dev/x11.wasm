// @ts-check

const { expect, test } = require("../support/x11");
const { openFocusedManager, nativeFocus } = require("../support/manager-focus");

// Real tab activation requires the full Chromium browser.
test.use({ channel: process.env.PLAYWRIGHT_CHANNEL || "chromium" });

for (const source of ["input", "decoration"]) {
  test(`actual browser tab blur from ${source} clears native focus and pointer capture`, async ({ page }) => {
    const { frame, child } = await openFocusedManager(page);
    const other = await /** @type {any} */ (page).context().newPage();
    const cdp = await /** @type {any} */ (page).context().newCDPSession(page);
    const otherCdp = await /** @type {any} */ (page).context().newCDPSession(other);
    // Playwright otherwise forces every tab focused, even in headed Chrome.
    await cdp.send("Emulation.setFocusEmulationEnabled", { enabled: false });
    await otherCdp.send("Emulation.setFocusEmulationEnabled", { enabled: false });
    await /** @type {any} */ (page).bringToFront();
    await expect.poll(() => page.evaluate(() => document.hasFocus())).toBe(true);
    await page.evaluate((child) => {
      const module = /** @type {any} */ (window).Module;
      if (module._X11WasmTestManagerFocusChild(child) !== 1) throw new Error("native child focus failed");
      module.x11WasmBackend.flush();
    }, child);
    if (source === "decoration") {
      await page.locator(`[data-x11-wasm-frame="${frame}"] [data-x11-wasm-decoration="close"]`).focus();
      expect(await nativeFocus(page)).toBe(child);
    }
    const target = page.locator(source === "decoration"
      ? `[data-x11-wasm-frame="${frame}"] [data-x11-wasm-decoration="move"]`
      : `[data-x11-wasm-xid="${child}"]`);
    const bounds = await /** @type {any} */ (target).boundingBox();
    expect(bounds).toBeTruthy();
    await /** @type {any} */ (page).mouse.move(bounds.x + Math.min(10, bounds.width / 2),
      bounds.y + Math.min(5, bounds.height / 2));
    await /** @type {any} */ (page).mouse.down();
    expect(await page.evaluate((source) => {
      const backend = /** @type {any} */ (window).Module.x11WasmBackend;
      return source === "decoration" ? !!backend.managerGesture : backend.capturedPointerId !== null;
    }, source)).toBe(true);
    await page.evaluate(() => {
      const module = /** @type {any} */ (window).Module;
      module.managerWindowBlurs = [];
      window.addEventListener("blur", (event) => {
        if (event.target === window) module.managerWindowBlurs.push(event.isTrusted);
      }, true);
    });
    try {
      await other.goto("about:blank");
      await other.bringToFront();
      await expect.poll(() => page.evaluate(() => document.hasFocus())).toBe(false);
      await expect.poll(() => page.evaluate(() => /** @type {any} */ (window).Module.managerWindowBlurs)).toContain(true);
      await expect.poll(() => nativeFocus(page)).toBe(0);
      expect(await page.evaluate(() => {
        const backend = /** @type {any} */ (window).Module.x11WasmBackend;
        return { captured: backend.capturedPointerId, gesture: backend.managerGesture };
      })).toEqual({ captured: null, gesture: null });
    } finally {
      await otherCdp.detach();
      await other.close();
      await /** @type {any} */ (page).bringToFront();
      await /** @type {any} */ (page).mouse.up();
      await cdp.detach();
    }
  });
}
