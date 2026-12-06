#include "browser/CoreFont.h"

int
XQueryTextExtents16(Display *display, XID fontId, const XChar2b *string, int count,
        int *direction, int *ascent, int *descent, XCharStruct *overall)
{
    return BrowserQueryTextMetrics(display, fontId, NULL, string, count, direction,
            ascent, descent, overall);
}
