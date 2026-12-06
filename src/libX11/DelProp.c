#include "XlibInt.h"

int BrowserDeleteWindowProperty(Display *display, Window window, Atom property)
{
    X11WasmResource *resourcePtr;

    resourcePtr = BrowserWindowResourceOrError(&display, window,
	    X11_WASM_XREQ_DELETE_PROPERTY);
    if (resourcePtr == NULL) {
	return Success;
    }
    if (!BrowserPropertyAtomOrError(&display, property,
	    X11_WASM_XREQ_DELETE_PROPERTY)) {
	return Success;
    }
    if (BrowserDeleteProperty(resourcePtr, property)) {
	BrowserNotifyProperty(resourcePtr, property, PropertyDelete);
	BrowserApplyWindowMetadataProperty(window, property, NULL);
    }
    return Success;
}

int
XDeleteProperty(Display *display, Window window, Atom property)
{
    if (BrowserDeferDeleteProperty(display, window, property)) return Success;
    return BrowserDeleteWindowProperty(display, window, property);
}
