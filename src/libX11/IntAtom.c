#include "XlibInt.h"

Atom
XInternAtom(
    Display *display,
    _Xconst char *name,
    Bool onlyIfExists)
{
    return BrowserInternAtomBytes(display, name, name ? strlen(name) : 0, onlyIfExists);
}

Status
XInternAtoms(
    Display *display,
    char **names,
    int count,
    Bool onlyIfExists,
    Atom *atomsReturn)
{
    int i;
    Status status = True;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    if (!BrowserValidateBool(&display, onlyIfExists,
	    X11_WASM_XREQ_INTERN_ATOM)) {
	return False;
    }
    if (!BrowserValueOrError(&display, count, count >= 0,
	    X11_WASM_XREQ_INTERN_ATOM)) {
	return False;
    }
    if (count == 0) {
	return True;
    }
    if ((names == NULL) || (atomsReturn == NULL)) {
	return False;
    }
    for (i = 0; i < count; i++) {
	atomsReturn[i] = None;
    }
    for (i = 0; i < count; i++) {
	if (names[i] == NULL) {
	    status = False;
	    continue;
	}
	atomsReturn[i] = XInternAtom(display, names[i], onlyIfExists);
	if (atomsReturn[i] == None) {
	    status = False;
	}
    }
    return status;
}
