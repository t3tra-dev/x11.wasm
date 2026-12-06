#include "XlibInt.h"

int
XResizeWindow(
    Display *display,
    Window window,
    unsigned int width,
    unsigned int height)
{
    XWindowChanges changes;
    changes.width = (int)width;
    changes.height = (int)height;
    return XConfigureWindow(display, window, CWWidth | CWHeight, &changes);
}
