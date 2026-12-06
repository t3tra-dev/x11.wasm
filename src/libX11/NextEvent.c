#include "browser/EventInt.h"

int
XNextEvent(
    Display *display,
    XEvent *event)
{
    return BrowserFindQueuedEvent(display, NULL, NULL, 1, event, True)
	    ? Success : BadImplementation;
}
