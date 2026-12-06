#include "XlibInt.h"

void
XSetStandardColormap(
    Display *display,
    Window window,
    XStandardColormap *colormap,
    Atom property)
{
    XSetRGBColormaps(display, window, colormap, (colormap != NULL) ? 1 : 0,
	    property);
}
