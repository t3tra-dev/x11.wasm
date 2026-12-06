#include "XlibInt.h"

int
XFreePixmap(
    Display *display,
    Pixmap pixmap)
{
    X11WasmResource *resource = BrowserPixmapResourceOrError(&display, pixmap,
            X11_WASM_XREQ_FREE_PIXMAP);
    if (resource) BrowserFreeReferencedResource(resource);
    return Success;
}
