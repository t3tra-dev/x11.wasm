#include "browser/Drawing.h"

X11WasmResource *
BrowserArcDrawable(Display **display, Drawable drawable, GC *gc)
{
    X11WasmResource *resource = BrowserDrawableResourceOrError(display, drawable, X11_WASM_XREQ_POLY_ARC);
    if (!resource || !BrowserResolveDrawableGC(display, resource, drawable,
                                                           gc, X11_WASM_XREQ_POLY_ARC))
        return NULL;
    return resource;
}
