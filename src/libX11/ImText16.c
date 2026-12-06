#include "browser/CoreFont.h"

int XDrawImageString16(Display *d, Drawable dr, GC gc, int x, int y, const XChar2b *s, int n)
{
    return BrowserDrawCoreString(d, dr, gc, x, y, s, n, 1, 1, NULL);
}
