// @ts-check
// The versioned key also works when two copies of the package supply extensions.
const installation = Symbol.for("x11.wasm/extension/v1");

/**
 * @param {string} name
 * @param {string} library
 * @param {string} installer
 */
export function defineExtension(name, library, installer) {
  return Object.freeze({ name, [installation]: Object.freeze({ library, installer }) });
}

/**
 * @param {readonly import("../client.js").X11Extension[]} extensions
 */
export function selectedExtensions(extensions) {
  if (!Array.isArray(extensions)) throw new TypeError("extensions must be an array");
  const names = new Set();
  return extensions.map(extension => {
    const settings = extension?.[installation];
    if (!settings || typeof settings.library !== "string" || typeof settings.installer !== "string") {
      throw new TypeError("Expected an extension from x11.wasm/extensions");
    }
    if (names.has(extension.name)) throw new TypeError(`Duplicate X11 extension: ${extension.name}`);
    names.add(extension.name);
    return { name: extension.name, library: settings.library, installer: settings.installer };
  });
}
