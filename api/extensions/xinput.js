// @ts-check
import { defineExtension } from "./descriptor.js";

/** @type {import("../client.js").X11Extension} */
export const xinput = defineExtension("XInputExtension", new URL("./xinput.wasm?no-inline", import.meta.url).href, "X11WasmInstallXInput");
