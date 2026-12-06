#include "browser/EventInt.h"

Bool
XCheckWindowEvent(
    Display *display,
    Window window,
    long mask,
    XEvent *event)
{
    long match[2];

    match[0] = (long)window;
    match[1] = mask;
    return BrowserFindQueuedEvent(display,
	    BrowserWindowMaskQueuedEvent, (XPointer)match, 1, event, False);
}
