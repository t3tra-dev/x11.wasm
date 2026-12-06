#include "XlibInt.h"

int
XPutBackEvent(
    Display *display,
    XEvent *event)
{
    BrowserInitDisplay();
    if (event != NULL) {
        BrowserEnqueue(BrowserClientForDisplay(display), event, 0, 1);
    }
    return Success;
}
