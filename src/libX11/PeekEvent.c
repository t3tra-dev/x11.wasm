#include "browser/EventInt.h"

int
XPeekEvent(
    Display *display,
    XEvent *event)
{
    return BrowserFindQueuedEvent(display, NULL, NULL, 0, event, True)
	    ? Success : BadImplementation;
}
