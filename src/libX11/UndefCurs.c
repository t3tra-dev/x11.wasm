#include "XlibInt.h"

int
XUndefineCursor(
    Display *display,
    Window window)
{
    return XDefineCursor(display, window, None);
}
