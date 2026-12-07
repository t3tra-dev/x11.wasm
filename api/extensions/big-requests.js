// @ts-check
import { defineExtension } from "./descriptor.js";

/** @type {import("../client.js").X11Extension} */
export const bigRequests = defineExtension("BIG-REQUESTS", new URL("./big-requests.wasm?no-inline", import.meta.url).href, "X11WasmInstallBigRequests");
