#include "XlibInt.h"

int
XSetIconName(
    Display *display,
    Window window,
    _Xconst char *name)
{
    const char *value = (name != NULL) ? name : "";
    int result = XChangeProperty(display, window, XA_WM_ICON_NAME, XA_STRING, 8,
	    PropModeReplace, (const unsigned char *)value, (int)strlen(value));

    return result;
}

int
XStoreName(
    Display *display,
    Window window,
    _Xconst char *name)
{
    const char *value = (name != NULL) ? name : "";
    int result = XChangeProperty(display, window, XA_WM_NAME, XA_STRING, 8,
	    PropModeReplace, (const unsigned char *)value, (int)strlen(value));

    return result;
}
