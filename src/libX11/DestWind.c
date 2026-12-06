#include "XlibInt.h"

int
XDestroyWindow(
    Display *display,
    Window window)
{
    X11WasmResource *resourcePtr = BrowserWindowResourceOrError(&display,
	    window, X11_WASM_XREQ_DESTROY_WINDOW);

    if (resourcePtr == NULL) {
	return Success;
    }
    (void)BrowserDestroyWindowResource(resourcePtr);
    return Success;
}
