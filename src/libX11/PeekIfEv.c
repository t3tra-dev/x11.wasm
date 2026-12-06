#include "browser/EventInt.h"

int
XPeekIfEvent(
    Display *display,
    XEvent *event,
    Bool (*predicate)(Display *display, XEvent *eventPtr, XPointer arg),
    XPointer arg)
{
    return BrowserFindIfQueuedEvent(display, predicate, arg, 0, event, True)
	    ? Success : BadImplementation;
}
