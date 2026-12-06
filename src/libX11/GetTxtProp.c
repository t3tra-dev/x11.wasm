#include "XlibInt.h"

Status
XGetTextProperty(
    Display *display,
    Window window,
    XTextProperty *textPropReturn,
    Atom property)
{
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *data = NULL;
    int status;

    if (textPropReturn == NULL) {
	return False;
    }
    memset(textPropReturn, 0, sizeof(*textPropReturn));
    status = XGetWindowProperty(display, window, property, 0,
	    (long)(LONG_MAX / 4L), False, AnyPropertyType, &actualType,
	    &actualFormat, &nitems, &bytesAfter, &data);
    if ((status != Success) || (actualType == None) || (actualFormat == 0)
	    || (bytesAfter != 0)) {
	if (data != NULL) {
	    XFree(data);
	}
	return False;
    }
    textPropReturn->value = data;
    textPropReturn->encoding = actualType;
    textPropReturn->format = actualFormat;
    textPropReturn->nitems = nitems;
    return True;
}

Status
XGetWMName(
    Display *display,
    Window window,
    XTextProperty *textPropReturn)
{
    return XGetTextProperty(display, window, textPropReturn, XA_WM_NAME);
}

Status
XGetWMIconName(
    Display *display,
    Window window,
    XTextProperty *textPropReturn)
{
    return XGetTextProperty(display, window, textPropReturn,
	    XA_WM_ICON_NAME);
}

Status
XGetWMClientMachine(
    Display *display,
    Window window,
    XTextProperty *textPropReturn)
{
    return XGetTextProperty(display, window, textPropReturn,
	    XA_WM_CLIENT_MACHINE);
}
