#include "XlibInt.h"

Status
XGetRGBColormaps(
    Display *display,
    Window window,
    XStandardColormap **stdcmapsReturn,
    int *countReturn,
    Atom property)
{
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *data = NULL;
    const unsigned long mapElements = sizeof(XStandardColormap) / 4U;
    XStandardColormap *copyPtr;
    int count;
    int status;

    status = XGetWindowProperty(display, window, property, 0,
	    (long)(LONG_MAX / 4L), False, XA_RGB_COLOR_MAP, &actualType,
	    &actualFormat, &nitems, &bytesAfter, &data);
    if ((status != Success) || (actualType != XA_RGB_COLOR_MAP)
	    || (actualFormat != 32) || (bytesAfter != 0)
	    || (data == NULL) || (nitems < mapElements - 2)
	    || ((nitems >= mapElements) && (nitems % mapElements != 0))) {
	if (data != NULL) {
	    XFree(data);
	}
	return False;
    }
    if (nitems < mapElements) {
	/* Pre-ICCCM properties contain one map and omit killid. The
	 * earliest version also omits visualid. */
	XWindowAttributes attrs;

	if ((nitems == mapElements - 2)
		&& !XGetWindowAttributes(display, window, &attrs)) {
	    XFree(data);
	    return False;
	}
	count = 1;
	copyPtr = XAllocStandardColormap();
	memcpy(copyPtr, data, nitems * 4U);
	if (nitems == mapElements - 2) {
	    copyPtr->visualid =
		    XVisualIDFromVisual(DefaultVisualOfScreen(attrs.screen));
	}
	copyPtr->killid = None;
    } else {
	count = (int)(nitems / mapElements);
	copyPtr = (XStandardColormap *)ckalloc(nitems * 4U);
	memcpy(copyPtr, data, nitems * 4U);
    }
    XFree(data);
    if (stdcmapsReturn != NULL) {
	*stdcmapsReturn = copyPtr;
    } else {
	XFree(copyPtr);
    }
    if (countReturn != NULL) {
	*countReturn = count;
    }
    return True;
}
