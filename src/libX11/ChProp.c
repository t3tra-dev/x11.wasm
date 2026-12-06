#include "XlibInt.h"

int
BrowserChangeProperty(
    Display *display,
    Window window,
    Atom property,
    Atom type,
    int format,
    int mode,
    _Xconst unsigned char *data,
    int nelements)
{
    X11WasmResource *resourcePtr;
    X11WasmProperty *propertyPtr;
    int propertyBytes;
    int changed;

    resourcePtr = BrowserWindowResourceOrError(&display, window,
	    X11_WASM_XREQ_CHANGE_PROPERTY);
    if (resourcePtr == NULL) {
	return Success;
    }
    if (!BrowserPropertyAtomOrError(&display, property,
	    X11_WASM_XREQ_CHANGE_PROPERTY)
	    || !BrowserPropertyAtomOrError(&display, type,
		    X11_WASM_XREQ_CHANGE_PROPERTY)) {
	return Success;
    }
    if (nelements < 0) {
	(void)BrowserPropertyValueOrError(&display, (XID)nelements,
		X11_WASM_XREQ_CHANGE_PROPERTY);
	return Success;
    }
    propertyBytes = BrowserPropertyByteLength(format, nelements);
    if (propertyBytes < 0) {
	if (display == NULL) {
	    display = X11WasmGetDisplay(NULL);
	}
	(void)BrowserReportXError(display, BadLength, (XID)nelements,
		X11_WASM_XREQ_CHANGE_PROPERTY, 0);
	return Success;
    }
    propertyPtr = BrowserFindProperty(resourcePtr, property);
    if (!BrowserPropertyChangeOrError(&display, propertyPtr, property, type,
	    format, mode, X11_WASM_XREQ_CHANGE_PROPERTY)) {
	return Success;
    }
    if ((propertyBytes > 0) && (data == NULL)) {
	(void)BrowserPropertyValueOrError(&display, (XID)nelements,
		X11_WASM_XREQ_CHANGE_PROPERTY);
	return Success;
    }
    changed = BrowserSetProperty(resourcePtr, property, type, format, mode,
	    data, nelements);
    if (changed) {
	propertyPtr = BrowserFindProperty(resourcePtr, property);
	BrowserApplyWindowMetadataProperty(window, property, propertyPtr);
	BrowserSyncClipboardProperty(property, propertyPtr);
    }
    return Success;
}

int
XChangeProperty(Display *display, Window window, Atom property, Atom type,
        int format, int mode, const unsigned char *data, int nelements)
{
    if (BrowserDeferChangeProperty(display, window, property, type, format, mode, data, nelements))
        return Success;
    return BrowserChangeProperty(display, window, property, type, format, mode, data, nelements);
}
