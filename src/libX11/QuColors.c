#include "browser/Colormap.h"

int
XQueryColors(Display *display, Colormap id, XColor *colors, int count)
{
    if (!BrowserColormapOrError(&display, id, X11_WASM_XREQ_QUERY_COLORS, 0) ||
            !BrowserValidateCountedList(&display, colors, count, X11_WASM_XREQ_QUERY_COLORS))
        return Success;
    X11WasmResource *map = BrowserColormapResource(id);
    for (int i = 0; i < count; i++) {
        if (!BrowserPixelValid(map, colors[i].pixel)) {
            BrowserReportXError(display, BadValue, colors[i].pixel, X11_WASM_XREQ_QUERY_COLORS, 0);
            return Success;
        }
    }
    for (int i = 0; i < count; i++) BrowserLookupColorEntry(id, colors[i].pixel, &colors[i]);
    return Success;
}
