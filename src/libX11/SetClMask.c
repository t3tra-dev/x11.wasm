#include "XlibInt.h"

int
XSetClipMask(Display *display, GC gc, Pixmap pixmap)
{
    XGCValues values = { .clip_mask = pixmap };
    return XChangeGC(display, gc, GCClipMask, &values);
}
