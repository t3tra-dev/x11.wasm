#include "XlibInt.h"

int
XMapRaised(
    Display *display,
    Window window)
{
    (void)XRaiseWindow(display, window);
    return XMapWindow(display, window);
}
