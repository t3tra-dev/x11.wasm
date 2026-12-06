#include "XlibInt.h"

int
XUnmapWindow(
    Display *display,
    Window window)
{
    X11WasmResource *resourcePtr = BrowserWindowResourceOrError(&display,
	    window, X11_WASM_XREQ_UNMAP_WINDOW);

    return BrowserUnmapWindowResource(resourcePtr, False);
}
