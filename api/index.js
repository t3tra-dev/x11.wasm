// @ts-check
import { createX11App, serverFromModule } from "./client.js";
export { createX11App };

/** @typedef {import("./client.js").AppOptions} AppOptions */
/** @typedef {import("./client.js").WireEndpoint} WireEndpoint */
/** @typedef {import("./client.js").X11Connection} X11Connection */
/** @typedef {import("./client.js").WindowOptions} WindowOptions */
/** @typedef {import("./client.js").X11Window} X11Window */
/** @typedef {import("./client.js").X11Display} X11Display */
/** @typedef {import("./client.js").ScreenOptions} ScreenOptions */
/** @typedef {import("./client.js").AppOptions} ServerOptions */
/** @typedef {import("./client.js").X11Extension} X11Extension */

/**
 * Start the statically linked browser server with the default extensions.
 * @param {ServerOptions} [options]
 */
export async function createX11Server(options) {
  if (options && "extensions" in options) {
    throw new TypeError("Import createX11Server from x11.wasm/core to select extensions");
  }
  // @ts-expect-error Emscripten generates this module during the release build.
  const { default: instantiate } = await import("./x11-server.mjs");
  const native = await createX11App(instantiate, options);
  return serverFromModule(native, options?.screens?.length ?? 1);
}
