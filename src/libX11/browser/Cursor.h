#ifndef X11WASM_BROWSER_CURSOR_H
#define X11WASM_BROWSER_CURSOR_H

#include "XlibInt.h"

#pragma GCC visibility push(hidden)

void
BrowserStoreCursorColors(
    X11WasmResource *cursorPtr,
    XColor _Xconst *foreground,
    XColor _Xconst *background);
void
BrowserStoreGlyphCursorSnapshot(
    X11WasmResource *cursorPtr,
    unsigned int sourceChar,
    unsigned int maskChar,
    XColor _Xconst *foreground,
    XColor _Xconst *background);
int
BrowserCursorGlyphDefined(X11WasmResource *font, unsigned int code);

#pragma GCC visibility pop

#endif
