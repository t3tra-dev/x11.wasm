#include "XlibInt.h"

Status
XGetWMColormapWindows(
    Display *display,
    Window window,
    Window **windows,
    int *count)
{
    Atom property = BrowserWmColormapWindowsAtom();
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *data = NULL;
    Window *copyPtr = NULL;
    int status;
    unsigned long i;

    status = XGetWindowProperty(display, window, property, 0,
	    (long)(LONG_MAX / 4L), False, XA_WINDOW, &actualType,
	    &actualFormat, &nitems, &bytesAfter, &data);
    if ((status != Success) || (actualType != XA_WINDOW)
	    || (actualFormat != 32) || (bytesAfter != 0)
	    || ((nitems > 0) && (data == NULL))) {
	if (data != NULL) {
	    XFree(data);
	}
	return False;
    }
    if (nitems > 0) {
	copyPtr = (Window *)ckalloc((size_t)nitems * sizeof(Window));
	for (i = 0; i < nitems; i++) {
	    copyPtr[i] = (Window)BrowserPropertyAtomAt(data, i);
	}
    }
    if (data != NULL) {
	XFree(data);
    }
    if (windows != NULL) {
	*windows = copyPtr;
    } else {
	if (copyPtr != NULL) {
	    XFree(copyPtr);
	}
    }
    if (count != NULL) {
	*count = (int)nitems;
    }
    return True;
}
