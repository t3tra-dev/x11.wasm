#include "XlibInt.h"

Status
XAllocNamedColor(
    Display *display,
    Colormap colormap,
    _Xconst char *name,
    XColor *screenDefReturn,
    XColor *exactDefReturn)
{
    XColor exactColor;
    XColor screenColor;

    if (!BrowserColormapOrError(&display, colormap,
	    X11_WASM_XREQ_ALLOC_NAMED_COLOR, 0)) {
	return False;
    }
    if (!BrowserParseColor(name, &exactColor)) {
	return False;
    }
    screenColor = exactColor;
    if (!XAllocColor(display, colormap, &screenColor)) {
	return False;
    }
    exactColor.pixel = screenColor.pixel;
    if (screenDefReturn != NULL) *screenDefReturn = screenColor;
    if (exactDefReturn != NULL) *exactDefReturn = exactColor;
    return True;
}
