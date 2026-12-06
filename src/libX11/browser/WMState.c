#include "XlibInt.h"

void
BrowserSetWindowWmState(
    Window window,
    int state)
{
    X11WasmResource *resourcePtr = BrowserWindowResource(window);
    Atom property;
    X11WasmProperty *propertyPtr;
    long values[2] = {state, None};

    if (resourcePtr == NULL) {
	return;
    }
    property = XInternAtom(resourcePtr->display, "WM_STATE", False);
    propertyPtr = BrowserFindProperty(resourcePtr, property);
    if ((propertyPtr != NULL) && (propertyPtr->type == property)
	    && (propertyPtr->format == 32) && (propertyPtr->nitems == 2)
	    && (BrowserPropertyAtomAt(propertyPtr->data, 0) == (Atom)state)
	    && (BrowserPropertyAtomAt(propertyPtr->data, 1) == None)) {
	return;
    }
    (void)XChangeProperty(resourcePtr->display, window, property, property,
	    32, PropModeReplace, (unsigned char *)values, 2);
}

int
BrowserInitialWmStateForMap(
    Display *display,
    Window window)
{
    XWMHints *hints = XGetWMHints(display, window);
    int state = NormalState;

    if (hints != NULL) {
	if (hints->flags & StateHint) {
	    switch (hints->initial_state) {
	    case NormalState:
	    case IconicState:
	    case WithdrawnState:
		state = hints->initial_state;
		break;
	    default:
		break;
	    }
	}
	XFree(hints);
    }
    return state;
}

void
BrowserApplyWindowStateProperty(
    Window window,
    X11WasmProperty *propertyPtr)
{
    Display *display = X11WasmGetDisplay(NULL);
    Atom aboveAtom = XInternAtom(display, "_NET_WM_STATE_ABOVE", False);
    Atom maxVertAtom = XInternAtom(display, "_NET_WM_STATE_MAXIMIZED_VERT",
	    False);
    Atom maxHorzAtom = XInternAtom(display, "_NET_WM_STATE_MAXIMIZED_HORZ",
	    False);
    Atom fullscreenAtom = XInternAtom(display, "_NET_WM_STATE_FULLSCREEN",
	    False);
    int topmost = 0;
    int maxVert = 0;
    int maxHorz = 0;
    int fullscreen = 0;
    unsigned long i;

    if ((propertyPtr == NULL) || (propertyPtr->type != XA_ATOM)
	    || (propertyPtr->format != 32)) {
	BrowserSetWindowState(window, 0, 0, 0);
	return;
    }
    for (i = 0; i < propertyPtr->nitems; i++) {
	Atom atom = BrowserPropertyAtomAt(propertyPtr->data, i);

	if (atom == aboveAtom) {
	    topmost = 1;
	} else if (atom == maxVertAtom) {
	    maxVert = 1;
	} else if (atom == maxHorzAtom) {
	    maxHorz = 1;
	} else if (atom == fullscreenAtom) {
	    fullscreen = 1;
	}
    }
    BrowserSetWindowState(window, topmost, maxVert && maxHorz, fullscreen);
}

int
BrowserWindowHasStateAtom(
    X11WasmProperty *propertyPtr,
    Atom stateAtom)
{
    unsigned long i;

    if ((propertyPtr == NULL) || (propertyPtr->type != XA_ATOM)
	    || (propertyPtr->format != 32)) {
	return 0;
    }
    for (i = 0; i < propertyPtr->nitems; i++) {
	if (BrowserPropertyAtomAt(propertyPtr->data, i) == stateAtom) {
	    return 1;
	}
    }
    return 0;
}

void
BrowserApplyNetWmStateAtom(
    Window window,
    X11WasmResource *resourcePtr,
    Atom netWmStateAtom,
    long action,
    Atom stateAtom)
{
    X11WasmProperty *propertyPtr;
    int hasState;
    int shouldHaveState;

    if (stateAtom == None) {
	return;
    }
    propertyPtr = BrowserFindProperty(resourcePtr, netWmStateAtom);
    hasState = BrowserWindowHasStateAtom(propertyPtr, stateAtom);
    shouldHaveState = hasState;
    if (action == 0L) {
	shouldHaveState = 0;
    } else if (action == 1L) {
	shouldHaveState = 1;
    } else if (action == 2L) {
	shouldHaveState = !hasState;
    }
    if (shouldHaveState == hasState) {
	return;
    }
    if (shouldHaveState) {
	(void)XChangeProperty(&x11wasm_browserDisplay.display, window,
		netWmStateAtom, XA_ATOM, 32, PropModeAppend,
		(const unsigned char *)&stateAtom, 1);
    } else {
	unsigned long count = (propertyPtr != NULL) ? propertyPtr->nitems : 0;
	Atom *atoms = NULL;
	unsigned long i;
	int outCount = 0;

	if (count > 0) {
	    atoms = (Atom *)ckalloc((size_t)count * sizeof(Atom));
	}
	for (i = 0; i < count; i++) {
	    Atom atom = BrowserPropertyAtomAt(propertyPtr->data, i);

	    if (atom != stateAtom) {
		atoms[outCount++] = atom;
	    }
	}
	if (outCount > 0) {
	    (void)XChangeProperty(&x11wasm_browserDisplay.display, window,
		    netWmStateAtom, XA_ATOM, 32, PropModeReplace,
		    (const unsigned char *)atoms, outCount);
	} else {
	    (void)XDeleteProperty(&x11wasm_browserDisplay.display, window,
		    netWmStateAtom);
	}
	if (atoms != NULL) {
	    ckfree(atoms);
	}
    }
}

void
BrowserApplyNetWmStateClientMessage(
    XClientMessageEvent *eventPtr)
{
    X11WasmResource *resourcePtr;
    Atom netWmStateAtom = BrowserNetWmStateAtom();
    Atom stateAtoms[2];
    long action;
    int i;

    if ((eventPtr == NULL) || (eventPtr->type != ClientMessage)
	    || (eventPtr->message_type != netWmStateAtom)
	    || (eventPtr->format != 32) || (eventPtr->window == None)) {
	return;
    }
    resourcePtr = BrowserFindServerResource(eventPtr->window);
    if (resourcePtr == NULL) {
	return;
    }
    action = eventPtr->data.l[0];
    stateAtoms[0] = (Atom)eventPtr->data.l[1];
    stateAtoms[1] = (Atom)eventPtr->data.l[2];
    for (i = 0; i < 2; i++) {
	if ((i > 0) && (stateAtoms[i] == stateAtoms[0])) {
	    continue;
	}
	BrowserApplyNetWmStateAtom(eventPtr->window, resourcePtr,
		netWmStateAtom, action, stateAtoms[i]);
    }
}
