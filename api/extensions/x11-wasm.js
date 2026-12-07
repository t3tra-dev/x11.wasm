// @ts-check
import { defineExtension } from "./descriptor.js";

/** @type {import("../client.js").X11Extension} */
export const x11Wasm = defineExtension("X11-WASM", new URL("./x11-wasm.wasm?no-inline", import.meta.url).href, "X11WasmInstallBrowserMarker");
