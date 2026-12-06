#include "browser/EventInt.h"

Bool
XCheckIfEvent(
    Display *display,
    XEvent *event,
    Bool (*predicate)(Display *display, XEvent *eventPtr, XPointer arg),
    XPointer arg)
{
    return BrowserFindIfQueuedEvent(display, predicate, arg, 1, event, False);
}
