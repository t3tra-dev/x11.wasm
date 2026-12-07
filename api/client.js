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
/** @typedef {{root:HTMLElement|string, defaultVisual?:"TrueColor"|"PseudoColor"|"GrayScale"}} ScreenOptions */
/** @typedef {{root?:HTMLElement|string, screens?:readonly ScreenOptions[], windowManager?:boolean, browserWheelEvents?:boolean}} AppOptions */
/** @typedef {import("./extensions/descriptor.js").X11Extension} X11Extension */
/** @typedef {AppOptions & {extensions?:readonly X11Extension[]}} ServerOptions */

/**
 * The subset of the Emscripten module used by the public server.
 * @typedef {object} NativeServer
 * @property {() => X11Connection} openX11Connection
 * @property {(name:string, result:string, types:string[], args:(string|number)[])=>number} ccall
 * @property {(name:number)=>number} _XOpenDisplay
 * @property {(display:number)=>number} _XDefaultRootWindow
 * @property {(display:number, parent:number, x:number, y:number, width:number, height:number, border:number, pixel:number, background:number)=>number} _XCreateSimpleWindow
 * @property {(display:number, window:number)=>number} _XDestroyWindow
 * @property {(display:number, window:number)=>number} _XMapWindow
 * @property {(display:number, window:number)=>number} _XUnmapWindow
 * @property {(display:number)=>number} _XCloseDisplay
 */

/** @param {number} value @param {number} min @param {number} max @param {string} name */
function integer(value, min, max, name) {
  if (!Number.isInteger(value) || value < min || value > max) {
    throw new RangeError(`${name} must be an integer between ${min} and ${max}`);
  }
  return value;
}

/** @param {HTMLElement|string} root @returns {HTMLElement} */
function screenElement(root) {
  const element = typeof root === "string" ? document.querySelector(root) : root;
  if (!(element instanceof HTMLElement)) {
    throw new TypeError("root must be an HTML element or a matching selector");
  }
  return element;
}

/**
 * Start a statically linked Emscripten Xlib application in its own DOM root.
 * @template T
 * @param {(options: Record<string, unknown>) => Promise<T>} factory
 * @param {AppOptions} [options]
 */
export function createX11App(factory, { root, screens, windowManager = false, browserWheelEvents = true } = {}) {
  if (typeof browserWheelEvents !== "boolean") throw new TypeError("browserWheelEvents must be a boolean");
  const moduleOptions = { x11WasmWindowManager: windowManager, x11WasmBrowserWheelEvents: browserWheelEvents };
  if (screens === undefined) {
    return factory({ ...moduleOptions, x11WasmRoot: root === undefined ? undefined : screenElement(root) });
  }
  if (root !== undefined) throw new TypeError("Specify root or screens");
  if (!Array.isArray(screens) || screens.length < 1 || screens.length > 255) {
    throw new RangeError("screens must contain 1 to 255 screen descriptions");
  }
  const configured = screens.map(({ root, defaultVisual }) => {
    if (defaultVisual !== undefined && !["TrueColor", "PseudoColor", "GrayScale"].includes(defaultVisual)) {
      throw new TypeError("Unknown defaultVisual");
    }
    return { root: screenElement(root), defaultVisual };
  });
  for (let i = 0; i < configured.length; ++i) {
    for (let j = 0; j < i; ++j) {
      if (configured[i].root.contains(configured[j].root) || configured[j].root.contains(configured[i].root)) {
        throw new TypeError("Each screen requires a separate root element");
      }
    }
  }
  return factory({ ...moduleOptions, x11WasmRoot: configured[0].root, x11WasmScreens: configured });
}

/**
 * @param {NativeServer} native
 * @param {number} screenCount
 */
export function serverFromModule(native, screenCount) {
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

    /** @param {{screen?:number}} [options] @returns {X11Display} */
    openDisplay({ screen = 0 } = {}) {
      integer(screen, 0, screenCount - 1, "screen");
      let display = screen === 0 ? native._XOpenDisplay(0) :
        native.ccall("XOpenDisplay", "number", ["string"], [`browser:0.${screen}`]);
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
