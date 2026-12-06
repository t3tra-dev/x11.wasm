#include "XlibInt.h"

Status
XGetClassHint(
    Display *display,
    Window window,
    XClassHint *classHintsReturn)
{
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *data = NULL;
    int status;
    int nameLength = 0;

    if (classHintsReturn == NULL) {
	return False;
    }
    classHintsReturn->res_name = NULL;
    classHintsReturn->res_class = NULL;
    status = XGetWindowProperty(display, window, XA_WM_CLASS, 0,
	    (long)(LONG_MAX / 4L), False, XA_STRING, &actualType,
	    &actualFormat, &nitems, &bytesAfter, &data);
    if ((status != Success) || (actualType != XA_STRING)
	    || (actualFormat != 8) || (nitems == 0) || (bytesAfter != 0)
	    || (data == NULL)) {
	if (data != NULL) {
	    XFree(data);
	}
	return False;
    }
    while ((nameLength < (int)nitems) && (data[nameLength] != '\0')) {
	nameLength++;
    }
    classHintsReturn->res_name = BrowserDupCountedString(data,
	    (int)nitems);
    classHintsReturn->res_class = BrowserDupCountedString(
	    (nameLength + 1 < (int)nitems) ? data + nameLength + 1 : NULL,
	    (nameLength + 1 < (int)nitems)
	    ? (int)nitems - nameLength - 1 : 0);
    XFree(data);
    return True;
}

Status
XGetCommand(
    Display *display,
    Window window,
    char ***argvReturn,
    int *argcReturn)
{
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *data = NULL;
    char **argv = NULL;
    int argc = 0;
    unsigned long offset = 0;
    int status;

    if (argvReturn != NULL) {
	*argvReturn = NULL;
    }
    if (argcReturn != NULL) {
	*argcReturn = 0;
    }
    if ((argvReturn == NULL) || (argcReturn == NULL)) {
	return False;
    }
    status = XGetWindowProperty(display, window, XA_WM_COMMAND, 0,
	    (long)(LONG_MAX / 4L), False, XA_STRING, &actualType,
	    &actualFormat, &nitems, &bytesAfter, &data);
    if ((status != Success) || (actualType != XA_STRING)
	    || (actualFormat != 8) || (bytesAfter != 0)
	    || ((nitems > 0) && (data == NULL))) {
	if (data != NULL) {
	    XFree(data);
	}
	return False;
    }
    while (offset < nitems) {
	unsigned long length = 0;

	while ((offset + length < nitems)
		&& (data[offset + length] != '\0')) {
	    length++;
	}
	argc++;
	offset += length + 1U;
    }
    if (argc > 0) {
	int out = 0;

	argv = (char **)ckalloc(sizeof(char *) * ((size_t)argc + 1U));
	offset = 0;
	while (offset < nitems) {
	    unsigned long length = 0;

	    while ((offset + length < nitems)
		    && (data[offset + length] != '\0')) {
		length++;
	    }
	    argv[out++] = BrowserDupCountedString(data + offset,
		    (int)length);
	    offset += length + 1U;
	}
	argv[out] = NULL;
    }
    XFree(data);
    *argvReturn = argv;
    *argcReturn = argc;
    return True;
}

Status
XGetTransientForHint(
    Display *display,
    Window window,
    Window *propWindowReturn)
{
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *data = NULL;
    int status;

    if (propWindowReturn != NULL) {
	*propWindowReturn = None;
    }
    if (propWindowReturn == NULL) {
	return False;
    }
    status = XGetWindowProperty(display, window, XA_WM_TRANSIENT_FOR, 0, 1,
	    False, AnyPropertyType, &actualType, &actualFormat, &nitems,
	    &bytesAfter, &data);
    if ((status != Success)
	    || ((actualType != XA_WM_TRANSIENT_FOR) && (actualType != XA_WINDOW))
	    || (actualFormat != 32) || (nitems < 1) || (bytesAfter != 0)
	    || (data == NULL)) {
	if (data != NULL) {
	    XFree(data);
	}
	return False;
    }
    *propWindowReturn = (Window)BrowserPropertyAtomAt(data, 0);
    XFree(data);
    return True;
}

XWMHints *
XGetWMHints(
    Display *display,
    Window window)
{
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *data = NULL;
    XWMHints *hints;
    int status = XGetWindowProperty(display, window, XA_WM_HINTS, 0,
	    (long)(LONG_MAX / 4L), False, XA_WM_HINTS, &actualType,
	    &actualFormat, &nitems, &bytesAfter, &data);

    if ((status != Success) || (actualType != XA_WM_HINTS)
	    || (actualFormat != 32) || (bytesAfter != 0)
	    || (data == NULL)
	    || (nitems * 4UL < (unsigned long)sizeof(XWMHints))) {
	if (data != NULL) {
	    XFree(data);
	}
	return NULL;
    }
    hints = XAllocWMHints();
    memcpy(hints, data, sizeof(XWMHints));
    XFree(data);
    return hints;
}

Status
XGetSizeHints(
    Display *display,
    Window window,
    XSizeHints *hintsReturn,
    Atom property)
{
    long supplied;

    return XGetWMSizeHints(display, window, hintsReturn, &supplied,
	    property);
}

Status
XGetNormalHints(
    Display *display,
    Window window,
    XSizeHints *hintsReturn)
{
    return XGetSizeHints(display, window, hintsReturn, XA_WM_NORMAL_HINTS);
}

Status
XGetZoomHints(
    Display *display,
    Window window,
    XSizeHints *hintsReturn)
{
    return XGetSizeHints(display, window, hintsReturn, XA_WM_ZOOM_HINTS);
}

Status
XGetIconSizes(
    Display *display,
    Window window,
    XIconSize **sizeListReturn,
    int *countReturn)
{
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *data = NULL;
    XIconSize *copyPtr;
    int count;
    int status;

    if (sizeListReturn != NULL) {
	*sizeListReturn = NULL;
    }
    if (countReturn != NULL) {
	*countReturn = 0;
    }
    status = XGetWindowProperty(display, window, XA_WM_ICON_SIZE, 0,
	    (long)(LONG_MAX / 4L), False, XA_WM_ICON_SIZE, &actualType,
	    &actualFormat, &nitems, &bytesAfter, &data);
    if ((status != Success) || (actualType != XA_WM_ICON_SIZE)
	    || (actualFormat != 32) || (bytesAfter != 0)
	    || (data == NULL) || (nitems == 0)
	    || ((nitems * 4UL) % sizeof(XIconSize)) != 0) {
	if (data != NULL) {
	    XFree(data);
	}
	return False;
    }
    count = (int)((nitems * 4UL) / sizeof(XIconSize));
    copyPtr = (XIconSize *)ckalloc((size_t)count * sizeof(XIconSize));
    memcpy(copyPtr, data, (size_t)count * sizeof(XIconSize));
    XFree(data);
    if (sizeListReturn != NULL) {
	*sizeListReturn = copyPtr;
    } else {
	XFree(copyPtr);
    }
    if (countReturn != NULL) {
	*countReturn = count;
    }
    return True;
}
