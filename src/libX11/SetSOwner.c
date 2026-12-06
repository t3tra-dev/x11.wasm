#include "XlibInt.h"

int
XSetSelectionOwner(
    Display *display,
    Atom selection,
    Window owner,
    Time time)
{
    X11WasmSelectionOwner *ownerPtr;
    Window oldOwner;
    unsigned long serial;
    Time effectiveTime;

    BrowserInitDisplay();
    if (display == NULL) {
	display = &x11wasm_browserDisplay.display;
    }
    if (!BrowserPropertyAtomOrError(&display, selection,
	    X11_WASM_XREQ_SET_SELECTION_OWNER)) {
	return Success;
    }
    if ((owner != None) && (BrowserWindowResourceOrError(&display, owner,
	    X11_WASM_XREQ_SET_SELECTION_OWNER) == NULL)) {
	return Success;
    }
    serial = ++LastKnownRequestProcessed(display);
    BrowserSyncRequestState(display);
    effectiveTime = BrowserSelectionEventTime(time);
    ownerPtr = BrowserFindSelectionOwner(selection);
    oldOwner = (ownerPtr != NULL) ? ownerPtr->owner : None;
    if ((effectiveTime > x11wasm_eventTime)
	    || ((ownerPtr != NULL) && (effectiveTime < ownerPtr->time))) {
	return Success;
    }

    if (owner == None) {
	if (oldOwner != None) {
	    (void)BrowserQueueSelectionClear(ownerPtr->client, oldOwner, selection, effectiveTime,
		    serial);
	}
	BrowserDeleteSelectionOwner(selection);
	BrowserSyncSelectionOwner(selection, None, effectiveTime);
	return Success;
    }
    ownerPtr = BrowserCreateSelectionOwner(selection);
    if (ownerPtr == NULL) {
	return Success;
    }
    if (oldOwner != None && (oldOwner != owner || ownerPtr->client->display != display)) {
	(void)BrowserQueueSelectionClear(ownerPtr->client, oldOwner, selection, effectiveTime,
		serial);
    }
    ownerPtr->client = BrowserClientForDisplay(display);
    ownerPtr->owner = owner;
    ownerPtr->time = effectiveTime;
    BrowserSyncSelectionOwner(selection, owner, effectiveTime);
    return Success;
}
