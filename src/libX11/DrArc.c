#include "browser/Drawing.h"

int XDrawArc(Display *d, Drawable dr, GC g, int x, int y, unsigned int w,
        unsigned int h, int a1, int a2)
{
    X11WasmResource *resource = BrowserArcDrawable(&d, dr, &g);
    if (!resource || !BrowserValidateDrawableDimensions(&d, w, h, X11_WASM_XREQ_POLY_ARC))
        return Success;
    const int turn = 360 * 64;
    if (a2 > turn) a2 = turn;
    if (a2 < -turn) a2 = -turn;
    XArc arc = {x, y, w, h, a1 % turn, a2};
    BrowserStrokeArcs(resource, g, &arc, 1);
    return XNoOp(d);
}
