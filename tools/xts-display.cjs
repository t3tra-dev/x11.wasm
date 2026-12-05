// Run native X clients (including the X Test Suite) against the browser server.
const { chromium } = require("playwright");
const { spawn } = require("node:child_process");
const { once } = require("node:events");
const fs = require("node:fs/promises");
const os = require("node:os");
const path = require("node:path");
const net = require("node:net");

async function bridge(page, socket, id) {
  socket.on("error", () => socket.destroy());
  await page.evaluate((id) => {
    window.connections.set(id, window.server.openX11Connection());
  }, id);
  try {
    const output = async () => {
      while (!socket.destroyed) {
        const data = await page.evaluate(async (id) => {
          const stream = window.connections.get(id);
          await stream.waitReadable();
          const bytes = new Uint8Array(Math.min(stream.pending, 16384));
          stream.readInto(bytes);
          return bytes.length ? Array.from(bytes) : null;
        }, id);
        if (!data) break;
        if (!socket.write(Buffer.from(data))) await once(socket, "drain");
      }
    };
    const input = async () => {
      for await (const bytes of socket) {
        const ok = await page.evaluate(([id, data]) =>
          window.connections.get(id).write(Uint8Array.from(data)), [id, Array.from(bytes)]);
        if (!ok) break;
      }
    };
    await Promise.race([input(), output()]);
  } finally {
    socket.destroy();
    await page.evaluate((id) => {
      window.connections.get(id)?.close();
      window.connections.delete(id);
    }, id);
  }
}

async function main(command, args, tcp, profile, fontDir) {
  if (!command) throw new Error("Usage: node tools/xts-display.cjs [--tcp] [--profile FILE] [--font-dir DIR] COMMAND [ARG ...]");
  const dir = await fs.mkdtemp(path.join(os.tmpdir(), "x11-"));
  let display = path.join(dir, "X0");
  const dist = path.resolve(__dirname, profile ? "../build/wire-coverage" : "../build/browser");
  const browser = await chromium.launch();
  const listener = net.createServer();
  const sockets = new Set();
  try {
    const page = await browser.newPage();
    await page.route("http://x11.test/**", async (route) => {
      const name = new URL(route.request().url()).pathname.slice(1);
      if (!name) return route.fulfill({ contentType: "text/html", body: "<!doctype html><body></body>" });
      if (!["x11-server.js", "x11-server.wasm"].includes(name)) return route.abort();
      return route.fulfill({ path: path.join(dist, name) });
    });
    await page.goto("http://x11.test/");
    await page.addScriptTag({url: "/x11-server.js"});
    const fonts = [];
    if (fontDir) {
      for (const file of (await fs.readdir(fontDir)).filter(name => name.endsWith(".bdf")).sort()) {
        const contents = await fs.readFile(path.join(fontDir, file), "utf8");
        const name = /^FONT (.+)$/m.exec(contents)?.[1]?.trim();
        if (!name) throw new Error(`Missing FONT in ${file}`);
        fonts.push({ file, contents, name });
      }
      if (!fonts.length) throw new Error(`No BDF fonts in ${fontDir}`);
    }
    await page.evaluate(async (fonts) => {
      window.server = await createX11Server({ x11WasmImplicitWmState: false });
      if (fonts.length) {
        const fs = window.server.FS;
        fs.mkdirTree("/browser/fonts");
        for (const { file, contents } of fonts) fs.writeFile("/browser/fonts/" + file, contents);
        fs.writeFile("/browser/fonts/fonts.dir", [fonts.length,
          ...fonts.map(({ file, name }) => file + " " + name), ""].join("\n"));
      }
      window.connections = new Map();
    }, fonts);
    let next = 0;
    listener.on("connection", (socket) => {
      sockets.add(socket);
      socket.on("close", () => sockets.delete(socket));
      bridge(page, socket, ++next).catch((error) => {
        if (!page.isClosed() && !["EPIPE", "ECONNRESET"].includes(error.code)) console.error(error);
        socket.destroy();
      });
    });
    listener.listen(tcp ? { port: 0, host: "127.0.0.1" } : display);
    await once(listener, "listening");
    if (tcp) {
      const number = listener.address().port - 6000;
      if (number < 0) throw new Error("The ephemeral port must be above 6000 for X11");
      display = "127.0.0.1:" + number;
    }
    const child = spawn(command, args, {
      stdio: "inherit", env: { ...process.env, DISPLAY: display, XAUTHORITY: path.join(dir, "authority") },
    });
    const [code] = await once(child, "exit");
    if (profile) {
      const data = await page.evaluate(() => window.server.coverageProfile());
      await fs.writeFile(profile, Buffer.from(data, "base64"));
    }
    return code ?? 1;
  } finally {
    for (const socket of sockets) socket.destroy();
    if (listener.listening) await new Promise((resolve) => listener.close(resolve));
    await browser.close();
    await fs.rm(dir, { recursive: true, force: true });
  }
}
const args = process.argv.slice(2);
let tcp = false, profile, fontDir;
while (["--tcp", "--profile", "--font-dir"].includes(args[0])) {
  const option = args.shift();
  if (option === "--tcp") tcp = true;
  else if (option === "--profile") profile = args.shift();
  else fontDir = args.shift();
}
main(args.shift(), args, tcp, profile, fontDir).then((code) => { process.exitCode = code; })
  .catch((error) => { console.error(error); process.exitCode = 1; });
