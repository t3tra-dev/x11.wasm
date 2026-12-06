#include "XlibInt.h"

Window
XGetSelectionOwner(
    Display *display,
    Atom selection)
{
    BrowserFlushPixmapRequests(display);
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    if (!BrowserPropertyAtomOrError(&display, selection,
	    X11_WASM_XREQ_GET_SELECTION_OWNER)) {
	return None;
    }
    return BrowserSelectionOwnerWindow(selection);
}
