#include "XlibInt.h"

Colormap *
XListInstalledColormaps(Display *display, Window window, int *countReturn)
{
    Colormap *colormaps;

    X11WasmResource *windowPtr = BrowserWindowResourceOrError(&display, window,
            X11_WASM_XREQ_LIST_INSTALLED_COLORMAPS);
    if (!windowPtr) {
	if (countReturn != NULL) *countReturn = 0;
	return NULL;
    }
    colormaps = (Colormap *)ckalloc(sizeof(Colormap));
    colormaps[0] = *BrowserScreenInstalledColormap(windowPtr->screen);
    if (countReturn != NULL) *countReturn = 1;
    return colormaps;
}
