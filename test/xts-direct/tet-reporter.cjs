// Count each program/purpose once, including both byte orders and the final retry.
module.exports = class TetReporter {
  onBegin(_config, suite) {
    this.suite = suite;
  }

  onEnd() {
    const counts = new Map();
    for (const test of this.suite.allTests()) {
      const attempt = test.results.at(-1);
      const observed = attempt?.annotations.filter(a => a.type === "TET").map(a => a.description) ?? [];
      const verdict = [...new Set(observed)].join("/") || "NO VERDICT";
      counts.set(verdict, (counts.get(verdict) ?? 0) + 1);
    }
    console.log("XTS verdicts:", [...counts].sort().map(([name, count]) => `${name} ${count}`).join(", "));
  }
};
