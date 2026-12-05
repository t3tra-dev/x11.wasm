// @ts-check

const { expect, waitForX11Runtime } = require("./x11");

async function openActualManager(page) {
  await waitForX11Runtime(page);
  const missing = await page.evaluate(() => {
    const module = /** @type {any} */ (window).Module;
    const names = ["_X11WasmManagerWindowIdentity", "_X11WasmManagerActivateWindow",
      "_X11WasmManagerCloseWindow", "_X11WasmManagerConfigureWindow",
      "_X11WasmTestManagerWindow", "_X11WasmTestManagerPart", "_X11WasmTestManagerCloseEvent",
      "_X11WasmTestManagerFocusWindow", "_X11WasmTestManagerTopWindow",
      "_X11WasmTestManagerFocusChild", "_X11WasmTestManagerChildKey"];
    const missing = names.filter((name) => typeof module[name] !== "function");
    if (typeof module.x11WasmBackend?.setWindowManagerEnabled !== "function") missing.push("manager UI");
    return missing;
  });
  expect(missing).toEqual([]);
  await page.evaluate(() => /** @type {any} */ (window).Module.x11WasmBackend.setWindowManagerEnabled(true));
}

async function openFocusedManager(page) {
  await openActualManager(page);
  const ids = await page.evaluate(() => {
    const module = /** @type {any} */ (window).Module;
    const frame = module._X11WasmTestManagerWindow(2);
    const child = module._X11WasmTestManagerPart(2);
    module._X11WasmManagerConfigureWindow(frame, 80, 90, 160, 100, 15);
    if (module._X11WasmTestManagerFocusChild(child) !== 1) throw new Error("native child focus failed");
    module.x11WasmBackend.flush();
    return { frame, child };
  });
  await expect(page.locator(".x11-wasm-input")).toBeFocused();
  return ids;
}

async function nativeFocus(page) {
  return page.evaluate(() => /** @type {any} */ (window).Module._X11WasmTestManagerFocusWindow());
}

module.exports = { openActualManager, openFocusedManager, nativeFocus };
