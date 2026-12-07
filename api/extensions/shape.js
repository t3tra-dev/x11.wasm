// @ts-check
import { defineExtension } from "./descriptor.js";

/** @type {import("../client.js").X11Extension} */
export const shape = defineExtension("SHAPE", new URL("./shape.wasm?no-inline", import.meta.url).href, "X11WasmInstallShape");
