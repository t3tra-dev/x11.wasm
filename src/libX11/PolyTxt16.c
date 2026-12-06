#include "browser/CoreFont.h"

int XDrawText16(Display *d, Drawable dr, GC gc, int x, int y, XTextItem16 *items, int n)
{
    return BrowserDrawTextItems(d, dr, gc, x, y, NULL, items, n);
}
