#include "XlibInt.h"
#include "browser/DisplayAccess.h"

int
BrowserScreenOrError(
    Display *display,
    int screen,
    int requestCode)
{
    if ((screen < 0) || (screen >= ScreenCount(display))) {
	(void)BrowserReportXError(display, BadValue, (XID)screen,
		requestCode, 0);
	return 0;
    }
    return 1;
}

Display *
BrowserAccessorDisplay(
    Display *display)
{
    return (display != NULL) ? display : X11WasmGetDisplay(NULL);
}
