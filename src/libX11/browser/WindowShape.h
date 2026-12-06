#ifndef X11WASM_BROWSER_WINDOW_SHAPE_H
#define X11WASM_BROWSER_WINDOW_SHAPE_H

#include "XlibInt.h"

int BrowserDrawableClipsInferiors(
    GC gc,
    X11WasmResource *resourcePtr);

int BrowserHasWindowShape(X11WasmResource *window, int input);

Region BrowserInheritedShape(X11WasmResource *window, int kind);

void BrowserSubtractWindow(Region region, X11WasmResource *child, X11WasmResource *origin);

#endif
