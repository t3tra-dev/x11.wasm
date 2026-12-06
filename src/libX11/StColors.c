#include "browser/Colormap.h"

int
XStoreColors(Display *display, Colormap id, XColor *colors, int count)
{
    if (BrowserColormapOrError(&display, id, X11_WASM_XREQ_STORE_COLORS, 0) &&
            BrowserValidateCountedList(&display, colors, count, X11_WASM_XREQ_STORE_COLORS))
        BrowserStoreColors(display, BrowserColormapResource(id), colors, count, X11_WASM_XREQ_STORE_COLORS);
    return Success;
}
