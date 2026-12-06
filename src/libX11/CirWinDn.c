#include "XlibInt.h"

int
XCirculateSubwindowsDown(
    Display *display,
    Window window)
{
    return XCirculateSubwindows(display, window, LowerHighest);
}
