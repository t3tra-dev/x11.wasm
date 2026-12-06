#include "XlibInt.h"

Status
XQueryTree(
    Display *display,
    Window window,
    Window *rootReturn,
    Window *parentReturn,
    Window **childrenReturn,
    unsigned int *nchildrenReturn)
{
    X11WasmResource *resourcePtr;
    X11WasmResource *childPtr;
    Window *children = NULL;
    unsigned int count = 0;
    unsigned int index = 0;

    resourcePtr = BrowserWindowResourceOrError(&display, window,
	    X11_WASM_XREQ_QUERY_TREE);
    if (resourcePtr == NULL) {
	if (childrenReturn != NULL) *childrenReturn = NULL;
	if (nchildrenReturn != NULL) *nchildrenReturn = 0;
	return False;
    }
    for (childPtr = resourcePtr->firstChildPtr; childPtr != NULL;
	    childPtr = childPtr->nextSiblingPtr) {
	if (childPtr->type == X11_WASM_RESOURCE_WINDOW) {
	    count++;
	}
    }
    if (count > 0) {
	children = (Window *)ckalloc(sizeof(Window) * count);
	for (childPtr = resourcePtr->firstChildPtr; childPtr != NULL;
		childPtr = childPtr->nextSiblingPtr) {
	    if (childPtr->type == X11_WASM_RESOURCE_WINDOW) {
		children[index++] = (Window)childPtr->id;
	    }
	}
    }
    if (rootReturn != NULL) *rootReturn = RootWindow(display, resourcePtr->screen);
    if (parentReturn != NULL) {
	*parentReturn = resourcePtr->parent;
    }
    if (childrenReturn != NULL) {
	*childrenReturn = children;
    } else if (children != NULL) {
	ckfree(children);
    }
    if (nchildrenReturn != NULL) *nchildrenReturn = count;
    return True;
}
