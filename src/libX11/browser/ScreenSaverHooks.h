#ifndef X11WASM_SCREEN_SAVER_HOOKS_H
#define X11WASM_SCREEN_SAVER_HOOKS_H

#include "XlibInt.h"

typedef struct {
    void (*notify)(int state, Bool forced);
    void (*closeClient)(BrowserClient *);
} BrowserScreenSaverHooks;

static inline const BrowserScreenSaverHooks *BrowserScreenSaverExtension(void)
{
    return X11WasmExtensionHooks(X11_WASM_SCREENSAVER_MAJOR_OPCODE);
}

#endif
