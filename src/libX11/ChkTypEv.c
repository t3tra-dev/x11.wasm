#include "browser/EventInt.h"

Bool
XCheckTypedEvent(
    Display *display,
    int eventType,
    XEvent *event)
{
    return BrowserFindTypedQueuedEvent(display, None, False, eventType, event);
}
