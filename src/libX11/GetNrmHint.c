#include "XlibInt.h"

Status
XGetWMSizeHints(
    Display *display,
    Window window,
    XSizeHints *hintsReturn,
    long *suppliedReturn,
    Atom property)
{
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *data = NULL;
    int status;

    if (hintsReturn != NULL) {
	memset(hintsReturn, 0, sizeof(*hintsReturn));
    }
    if (suppliedReturn != NULL) {
	*suppliedReturn = 0;
    }
    if (hintsReturn == NULL) {
	return False;
    }
    status = XGetWindowProperty(display, window, property, 0,
	    (long)(LONG_MAX / 4L), False, XA_WM_SIZE_HINTS, &actualType,
	    &actualFormat, &nitems, &bytesAfter, &data);
    if ((status != Success) || (actualType != XA_WM_SIZE_HINTS)
	    || (actualFormat != 32) || (bytesAfter != 0)
	    || !BrowserDecodeSizeHintsProperty(data, nitems, hintsReturn,
		    suppliedReturn)) {
	if (data != NULL) {
	    XFree(data);
	}
	return False;
    }
    XFree(data);
    return True;
}

Status
XGetWMNormalHints(
    Display *display,
    Window window,
    XSizeHints *hintsReturn,
    long *suppliedReturn)
{
    return XGetWMSizeHints(display, window, hintsReturn, suppliedReturn,
	    XA_WM_NORMAL_HINTS);
}
