const { test, expect } = require("@playwright/test");
const fs = require("node:fs");
const path = require("node:path");

const output = path.resolve(process.env.XTS_DIRECT_OUTPUT || path.join(__dirname, "../../build/xts-direct"));
const plan = JSON.parse(fs.readFileSync(path.join(output, "plan.json"), "utf8"));

for (const { category, name, script, purposes } of plan) {
  for (const purpose of purposes) {
    test(`${category} / ${name} TP ${purpose}`, async ({ page }) => {
      const messages = [];
      page.on("console", message => messages.push(message.text()));
      await page.route("http://xts.test/**", route => {
        const file = new URL(route.request().url()).pathname.slice(1);
        if (!file) return route.fulfill({ contentType: "text/html", body: '<!doctype html><div id="root" style="width:1024px;height:768px"></div>' });
        if (file === script || file === script.replace(/\.js$/, ".wasm")) {
          return route.fulfill({ path: path.join(output, file),
            contentType: file.endsWith(".wasm") ? "application/wasm" : "text/javascript" });
        }
        return route.abort();
      });
      await page.goto("http://xts.test/");
      await page.addScriptTag({ url: "/" + script });
      const result = await page.evaluate(async number => {
        const module = await createDirectXts({ x11WasmRoot: "#root", x11WasmImplicitWmState: false });
        return module.ccall("xts_run", "number", ["number"], [number], { async: true });
      }, purpose);
      expect(result, messages.join("\n")).toBe(0); // TET_PASS
    });
  }
}
