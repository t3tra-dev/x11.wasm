#include "XlibInt.h"

int
XSetStipple(Display *display, GC gc, Pixmap stipple)
{
    XGCValues values = { .stipple = stipple };
    return XChangeGC(display, gc, GCStipple, &values);
}
