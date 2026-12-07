import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { createHash } from "node:crypto";
import { mkdir, mkdtemp, readFile, readdir, rm, writeFile } from "node:fs/promises";
import { createServer } from "node:http";
import { tmpdir } from "node:os";
import { basename, extname, join, resolve } from "node:path";
import { chromium } from "@playwright/test";
import { build } from "vite";
import webpack from "webpack";
import { probeServers } from "./probe.mjs";

const tarball = process.argv[2];
assert(tarball, "Usage: node test/bundlers/test.mjs /path/to/x11.wasm-VERSION.tgz");
const consumer = await mkdtemp(join(tmpdir(), "x11-consumer-"));
const packageDir = join(consumer, "node_modules/x11.wasm");
const empty = { extensions: [], size: [29, 17], shape: { error: 1 } };
const shaped = { extensions: ["SHAPE"], size: [29, 17], shape: { version: [1, 1], rect: [2, 3, 9, 4] } };
const cases = {
  core: {
    entry: 'import {createX11Server} from "x11.wasm/core";',
    servers: ['createX11Server({root: "#one"})'],
    binaries: ["x11-core.wasm"], expected: [empty],
  },
  shape: {
    entry: 'import {createX11Server} from "x11.wasm/core"; import {shape} from "x11.wasm/extensions/shape";',
    // Both servers exist before any queries run, so leaked registration is observable.
    servers: ['createX11Server({root: "#one", extensions: enable ? [shape] : []})', 'createX11Server({root: "#two"})'],
    binaries: ["x11-core.wasm", "shape.wasm"], expected: [shaped, empty],
  },
  default: {
    entry: 'import {createX11Server} from "x11.wasm";',
    servers: ['createX11Server({root: "#one"})'],
    binaries: ["x11-server.wasm"],
    expected: [{ ...shaped, extensions: ["BIG-REQUESTS", "SHAPE", "XInputExtension", "XTEST"] }],
  },
};

// Each optional entry is also a standalone consumer. In particular, XTEST
// must work on core input without pulling XI, and direct-only extensions
// still require their own binary even though the wire listing is empty.
for (const [module, symbol, wireName] of [
  ["big-requests", "bigRequests", "BIG-REQUESTS"],
  ["xinput", "xinput", "XInputExtension"],
  ["xtest", "xtest", "XTEST"],
  ["screensaver", "screenSaver", null],
  ["x11-wasm", "x11Wasm", null],
]) {
  cases[module] = {
    entry: `import {createX11Server} from "x11.wasm/core"; import {${symbol}} from "x11.wasm/extensions/${module}";`,
    servers: [`createX11Server({root: "#one", extensions: enable ? [${symbol}] : []})`],
    binaries: ["x11-core.wasm", module + ".wasm"],
    expected: [{ ...empty, extensions: wireName ? [wireName] : [] }],
  };
}

const builders = {
  async vite(outDir) {
    await build({
      configFile: false, root: consumer, logLevel: "warn",
      build: { outDir, emptyOutDir: true },
    });
  },
  async webpack(outDir) {
    const compiler = webpack({
      mode: "production", context: consumer, entry: "./app.js", target: "web",
      output: { path: outDir, filename: "app.js" },
    });
    try {
      const stats = await new Promise((done, fail) =>
        compiler.run((err, result) => err ? fail(err) : done(result)));
      assert(!stats.hasErrors(), stats.toString({ all: false, errors: true, errorDetails: true }));
    } finally {
      await new Promise((done, fail) => compiler.close(err => err ? fail(err) : done()));
    }
    await writeFile(join(outDir, "index.html"), await readFile(join(consumer, "index.html")));
  },
};

async function wasmFiles(dir) {
  const files = await readdir(dir, { recursive: true });
  return files.filter(file => extname(file) === ".wasm");
}
async function hash(dir, file) {
  return createHash("sha256").update(await readFile(join(dir, file))).digest("hex");
}

async function checkBuild(browser, outDir, fixture, expectedFiles) {
  const files = await wasmFiles(outDir);
  const digests = await Promise.all(files.map(file => hash(outDir, file)));
  const emitted = Object.values(expectedFiles).sort();
  assert.deepEqual(digests.sort(), emitted, "Emitted Wasm differs from the selected package binaries");
  const types = { ".html": "text/html", ".js": "text/javascript", ".mjs": "text/javascript", ".wasm": "application/wasm" };
  const server = createServer(async (req, res) => {
    const { pathname } = new URL(req.url, "http://localhost");
    const file = pathname === "/" ? "index.html" : pathname.slice(1);
    try {
      const body = await readFile(join(outDir, file));
      res.writeHead(200, { "Content-Type": types[extname(file)] ?? "application/octet-stream" }).end(body);
    } catch {
      res.writeHead(404).end();
    }
  });
  await new Promise((done, fail) => { server.once("error", fail); server.listen(0, "127.0.0.1", done); });
  try {
    const scenarios = [{ enable: true, expected: fixture.expected, fetched: emitted }];
    if (fixture.binaries.length > 1) {
      // A consumer can import an optional extension and decide at startup whether to fetch it.
      scenarios.push({ enable: false, expected: fixture.servers.map(() => empty), fetched: [expectedFiles["x11-core.wasm"]] });
    }
    for (const { enable, expected, fetched } of scenarios) {
      const page = await browser.newPage();
      try {
        const received = new Set();
        page.on("response", response => {
          const path = new URL(response.url()).pathname.slice(1);
          if (response.ok() && path.endsWith(".wasm")) received.add(path);
        });
        await page.goto("http://127.0.0.1:" + server.address().port);
        assert.deepEqual(await page.evaluate(probeServers, enable), expected);
        const hashes = await Promise.all([...received].map(path => hash(outDir, path)));
        assert.deepEqual(hashes.sort(), fetched, "Browser did not fetch exactly the selected Wasm binaries");
      } finally {
        await page.close();
      }
    }
  } finally {
    await new Promise(done => server.close(done));
  }
}

try {
  await mkdir(packageDir, { recursive: true });
  execFileSync("tar", ["-xzf", resolve(tarball), "--strip-components=1", "-C", packageDir]);
  const packaged = await wasmFiles(packageDir);
  for (const file of packaged) {
    const module = await WebAssembly.compile(await readFile(join(packageDir, file)));
    const probes = WebAssembly.Module.exports(module).filter(({ name }) => /^(X11WasmTest|TkBrowserTest)/.test(name));
    assert.deepEqual(probes, [], file + " exports test probes");
  }
  await writeFile(join(consumer, "index.html"), '<!doctype html><div id="one"></div><div id="two"></div><script type="module" src="/app.js"></script>');
  const browser = await chromium.launch();
  try {
    for (const [name, fixture] of Object.entries(cases)) {
      const expectedFiles = Object.fromEntries(await Promise.all(fixture.binaries.map(async binary => {
        const matches = packaged.filter(file => basename(file) === binary);
        assert.equal(matches.length, 1, "Expected one packaged " + binary);
        return [binary, await hash(packageDir, matches[0])];
      })));
      await writeFile(join(consumer, "app.js"), fixture.entry +
        "\nglobalThis.startServers = enable => Promise.all([" + fixture.servers.join(",") + "]);\n");
      for (const [tool, bundle] of Object.entries(builders)) {
        const out = join(consumer, "dist", tool, name);
        await bundle(out);
        await checkBuild(browser, out, fixture, expectedFiles);
        console.log(tool + " / " + name + " passed (" + fixture.binaries.join(", ") + ")");
      }
    }
  } finally {
    await browser.close();
  }
} finally {
  await rm(consumer, { recursive: true, force: true });
}
