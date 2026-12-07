// @ts-check
import { defineExtension } from "./descriptor.js";

/** @type {import("../client.js").X11Extension} */
export const screenSaver = defineExtension("MIT-SCREEN-SAVER", new URL("./screensaver.wasm?no-inline", import.meta.url).href, "X11WasmInstallScreenSaver");
