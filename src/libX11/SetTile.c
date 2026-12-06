#include "XlibInt.h"

int
XSetTile(
    Display *display,
    GC gc,
    Pixmap tile)
{
    XGCValues values = { .tile = tile };
    return XChangeGC(display, gc, GCTile, &values);
}
