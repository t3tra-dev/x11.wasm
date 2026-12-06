#include "XlibInt.h"

int
XCirculateSubwindowsUp(
    Display *display,
    Window window)
{
    return XCirculateSubwindows(display, window, RaiseLowest);
}
