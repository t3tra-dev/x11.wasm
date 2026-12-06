#include "XlibInt.h"

char *
XGetAtomName(
    Display *display,
    Atom atom)
{
    size_t length;
    const char *source = BrowserAtomNameBytes(display, atom, &length);
    if (!source) return NULL;
    char *copy = ckalloc(length + 1);
    memcpy(copy, source, length + 1);
    return copy;
}

Status
XGetAtomNames(
    Display *display,
    Atom *atoms,
    int count,
    char **namesReturn)
{
    int i;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    if (!BrowserValueOrError(&display, count, count >= 0,
	    X11_WASM_XREQ_GET_ATOM_NAME)) {
	return False;
    }
    if (count == 0) {
	return True;
    }
    if ((atoms == NULL) || (namesReturn == NULL)) {
	return False;
    }
    for (i = 0; i < count; i++) {
	namesReturn[i] = NULL;
    }
    for (i = 0; i < count; i++) {
	namesReturn[i] = XGetAtomName(display, atoms[i]);
	if (namesReturn[i] == NULL) {
	    int j;

	    for (j = 0; j < i; j++) {
		if (namesReturn[j] != NULL) {
		    XFree(namesReturn[j]);
		    namesReturn[j] = NULL;
		}
	    }
	    return False;
	}
    }
    return True;
}
