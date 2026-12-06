#include "XlibInt.h"

Status
XGetGeometry(
    Display *display,
    Drawable drawable,
    Window *rootReturn,
    int *xReturn,
    int *yReturn,
    unsigned int *widthReturn,
    unsigned int *heightReturn,
    unsigned int *borderWidthReturn,
    unsigned int *depthReturn)
{
    X11WasmResource *resourcePtr;

    if (rootReturn != NULL) {
	*rootReturn = None;
    }
    if (xReturn != NULL) *xReturn = 0;
    if (yReturn != NULL) *yReturn = 0;
    if (widthReturn != NULL) *widthReturn = 0;
    if (heightReturn != NULL) *heightReturn = 0;
    if (borderWidthReturn != NULL) *borderWidthReturn = 0;
    if (depthReturn != NULL) *depthReturn = 0;

    resourcePtr = BrowserDrawableResourceOrError(&display, drawable,
	    X11_WASM_XREQ_GET_GEOMETRY);
    if (resourcePtr == NULL) {
	return False;
    }
    if (rootReturn != NULL) *rootReturn = RootWindow(display, resourcePtr->screen);
    if (xReturn != NULL) *xReturn = resourcePtr->x;
    if (yReturn != NULL) *yReturn = resourcePtr->y;
    if (widthReturn != NULL) *widthReturn = resourcePtr->width;
    if (heightReturn != NULL) *heightReturn = resourcePtr->height;
    if (borderWidthReturn != NULL) *borderWidthReturn = resourcePtr->borderWidth;
    if (depthReturn != NULL) *depthReturn = resourcePtr->depth;
    return True;
}
