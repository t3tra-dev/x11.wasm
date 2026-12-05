// @ts-check
const { test, expect, X11_WASM_DOM_SOURCES } = require("../support/x11");

test("pointer coordinates, keyboard focus and root resizing follow the screen", async ({ page }) => {
  await page.setContent('<div id="first" style="width:160px;height:100px"></div>' +
    '<div id="second" style="margin-left:250px;width:220px;height:110px"></div>');
  for (const source of X11_WASM_DOM_SOURCES) await page.addScriptTag({ path: source });
  const result = await page.evaluate(async () => {
    const host = /** @type {any} */ (window);
    const first = /** @type {HTMLElement} */ (document.getElementById("first"));
    const second = /** @type {HTMLElement} */ (document.getElementById("second"));
    const events = [], resizes = [];
    const backend = host.X11WasmDOM.createBackend({
      screens: [first, { root: second }], module: {
        _X11WasmQueuePointerEvent(type, root, button, state, x, y) {
          events.push([root, x, y]);
        },
        _X11WasmResizeScreen(screen, width, height) { resizes.push([screen, width, height]); },
      },
    });
    backend.init(160, 100, 1, 24, 0);
    backend.init(220, 110, 12, 8, 1);
    backend.createWindow(20, 12, 5, 8, 50, 40, 8, 0, 1);
    backend.mapWindow(20);
    backend.flush();
    for (const root of [first, second]) {
      const rect = root.getBoundingClientRect();
      root.dispatchEvent(new PointerEvent("pointermove", {
        clientX: rect.left + 15, clientY: rect.top + 28, bubbles: true,
      }));
    }
    backend.focusInput(true, 20);
    second.style.width = "313px";
    await new Promise(requestAnimationFrame);
    await new Promise(requestAnimationFrame);
    return { events, resizes, widths: [backend.getRootWidth(), backend.getRootWidth(1)],
      focus: second.contains(document.activeElement),
      depth: backend.resources.get(12).depth };
  });
  expect(result).toEqual({ events: [[1, 15, 28], [12, 15, 28]], resizes: [[1, 313, 110]],
    widths: [160, 313], focus: true, depth: 8 });
});
