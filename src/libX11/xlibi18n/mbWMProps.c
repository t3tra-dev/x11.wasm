#include "XlibInt.h"

void
XmbSetWMProperties(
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
	    argv, argc, normalHints, wmHints, classHints, XStdICCTextStyle);
}
