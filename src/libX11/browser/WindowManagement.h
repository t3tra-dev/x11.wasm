#ifndef X11WASM_BROWSER_WINDOW_MANAGEMENT_H
#define X11WASM_BROWSER_WINDOW_MANAGEMENT_H

#include "XlibInt.h"

int BrowserWindowSubstructureIsRedirected(
    Display *display,
    X11WasmResource *resourcePtr);

void BrowserPreserveMapUnderlay(Display *display, X11WasmResource *window);

int BrowserConfigureWindow(
    Display *display,
    Window window,
    unsigned int valueMask,
    XWindowChanges *changes,
    int *badMatch);

#endif
