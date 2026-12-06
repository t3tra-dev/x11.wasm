#include "XlibInt.h"

int
XMoveWindow(
    Display *display,
    Window window,
    int x,
    int y)
{
    XWindowChanges changes;
    changes.x = x;
    changes.y = y;
    return XConfigureWindow(display, window, CWX | CWY, &changes);
}
