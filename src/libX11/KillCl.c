#include "XlibInt.h"

int
XKillClient(
    Display *display,
    XID resource)
{
    X11WasmResource *resourcePtr;
    X11WasmTrackedGC *gcPtr;
    unsigned long clientSerial;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    BrowserFlushPixmapRequests(display);
    resourcePtr = (resource != AllTemporary) ? BrowserFindServerResource(resource)
	    : NULL;
    gcPtr = ((resource != AllTemporary) && (resourcePtr == NULL))
	    ? BrowserTrackedGCForGContext((GContext)resource) : NULL;
    if ((resource != AllTemporary) && (resourcePtr == NULL)
	    && (gcPtr == NULL)) {
	(void)BrowserValueOrError(&display, (long)resource, 0,
		X11_WASM_XREQ_KILL_CLIENT);
	return Success;
    }
    if (resource == AllTemporary) {
        BrowserDeleteRetainedResources(True);
    } else {
        clientSerial = resourcePtr ? resourcePtr->clientSerial : gcPtr->clientSerial;
        for (BrowserClient *c = &x11wasm_primaryClient; c; c = c->next) {
            if (c->id == clientSerial) {
                /* An explicit KillClient is processed on the requesting connection. */
                BrowserDiscardPixmapRequests(c->display);
                BrowserCloseClientDisplay(c);
                return Success;
            }
        }
        BrowserDeleteClientResources(clientSerial);
    }
    return XNoOp(display);
}
