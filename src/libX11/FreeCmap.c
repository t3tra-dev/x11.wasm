#include "XlibInt.h"

int
XFreeColormap(
    Display *display,
    Colormap colormap)
{
    if (!BrowserColormapOrError(&display, colormap,
	    X11_WASM_XREQ_FREE_COLORMAP, 0)) {
	return Success;
    }
    int index = BrowserColormapScreen(colormap);
    if (index >= 0 && colormap == DefaultColormap(display, index)) {
	return Success;
    }
    X11WasmDeleteResource(colormap);
    return Success;
}
