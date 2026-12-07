// @ts-check
import { defineExtension } from "./descriptor.js";

/** @type {import("../client.js").X11Extension} */
export const xtest = defineExtension("XTEST", new URL("./xtest.wasm?no-inline", import.meta.url).href, "X11WasmInstallXTest");
