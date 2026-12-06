#include "XlibInt.h"

Status
XGetWMProtocols(
    Display *display,
    Window window,
    Atom **protocolsReturn,
    int *countReturn)
{
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *data = NULL;
    Atom *copyPtr = NULL;
    int status;
    unsigned long i;

    if ((protocolsReturn == NULL) || (countReturn == NULL)) {
	return False;
    }
    status = XGetWindowProperty(display, window, BrowserWmProtocolsAtom(), 0,
	    (long)(LONG_MAX / 4L), False, XA_ATOM, &actualType,
	    &actualFormat, &nitems, &bytesAfter, &data);
    if ((status != Success) || (actualType != XA_ATOM)
	    || (actualFormat != 32) || (bytesAfter != 0)
	    || ((nitems > 0) && (data == NULL))) {
	if (data != NULL) {
	    XFree(data);
	}
	return False;
    }
    if (nitems > 0) {
	copyPtr = (Atom *)ckalloc((size_t)nitems * sizeof(Atom));
	for (i = 0; i < nitems; i++) {
	    copyPtr[i] = BrowserPropertyAtomAt(data, i);
	}
    }
    if (data != NULL) {
	XFree(data);
    }
    *protocolsReturn = copyPtr;
    *countReturn = (int)nitems;
    return True;
}
