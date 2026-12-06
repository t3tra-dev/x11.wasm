#include "browser/Drawing.h"

int XDrawArcs(Display *d, Drawable dr, GC g, XArc *arcs, int count)
{
    if (!arcs || count <= 0) return Success;
    X11WasmResource *resource = BrowserArcDrawable(&d, dr, &g);
    if (!resource) return Success;
    BrowserStrokeArcs(resource, g, arcs, count);
    return XNoOp(d);
}
