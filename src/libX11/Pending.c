#include "XlibInt.h"

EMSCRIPTEN_KEEPALIVE int
XEventsQueued(
    Display *display,
    int mode)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    if (!display->qlen && mode == QueuedAfterFlush) {
	(void)XFlush(display);
    }
    return display->qlen;
}

int
XPending(
    Display *display)
{
    return XEventsQueued(display, QueuedAfterFlush);
}
