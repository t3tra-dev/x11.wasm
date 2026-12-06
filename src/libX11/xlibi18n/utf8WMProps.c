#include "XlibInt.h"

void
Xutf8SetWMProperties(
    Display *display,
    Window window,
    _Xconst char *windowName,
    _Xconst char *iconName,
    char **argv,
    int argc,
    XSizeHints *normalHints,
    XWMHints *wmHints,
    XClassHint *classHints)
{
    BrowserSetWMPropertiesFromStrings(display, window, windowName, iconName,
	    argv, argc, normalHints, wmHints, classHints, XUTF8StringStyle);
}
