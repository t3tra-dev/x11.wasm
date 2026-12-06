#include "XlibInt.h"

int
XStoreColor(
    Display *display,
    Colormap colormap,
    XColor *color)
{
    return XStoreColors(display, colormap, color, (color != NULL) ? 1 : 0);
}
