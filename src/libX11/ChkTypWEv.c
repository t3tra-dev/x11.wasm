#include "browser/EventInt.h"

Bool
XCheckTypedWindowEvent(
    Display *display,
    Window window,
    int eventType,
    XEvent *event)
{
    return BrowserFindTypedQueuedEvent(display, window, True, eventType, event);
}
