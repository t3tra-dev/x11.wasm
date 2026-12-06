#include "XlibInt.h"

int
XMoveResizeWindow(
    Display *display,
    Window window,
    int x,
    int y,
    unsigned int width,
    unsigned int height)
{
    XWindowChanges changes;
    changes.x = x;
    changes.y = y;
    changes.width = (int)width;
    changes.height = (int)height;
    return XConfigureWindow(display, window, CWX | CWY | CWWidth | CWHeight,
	    &changes);
}
