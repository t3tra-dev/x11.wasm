#include "browser/EventInt.h"

int
XWindowEvent(
    Display *display,
    Window window,
    long mask,
    XEvent *event)
{
    long match[2] = {(long)window, mask};

    return BrowserFindQueuedEvent(display, BrowserWindowMaskQueuedEvent,
            (XPointer)match, 1, event, True)
	    ? Success : BadImplementation;
}
