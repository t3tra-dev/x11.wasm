const { defineConfig } = require("@playwright/test");
const path = require("node:path");
const output = path.resolve(process.env.XTS_DIRECT_OUTPUT || path.join(__dirname, "../../build/xts-direct"));

module.exports = defineConfig({
  testDir: __dirname,
  testMatch: "direct.spec.cjs",
  fullyParallel: true,
  workers: 4,
  outputDir: path.join(output, "traces"),
  reporter: [["list"], ["json", { outputFile: path.join(output, "results.json") }]],
  use: { browserName: "chromium", trace: "retain-on-failure" },
});
