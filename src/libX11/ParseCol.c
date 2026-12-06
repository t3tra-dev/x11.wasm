#include "XlibInt.h"

Status
XParseColor(
    Display *display,
    Colormap colormap,
    _Xconst char *spec,
    XColor *color)
{
    if (!BrowserColormapOrError(&display, colormap,
	    X11_WASM_XREQ_LOOKUP_COLOR, 0)) {
	return False;
    }
    return BrowserParseColor(spec, color) ? True : False;
}
