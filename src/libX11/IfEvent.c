#include "browser/EventInt.h"

int
XIfEvent(
    Display *display,
    XEvent *event,
    Bool (*predicate)(Display *display, XEvent *eventPtr, XPointer arg),
    XPointer arg)
{
    return BrowserFindIfQueuedEvent(display, predicate, arg, 1, event, True)
	    ? Success : BadImplementation;
}
