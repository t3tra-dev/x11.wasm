const { defineConfig } = require("@playwright/test");
const path = require("node:path");
const output = path.resolve(process.env.XTS_DIRECT_OUTPUT || path.join(__dirname, "../../build/xts-direct"));

module.exports = defineConfig({
  testDir: __dirname,
  testMatch: "direct.spec.cjs",
  fullyParallel: true,
  workers: 4,
  outputDir: path.join(output, "traces"),
  reporter: [["list"], ["./tet-reporter.cjs"], ["json", { outputFile: path.join(output, "results.json") }]],
  use: {
    browserName: "chromium",
    // Each page loads a Wasm executable. Preserve failure actions and screenshots
    // without archiving the executable as a network resource for every purpose.
    trace: { mode: "retain-on-failure", snapshots: false },
  },
});
