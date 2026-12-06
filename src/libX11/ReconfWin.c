#include "XlibInt.h"
#include "browser/WindowManagement.h"

int
XConfigureWindow(
    Display *display,
    Window window,
    unsigned int valueMask,
    XWindowChanges *changes)
{
    return BrowserConfigureWindow(display, window, valueMask, changes, NULL);
}
