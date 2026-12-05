const { test: base, expect } = require("@playwright/test");
const { createServer } = require("node:http");
const fs = require("node:fs");
const path = require("node:path");

const output = path.resolve(process.env.XTS_DIRECT_OUTPUT || path.join(__dirname, "../../build/xts-direct"));
const plan = JSON.parse(fs.readFileSync(path.join(output, "plan.json"), "utf8"));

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

for (const { category, name, script, purposes } of plan) {
  for (const purpose of purposes) {
    test(`${category} / ${name} TP ${purpose}`, async ({ page, xtsOrigin }) => {
      const messages = [];
      page.on("console", message => messages.push(message.text()));
      // Xst normally forks its tester, inheriting pristine globals in each byte order.
      const byteOrders = /^(?:Xproto|XIproto)\//.test(name) ? [1, 2] : [0];
      for (const byteOrder of byteOrders) {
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
            const result = await module.ccall("xts_run", "number", ["number", "number", "number"],
              [purpose, screens.length, byteOrder], { async: true });
            return { result, children };
          }, { purpose, byteOrder, children, primaryVisual: category === "xcms" ? "PseudoColor" : "TrueColor" });
          result = outcome.result;
          if (result === -1) {
            expect(outcome.children).toHaveLength(completed + 1);
            children.push(outcome.children[completed]);
          }
        } while (result === -1);
        expect(result, messages.join("\n")).toBe(0); // TET_PASS
      }
    });
  }
}
