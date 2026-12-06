#include "XlibInt.h"

int
XUnloadFont(
    Display *display,
    Font font)
{
    X11WasmResource *resource = BrowserFontResourceOrError(&display, font, X11_WASM_XREQ_CLOSE_FONT);
    if (resource) BrowserFreeReferencedResource(resource);
    return Success;
}
