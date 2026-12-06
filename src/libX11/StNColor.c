#include "browser/Colormap.h"

int
XStoreNamedColor(Display *display, Colormap id, _Xconst char *name, unsigned long pixel, int flags)
{
    if (!BrowserColormapOrError(&display, id, X11_WASM_XREQ_STORE_NAMED_COLOR, 0)) return Success;
    if (!BrowserValueOrError(&display, flags, !(flags & ~(DoRed | DoGreen | DoBlue)), X11_WASM_XREQ_STORE_NAMED_COLOR))
        return Success;
    XColor color;
    if (!BrowserParseColor(name, &color)) {
        BrowserReportXError(display, BadName, id, X11_WASM_XREQ_STORE_NAMED_COLOR, 0);
        return Success;
    }
    color.pixel = pixel;
    color.flags = flags;
    BrowserStoreColors(display, BrowserColormapResource(id), &color, 1, X11_WASM_XREQ_STORE_NAMED_COLOR);
    return Success;
}
