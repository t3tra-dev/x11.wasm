#include "XlibInt.h"

const X11WasmExtensionInfo *
BrowserFindExtension(
    const char *name)
{
    size_t i;

    if (name == NULL) {
	return NULL;
    }
    for (i = 0; i < x11wasm_browserExtensionCount;
	    i++) {
	if (strcmp(name, x11wasm_browserExtensions[i].name) == 0) {
	    return &x11wasm_browserExtensions[i];
	}
    }
    return NULL;
}
