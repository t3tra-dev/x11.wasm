#include "browser/CoreFont.h"

int XDrawImageString(Display *d, Drawable dr, GC gc, int x, int y, const char *s, int n)
{
    return BrowserDrawCoreString(d, dr, gc, x, y, s, n, 0, 1, NULL);
}
