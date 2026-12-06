#include "XlibInt.h"

Atom *
XListProperties(
    Display *display,
    Window window,
    int *numPropertiesReturn)
{
    X11WasmResource *resourcePtr;
    X11WasmProperty *propertyPtr;
    Atom *atoms;
    int count = 0;
    int index = 0;

    if (numPropertiesReturn != NULL) {
	*numPropertiesReturn = 0;
    }
    if (!BrowserWaitForServer(display)) return NULL;
    resourcePtr = BrowserWindowResourceOrError(&display, window, X11_WASM_XREQ_LIST_PROPERTIES);
    if (resourcePtr == NULL) {
	return NULL;
    }
    for (propertyPtr = resourcePtr->propertyList; propertyPtr != NULL;
	    propertyPtr = propertyPtr->nextPtr) {
	count++;
    }
    if (count == 0) {
	return NULL;
    }
    atoms = (Atom *)ckalloc((size_t)count * sizeof(Atom));
    for (propertyPtr = resourcePtr->propertyList; propertyPtr != NULL;
	    propertyPtr = propertyPtr->nextPtr) {
	atoms[index++] = propertyPtr->atom;
    }
    if (numPropertiesReturn != NULL) {
	*numPropertiesReturn = count;
    }
    return atoms;
}
