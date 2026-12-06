#include "browser/CoreFont.h"

int
XQueryTextExtents(Display *display, XID fontId, const char *string, int count,
        int *direction, int *ascent, int *descent, XCharStruct *overall)
{
    return BrowserQueryTextMetrics(display, fontId, string, NULL, count, direction,
            ascent, descent, overall);
}
