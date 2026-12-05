// @ts-check

/**
 * @typedef {object} WireEndpoint
 * @property {(bytes: Uint8Array) => boolean} write
 * @property {(bytes: Uint8Array, offset?: number, length?: number) => number} readInto
 * @property {() => Promise<void>} waitReadable
 * @property {number} pending
 * @property {boolean} closed
 * @property {() => void} close
 */

/** @typedef {Readonly<WireEndpoint>} X11Connection */

/** @typedef {{x?:number, y?:number, width:number, height:number, background?:number, title?:string}} WindowOptions */
/** @typedef {{readonly id:number, map():void, unmap():void, destroy():void}} X11Window */
/** @typedef {{createWindow(options:WindowOptions):X11Window, close():void}} X11Display */
/** @typedef {{root?:HTMLElement|string, windowManager?:boolean}} ServerOptions */

/** @param {number} value @param {number} min @param {number} max @param {string} name */
function integer(value, min, max, name) {
  if (!Number.isInteger(value) || value < min || value > max) {
    throw new RangeError(`${name} must be an integer between ${min} and ${max}`);
  }
  return value;
}

/**
 * Start a statically linked Emscripten Xlib application in its own DOM root.
 * @template T
 * @param {(options: Record<string, unknown>) => Promise<T>} factory
 * @param {ServerOptions} [options]
 */
export function createX11App(factory, { root, windowManager = false } = {}) {
  const element = typeof root === "string" ? document.querySelector(root) : root;
  if (root !== undefined && !(element instanceof HTMLElement)) {
    throw new TypeError("root must be an HTML element or a matching selector");
  }
  return factory({ x11WasmRoot: element, x11WasmWindowManager: windowManager });
}

/**
 * Start an X server on a browser element. Each display or wire connection is
 * an independent X client sharing the screen of this server.
 * @param {ServerOptions} [options]
 */
export async function createX11Server(options) {
  // @ts-expect-error The native ES module is generated next to index.js by Emscripten.
  const { default: instantiate } = await import("./x11-server.mjs");
  const native = await createX11App(instantiate, options);
  return {
    /** @returns {X11Connection} */
    openConnection() { return native.openX11Connection(); },

    /**
     * Instantiate an Emscripten Xlib/XCB client linked with protocol/device.js.
     * @template T
     * @param {(options: Record<string, unknown>) => Promise<T>} factory
     * @param {Record<string, unknown>} [options]
     * @returns {Promise<T>}
     */
    connectClient(factory, options = {}) {
      return factory({ ...options, x11WasmServer: native });
    },

    /** @returns {X11Display} */
    openDisplay() {
      let display = native._XOpenDisplay(0);
      if (!display) throw new Error("Cannot open the browser display");
      const parent = native._XDefaultRootWindow(display);
      return {
        createWindow({ x = 0, y = 0, width, height, background = 0xffffff, title }) {
          if (!display) throw new Error("Display is closed");
          integer(x, -32768, 32767, "x");
          integer(y, -32768, 32767, "y");
          integer(width, 1, 65535, "width");
          integer(height, 1, 65535, "height");
          integer(background, 0, 0xffffff, "background");
          if (title !== undefined && (typeof title !== "string" || title.includes("\0"))) {
            throw new TypeError("title must be a string without NUL bytes");
          }
          const id = native._XCreateSimpleWindow(display, parent, x, y, width, height, 0, 0, background);
          if (!id) throw new Error("Cannot create the X window");
          let alive = true;
          function requireWindow() {
            if (!display || !alive) throw new Error("Window is closed");
          }
          if (title !== undefined) {
            try {
              native.ccall("XStoreName", "number", ["number", "number", "string"], [display, id, title]);
            } catch (error) {
              native._XDestroyWindow(display, id);
              throw error;
            }
          }
          return {
            id,
            map() { requireWindow(); native._XMapWindow(display, id); },
            unmap() { requireWindow(); native._XUnmapWindow(display, id); },
            destroy() {
              if (display && alive) native._XDestroyWindow(display, id);
              alive = false;
            },
          };
        },
        close() {
          if (display) native._XCloseDisplay(display);
          display = 0;
        },
      };
    },
  };
}
