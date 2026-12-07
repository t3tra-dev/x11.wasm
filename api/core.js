// @ts-check
import { createX11App, serverFromModule } from "./client.js";
import { selectedExtensions } from "./extensions/descriptor.js";
export { createX11App };

/** @typedef {import("./client.js").AppOptions} AppOptions */
/** @typedef {import("./client.js").WireEndpoint} WireEndpoint */
/** @typedef {import("./client.js").X11Connection} X11Connection */
/** @typedef {import("./client.js").WindowOptions} WindowOptions */
/** @typedef {import("./client.js").X11Window} X11Window */
/** @typedef {import("./client.js").X11Display} X11Display */
/** @typedef {import("./client.js").ScreenOptions} ScreenOptions */
/** @typedef {import("./client.js").ServerOptions} ServerOptions */
/** @typedef {import("./client.js").X11Extension} X11Extension */

/**
 * Start a core X11 server with the selected extensions installed before any
 * display connects. Each instance owns its memory and extension registrations.
 * @param {ServerOptions} [options]
 */
export async function createX11Server({ extensions = [], ...options } = {}) {
  const selected = selectedExtensions(extensions);
  // @ts-expect-error Emscripten generates this module during the release build.
  const { default: instantiate } = await import("./x11-core.mjs");
  const native = await createX11App(moduleOptions => instantiate({
    ...moduleOptions,
    dynamicLibraries: selected.map(extension => extension.library),
    locateFile(/** @type {string} */ file) {
      if (file === "x11-core.wasm") return new URL("./x11-core.wasm", import.meta.url).href;
      return file;
    },
  }), options);
  for (const extension of selected) {
    if (!native.installX11WasmExtension(extension.installer)) {
      throw new Error(`Cannot register X11 extension: ${extension.name}`);
    }
  }
  return serverFromModule(native, options.screens?.length ?? 1);
}
