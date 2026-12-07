#ifndef X11WASM_BROWSER_EXTENSIONS_H
#define X11WASM_BROWSER_EXTENSIONS_H

#include <X11/Xlib.h>
#include <X11Wasm/Extensions.h>
#include <X11Wasm/Wire.h>

typedef struct {
    const char *name;
    unsigned char majorOpcode, firstEvent, firstError;
} X11WasmExtensionInfo;

typedef void (*X11WasmExtensionDispatch)(X11WasmWire *, const unsigned char *, size_t);

/* Metadata and hooks are immutable and must live for the instance's lifetime.
 * A NULL request handler advertises the extension only to direct clients. */
int X11WasmRegisterExtensionV1(const X11WasmExtensionInfo *, X11WasmExtensionDispatch,
        const void *hooks);
#define X11WasmRegisterExtension X11WasmRegisterExtensionV1
const void *X11WasmExtensionHooks(unsigned int opcode);
Bool BrowserExtensionEnabled(unsigned int opcode);

void BrowserStartExtensions(void);
size_t BrowserExtensionCount(void);
const X11WasmExtensionInfo *BrowserExtensionAt(size_t index, Bool wire);
const X11WasmExtensionInfo *BrowserFindExtension(const char *name, size_t length, Bool wire);
X11WasmExtensionDispatch BrowserExtensionRequest(unsigned int opcode);

#endif
