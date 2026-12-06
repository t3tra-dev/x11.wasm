#include "XlibInt.h"

int
XClearWindow(
    Display *display,
    Window window)
{
    return XClearArea(display, window, 0, 0, 0, 0, False);
}
