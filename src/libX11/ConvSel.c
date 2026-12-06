#include "XlibInt.h"

int
XConvertSelection(
    Display *display,
    Atom selection,
    Atom target,
    Atom property,
    Window requestor,
    Time time)
{
    Window owner;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    if (!BrowserPropertyAtomOrError(&display, selection,
	    X11_WASM_XREQ_CONVERT_SELECTION)
	    || !BrowserPropertyAtomOrError(&display, target,
		    X11_WASM_XREQ_CONVERT_SELECTION)
	    || !BrowserOptionalPropertyAtomOrError(&display, property,
		    X11_WASM_XREQ_CONVERT_SELECTION)) {
	return Success;
    }
    if (BrowserWindowResourceOrError(&display, requestor,
	    X11_WASM_XREQ_CONVERT_SELECTION) == NULL) {
	return Success;
    }
    BrowserClient *client = BrowserClientForDisplay(display);
    owner = BrowserSelectionOwnerWindow(selection);
    if (owner == None) {
	if (BrowserConvertExternalClipboardSelection(client, requestor, selection,
		target, property, time)) {
	    return Success;
	}
	(void)BrowserQueueSelectionNotify(client, requestor, selection, target, None,
		time);
	return Success;
    }
    if (!BrowserQueueSelectionRequest(client, owner, requestor, selection, target,
	    property, time)) {
	(void)BrowserQueueSelectionNotify(client, requestor, selection, target, None,
		time);
    }
    return Success;
}
