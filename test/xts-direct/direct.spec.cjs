const { test: base, expect } = require("@playwright/test");
const { createServer } = require("node:http");
const fs = require("node:fs");
const path = require("node:path");

const output = path.resolve(process.env.XTS_DIRECT_OUTPUT || path.join(__dirname, "../../build/xts-direct"));
const plan = JSON.parse(fs.readFileSync(path.join(output, "plan.json"), "utf8"));
// Numeric TET result codes from the upstream tet_api.h.
const tetVerdicts = ["PASS", "FAIL", "UNRESOLVED", "NOTINUSE", "UNSUPPORTED", "UNTESTED", "UNINITIATED", "NORESULT"];

const assets = new Set(plan.flatMap(({ script }) => [script, script.replace(/\.js$/, ".wasm")]));
const root = '<!doctype html><link rel="icon" href="data:,"><style>.screen{width:1024px;height:768px}</style>' +
  '<div class="screen" id="root"></div><div class="screen" id="alternate"></div>';

// Serve the generated assets directly. Passing them through route.fulfill()
// records a base64 copy of each Wasm binary in every purpose's action trace.
const test = base.extend({
  xtsOrigin: [async ({}, use) => {
    const server = createServer((req, res) => {
      if (req.url === "/") {
        res.writeHead(200, { "Content-Type": "text/html" }).end(root);
        return;
      }
      const file = req.url.slice(1);
      if (!assets.has(file)) {
        res.writeHead(404).end();
        return;
      }
      res.setHeader("Content-Type", file.endsWith(".wasm") ? "application/wasm" : "text/javascript");
      fs.createReadStream(path.join(output, file))
        .on("error", error => res.destroy(error))
        .pipe(res);
    });
    await new Promise((resolve, reject) => {
      server.once("error", reject);
      server.listen(0, "127.0.0.1", resolve);
    });
    try {
      await use(`http://127.0.0.1:${server.address().port}`);
    } finally {
      await new Promise(resolve => server.close(resolve));
    }
  }, { scope: "worker" }],
});

function screenConfigurations(category, name) {
  if (/^Xlib3\/XDefault(?:Visual|Depth|Colormap)(?:OfScreen)?(?:_m)?$/.test(name)) {
    return ["TrueColor", "PseudoColor", "GrayScale"].map(primaryVisual => ({ primaryVisual, byteOrder: 0 }));
  }
  const primaryVisual = category === "xcms" ? "PseudoColor" : "TrueColor";
  // Xst normally forks its tester, inheriting pristine globals in each byte order.
  const byteOrders = /^(?:Xproto|XIproto)\//.test(name) ? [1, 2] : [0];
  return byteOrders.map(byteOrder => ({ primaryVisual, byteOrder }));
}

for (const { category, name, script, purposes, expectedVerdicts = {} } of plan) {
  for (const purpose of purposes) {
    test(`${category} / ${name} TP ${purpose}`, async ({ page, xtsOrigin }, testInfo) => {
      const messages = [];
      page.on("console", message => messages.push(message.text()));
      for (const { primaryVisual, byteOrder } of screenConfigurations(category, name)) {
        const children = [];
        let result;
        do {
          const completed = children.length;
          messages.length = 0;
          await page.goto(xtsOrigin);
          await page.addScriptTag({ url: "/" + script });
          const outcome = await page.evaluate(async ({ purpose, primaryVisual, byteOrder, children }) => {
            const screens = [
              { root: document.getElementById("root"), defaultVisual: primaryVisual },
              { root: document.getElementById("alternate"), defaultVisual: "PseudoColor" },
            ];
            const module = await createDirectXts({
              x11WasmScreens: screens, x11WasmImplicitWmState: false,
              x11WasmBrowserWheelEvents: false, x11XtsChildren: children,
            });
            const result = await new Promise((resolve, reject) => {
              module.x11XtsFinished = resolve;
              // A failed observer can leave the target asleep.
              module.x11XtsObserverFailed = resolve;
              Promise.resolve(module.ccall("xts_run", "number", ["number", "number", "number"],
                [purpose, screens.length, byteOrder], { async: true })).catch(reject);
            });
            return { result, children };
          }, { purpose, byteOrder, children, primaryVisual });
          result = outcome.result;
          if (result === -1) {
            expect(outcome.children).toHaveLength(completed + 1);
            children.push(outcome.children[completed]);
          }
        } while (result === -1);
        const verdict = tetVerdicts[result] ?? `UNKNOWN(${result})`;
        testInfo.annotations.push({ type: "TET", description: verdict });
        const context = [`Primary visual ${primaryVisual}`, ...messages];
        if (byteOrder) context.unshift(`Xst byte order ${byteOrder}`);
        expect.soft(verdict, context.join("\n")).toBe(expectedVerdicts[purpose] ?? "PASS");
      }
    });
  }
}
