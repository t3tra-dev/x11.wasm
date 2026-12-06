#include "XlibInt.h"

Status
XFetchName(
    Display *display,
    Window window,
    char **windowNameReturn)
{
    return BrowserFetchTextPropertyString(display, window, XA_WM_NAME,
	    windowNameReturn);
}

Status
XGetIconName(
    Display *display,
    Window window,
    char **iconNameReturn)
{
    return BrowserFetchTextPropertyString(display, window, XA_WM_ICON_NAME,
	    iconNameReturn);
}
