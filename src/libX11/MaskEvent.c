#include "browser/EventInt.h"

int
XMaskEvent(
    Display *display,
    long mask,
    XEvent *event)
{
    long match[2];

    match[0] = (long)None;
    match[1] = mask;
    return BrowserFindQueuedEvent(display, BrowserWindowMaskQueuedEvent,
	    (XPointer)match, 1, event, True)
	    ? Success : BadImplementation;
}
