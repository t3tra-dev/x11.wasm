#include "browser/CoreFont.h"

int XDrawText(Display *d, Drawable dr, GC gc, int x, int y, XTextItem *items, int n)
{
    return BrowserDrawTextItems(d, dr, gc, x, y, items, NULL, n);
}
