#include "XlibInt.h"

Status
XGetStandardColormap(
    Display *display,
    Window window,
    XStandardColormap *colormapReturn,
    Atom property)
{
    XStandardColormap *stdcmaps = NULL;
    int count = 0;

    if (colormapReturn == NULL) {
	return False;
    }
    memset(colormapReturn, 0, sizeof(*colormapReturn));
    if (!XGetRGBColormaps(display, window, &stdcmaps, &count, property)
	    || (stdcmaps == NULL) || (count <= 0)) {
	return False;
    }
    *colormapReturn = stdcmaps[0];
    XFree(stdcmaps);
    return True;
}
