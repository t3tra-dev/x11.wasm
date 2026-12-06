#include "XlibInt.h"

Colormap
XCopyColormapAndFree(Display *display, Colormap colormap)
{
    if (!BrowserColormapOrError(&display, colormap, X11_WASM_XREQ_COPY_COLORMAP_AND_FREE, 0))
        return None;
    X11WasmResource *source = BrowserColormapResource(colormap);
    Colormap copy = XCreateColormap(display, RootWindow(display, source->screen), source->visual, AllocNone);
    if (copy) {
        BrowserMoveColormapColors(source, BrowserColormapResource(copy), BrowserClientForDisplay(display)->id);
        if (display->cms.copy) display->cms.copy(display, colormap, copy);
    }
    return copy;
}
