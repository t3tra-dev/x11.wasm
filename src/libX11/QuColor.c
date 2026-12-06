#include "XlibInt.h"

int
XQueryColor(
    Display *display,
    Colormap colormap,
    XColor *color)
{
    return XQueryColors(display, colormap, color, (color != NULL) ? 1 : 0);
}
