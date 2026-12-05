// @ts-check
const { expect, test, waitForX11Runtime } = require("../support/x11");

test("SHAPE agrees across composited pixels, XGetImage and pointer targets", async ({ page }) => {
  await waitForX11Runtime(page);
  const id = await page.evaluate(() => {
    const m = /** @type {any} */ (window).Module;
    const id = m._X11WasmTestShapeScene();
    m.x11WasmBackend.flush();
    return id;
  });
  const points = [[4, 4], [4, 10], [8, 10], [11, 10], [17, 10], [24, 10], [11, 16], [24, 16]];
  const expected = [0xff00ff, 0xeeaa00, 0x2266ff, 0x009900, 0x2266ff, 0x2266ff, 0xffff00, 0xffff00];
  const parent = page.locator(`[data-x11-wasm-xid="${id}"]`);
  const image = (await parent.screenshot()).toString("base64");
  const result = await page.evaluate(async ({id, image, points}) => {
    const m = /** @type {any} */ (window).Module;
    const root = m.x11WasmBackend.resources.get(id);
    const child = root.element.querySelector(".x11-wasm-window");
    const grandchild = child.querySelector(".x11-wasm-window");
    const rect = root.element.getBoundingClientRect();
    const bitmap = await createImageBitmap(await (await fetch("data:image/png;base64," + image)).blob());
    const canvas = document.createElement("canvas");
    canvas.width = bitmap.width;
    canvas.height = bitmap.height;
    const ctx = canvas.getContext("2d");
    if (!ctx) throw new Error("missing screenshot context");
    ctx.drawImage(bitmap, 0, 0);
    bitmap.close();
    const screen = [], xlib = [], hits = [], dom = [];
    for (const [x, y] of points) {
      const rgb = ctx.getImageData(x, y, 1, 1).data;
      screen.push(rgb[0] * 65536 + rgb[1] * 256 + rgb[2]);
      xlib.push(m._X11WasmTestShapePixel(x, y));
      hits.push(m._X11WasmTestShapeHit(x, y));
      dom.push(Number(document.elementFromPoint(rect.left+x, rect.top+y)
        ?.closest("[data-x11-wasm-xid]")?.getAttribute("data-x11-wasm-xid")));
    }
    return { screen, xlib, hits, dom, child:Number(child.dataset.x11WasmXid),
      grandchild:Number(grandchild.dataset.x11WasmXid) };
  }, {id, image, points});
  expect(result.screen).toEqual(expected);
  expect(result.xlib).toEqual(expected);
  const {child, grandchild} = result;
  const hits = [child, grandchild, child, id, child, id, id, id];
  expect(result.hits).toEqual(hits);
  expect(result.dom).toEqual(hits);
});

test("SHAPE changes expose only newly uncovered parent and child pixels", async ({ page }) => {
  await waitForX11Runtime(page);
  expect(await page.evaluate(() => {
    const m = /** @type {any} */ (window).Module;
    m._X11WasmTestShapeScene();
    return m._X11WasmTestShapeExposes();
  })).toBe(1);
});

test("SHAPE preserves client rectangles across resize and distinguishes empty input from default clip", async ({ page }) => {
  await waitForX11Runtime(page);
  const result = await page.evaluate(() => {
    const m = /** @type {any} */ (window).Module;
    const id = m._X11WasmTestShapeScene();
    const sample = () => [m._X11WasmTestShapePixel(33, 10), m._X11WasmTestShapePixel(36, 10),
      m._X11WasmTestShapePixel(17, 4)];
    const before = sample();
    m._X11WasmTestShapeResize(0);
    const resized = sample();
    m._X11WasmTestShapeResize(1);
    m.x11WasmBackend.flush();
    const rect = m.x11WasmBackend.resources.get(id).element.getBoundingClientRect();
    const input = document.elementFromPoint(rect.left + 17, rect.top + 4);
    return { before, resized, cleared: sample(), id, xlib: m._X11WasmTestShapeHit(17,4),
      dom:Number(input?.closest("[data-x11-wasm-xid]")?.getAttribute("data-x11-wasm-xid")) };
  });
  expect(result.before).toEqual([0x009900, 0x009900, 0xff00ff]);
  expect(result.resized).toEqual([0x2266ff, 0x009900, 0xff00ff]);
  expect(result.cleared).toEqual([0x2266ff, 0x009900, 0x2266ff]);
  expect(result.xlib).toBe(result.id);
  expect(result.dom).toBe(result.id);
});

test("SHAPE holes preserve the copy destination and generate GraphicsExpose", async ({ page }) => {
  await waitForX11Runtime(page);
  expect(await page.evaluate(() => {
    const m = /** @type {any} */ (window).Module;
    m._X11WasmTestShapeScene();
    return m._X11WasmTestShapeCopy();
  })).toBe(1);
});

test("root resize updates the presentation of shaped descendants", async ({ page }) => {
  await waitForX11Runtime(page);
  const result = await page.evaluate(() => {
    const m = /** @type {any} */ (window).Module;
    const backend = m.x11WasmBackend;
    const root = backend.resources.get(backend.rootWindow);
    // The browser host calls this same C entry point when its viewport changes.
    m._X11WasmResizeRoot(72, 90);
    const id = m._X11WasmTestShapeScene();
    backend.flush();
    const element = backend.resources.get(id).element;
    const pos = element.getBoundingClientRect();
    const hit = () => Number(document.elementFromPoint(pos.left+17, pos.top+10)
      ?.closest("[data-x11-wasm-xid]")?.getAttribute("data-x11-wasm-xid"));
    const child = Number(element.querySelector(".x11-wasm-window").dataset.x11WasmXid);
    const small = hit();
    m._X11WasmResizeRoot(root.width, root.height);
    backend.flush();
    return {small, large:hit(), id, child};
  });
  expect(result.small).toBe(result.id);
  expect(result.large).toBe(result.child);
});
