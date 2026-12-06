#include "XlibInt.h"

Window
BrowserWindowTransientFor(
    X11WasmResource *resourcePtr)
{
    X11WasmProperty *propertyPtr;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)) {
	return None;
    }
    propertyPtr = BrowserFindProperty(resourcePtr, XA_WM_TRANSIENT_FOR);
    if ((propertyPtr == NULL) || (propertyPtr->format != 32)
	    || (propertyPtr->nitems == 0) || (propertyPtr->data == NULL)) {
	return None;
    }
    return (Window)BrowserPropertyAtomAt(propertyPtr->data, 0);
}

X11WasmResource *
BrowserStackingResource(
    X11WasmResource *resourcePtr)
{
    X11WasmResource *currentPtr = resourcePtr;
    int guard = 0;

    while ((currentPtr != NULL) && (guard++ < 1024)) {
	X11WasmResource *parentPtr;

	if (BrowserIsRoot(currentPtr->parentPtr)) {
	    break;
	}
	parentPtr = (currentPtr->parentPtr != NULL)
		? currentPtr->parentPtr : BrowserWindowResource(currentPtr->parent);
	if ((parentPtr == NULL) || (parentPtr->type != X11_WASM_RESOURCE_WINDOW)
		|| (BrowserIsRoot(parentPtr))) {
	    break;
	}
	currentPtr = parentPtr;
    }
    return currentPtr;
}

int
BrowserTransientChainContains(
    X11WasmResource *resourcePtr,
    Window ancestor)
{
    Window transientFor;
    int guard = 0;

    if ((resourcePtr == NULL) || (ancestor == None)) {
	return 0;
    }
    transientFor = BrowserWindowTransientFor(resourcePtr);
    while ((transientFor != None) && (guard++ < 1024)) {
	X11WasmResource *parentPtr;

	if (transientFor == ancestor) {
	    return 1;
	}
	parentPtr = BrowserWindowResource(transientFor);
	if (parentPtr == NULL) {
	    return 0;
	}
	transientFor = BrowserWindowTransientFor(parentPtr);
    }
    return 0;
}

int
BrowserSiblingPrecedes(
    X11WasmResource *resourcePtr,
    X11WasmResource *siblingPtr)
{
    X11WasmResource *scanPtr;

    for (scanPtr = resourcePtr; scanPtr != NULL;
	    scanPtr = scanPtr->nextSiblingPtr) {
	if (scanPtr == siblingPtr) {
	    return 1;
	}
    }
    return 0;
}

static int
BrowserWindowRectanglesOverlap(
    X11WasmResource *firstPtr,
    X11WasmResource *secondPtr)
{
    long firstRight, firstBottom;
    long secondRight, secondBottom;

    if ((firstPtr == NULL) || (secondPtr == NULL)
	    || (firstPtr->type != X11_WASM_RESOURCE_WINDOW)
	    || (secondPtr->type != X11_WASM_RESOURCE_WINDOW)
	    || (firstPtr->parentPtr != secondPtr->parentPtr)
	    || !BrowserResourceIsVisible(firstPtr)
	    || !BrowserResourceIsVisible(secondPtr)
	    || (firstPtr->width == 0) || (firstPtr->height == 0)
	    || (secondPtr->width == 0) || (secondPtr->height == 0)) {
	return 0;
    }
    firstRight = (long)firstPtr->x + (long)firstPtr->width;
    firstBottom = (long)firstPtr->y + (long)firstPtr->height;
    secondRight = (long)secondPtr->x + (long)secondPtr->width;
    secondBottom = (long)secondPtr->y + (long)secondPtr->height;
    return ((long)firstPtr->x < secondRight)
	    && (firstRight > (long)secondPtr->x)
	    && ((long)firstPtr->y < secondBottom)
	    && (firstBottom > (long)secondPtr->y);
}

static int
BrowserWindowIsObscuredBySibling(
    X11WasmResource *resourcePtr,
    X11WasmResource *siblingPtr)
{
    X11WasmResource *scanPtr;

    if ((resourcePtr == NULL) || !BrowserResourceIsVisible(resourcePtr)) {
	return 0;
    }
    if (siblingPtr != NULL) {
	return BrowserSiblingPrecedes(resourcePtr, siblingPtr)
		&& BrowserWindowRectanglesOverlap(resourcePtr, siblingPtr);
    }
    for (scanPtr = resourcePtr->nextSiblingPtr; scanPtr != NULL;
	    scanPtr = scanPtr->nextSiblingPtr) {
	if (BrowserWindowRectanglesOverlap(resourcePtr, scanPtr)) {
	    return 1;
	}
    }
    return 0;
}

static int
BrowserWindowObscuresSibling(
    X11WasmResource *resourcePtr,
    X11WasmResource *siblingPtr)
{
    X11WasmResource *scanPtr;

    if ((resourcePtr == NULL) || !BrowserResourceIsVisible(resourcePtr)) {
	return 0;
    }
    if (siblingPtr != NULL) {
	return BrowserSiblingPrecedes(siblingPtr, resourcePtr)
		&& BrowserWindowRectanglesOverlap(resourcePtr, siblingPtr);
    }
    for (scanPtr = resourcePtr->prevSiblingPtr; scanPtr != NULL;
	    scanPtr = scanPtr->prevSiblingPtr) {
	if (BrowserWindowRectanglesOverlap(resourcePtr, scanPtr)) {
	    return 1;
	}
    }
    return 0;
}

void
BrowserSyncTransientStacking(void)
{
    X11WasmResource *resourcePtr;
    int resourceCount = 0;
    int pass;

    for (resourcePtr = x11wasm_browserDisplay.resourceList; resourcePtr != NULL;
	    resourcePtr = resourcePtr->nextPtr) {
	resourceCount++;
    }
    for (pass = 0; pass < resourceCount; pass++) {
	int changed = 0;

	for (resourcePtr = x11wasm_browserDisplay.resourceList; resourcePtr != NULL;
		resourcePtr = resourcePtr->nextPtr) {
	    Window transientFor = BrowserWindowTransientFor(resourcePtr);
	    X11WasmResource *parentPtr;
	    X11WasmResource *stackPtr;
	    X11WasmResource *parentStackPtr;
	    X11WasmResource *commonParentPtr;

	    if (transientFor == None) {
		continue;
	    }
	    parentPtr = BrowserWindowResource(transientFor);
	    if ((parentPtr == NULL) || (parentPtr == resourcePtr)
		    || BrowserTransientChainContains(parentPtr,
			    (Window)resourcePtr->id)) {
		continue;
	    }
	    stackPtr = BrowserStackingResource(resourcePtr);
	    parentStackPtr = BrowserStackingResource(parentPtr);
	    if ((stackPtr == NULL) || (parentStackPtr == NULL)
		    || (stackPtr == parentStackPtr)
		    || (stackPtr->parentPtr == NULL)
		    || (stackPtr->parentPtr != parentStackPtr->parentPtr)) {
		continue;
	    }
	    if (!BrowserSiblingPrecedes(stackPtr, parentStackPtr)) {
		continue;
	    }
	    commonParentPtr = stackPtr->parentPtr;
	    BrowserLinkChildAfter(stackPtr, commonParentPtr, parentStackPtr);
	    (void)X11WasmJsRestackWindow(BrowserJsXId(stackPtr->id),
		    BrowserJsXId(stackPtr->prevSiblingPtr != NULL
			    ? stackPtr->prevSiblingPtr->id : None));
	    changed = 1;
	}
	if (!changed) {
	    break;
	}
    }
}

void
BrowserRestackWindow(
    X11WasmResource *resourcePtr,
    unsigned int valueMask,
    XWindowChanges *changes)
{
    X11WasmResource *siblingPtr = NULL;
    X11WasmResource *parentPtr;
    int mode = Above;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)
	    || (BrowserIsRoot(resourcePtr))) {
	return;
    }
    parentPtr = BrowserWindowResource(resourcePtr->parent);
    if (parentPtr == NULL) {
	return;
    }
    if ((valueMask & CWStackMode) && (changes != NULL)) {
	mode = changes->stack_mode;
    }
    if ((valueMask & CWSibling) && (changes != NULL)) {
	siblingPtr = BrowserWindowResource(changes->sibling);
	if ((siblingPtr == resourcePtr)
		|| (siblingPtr == NULL)
		|| (siblingPtr->parentPtr != parentPtr)) {
	    siblingPtr = NULL;
	}
    }

    if ((mode == TopIf) || (mode == BottomIf) || (mode == Opposite)) {
	if ((mode != BottomIf) && BrowserWindowIsObscuredBySibling(resourcePtr, siblingPtr)) {
	    mode = Above;
	} else if ((mode != TopIf) && BrowserWindowObscuresSibling(resourcePtr, siblingPtr)) {
	    mode = Below;
	} else {
	    return;
	}
	/* In conditional modes the sibling only decides whether to restack. */
	siblingPtr = NULL;
    }

    if (mode == Below) {
	if (siblingPtr != NULL) {
	    BrowserLinkChildBefore(resourcePtr, parentPtr, siblingPtr);
	} else {
	    BrowserLinkChildAtBottom(resourcePtr, (Window)parentPtr->id);
	}
    } else if (siblingPtr != NULL) {
	BrowserLinkChildAfter(resourcePtr, parentPtr, siblingPtr);
    } else {
	BrowserLinkChildAtTop(resourcePtr, (Window)parentPtr->id);
    }
    (void)X11WasmJsRestackWindow(BrowserJsXId(resourcePtr->id),
	    BrowserJsXId(resourcePtr->prevSiblingPtr != NULL
		    ? resourcePtr->prevSiblingPtr->id : None));
    BrowserSyncTransientStacking();
}

X11WasmResource *
BrowserFindCirculateSubwindow(
    X11WasmResource *parentPtr,
    int direction,
    int *placePtr)
{
    X11WasmResource *resourcePtr;

    if ((parentPtr == NULL)
	    || (parentPtr->type != X11_WASM_RESOURCE_WINDOW)) {
	return NULL;
    }
    switch (direction) {
    case RaiseLowest:
	for (resourcePtr = parentPtr->firstChildPtr; resourcePtr != NULL;
		resourcePtr = resourcePtr->nextSiblingPtr) {
	    if (BrowserWindowIsObscuredBySibling(resourcePtr, NULL)) {
		if (placePtr != NULL) {
		    *placePtr = PlaceOnTop;
		}
		return resourcePtr;
	    }
	}
	break;
    case LowerHighest:
	for (resourcePtr = parentPtr->lastChildPtr; resourcePtr != NULL;
		resourcePtr = resourcePtr->prevSiblingPtr) {
	    if (BrowserWindowObscuresSibling(resourcePtr, NULL)) {
		if (placePtr != NULL) {
		    *placePtr = PlaceOnBottom;
		}
		return resourcePtr;
	    }
	}
	break;
    }
    return NULL;
}

X11WasmResource *
BrowserCirculateSubwindow(
    X11WasmResource *parentPtr,
    int direction,
    int *placePtr)
{
    X11WasmResource *resourcePtr;
    int place = PlaceOnTop;

    resourcePtr = BrowserFindCirculateSubwindow(parentPtr, direction, &place);
    if (resourcePtr == NULL) {
	return NULL;
    }
    if (place == PlaceOnTop) {
	BrowserLinkChildAtTop(resourcePtr, (Window)parentPtr->id);
    } else {
	BrowserLinkChildAtBottom(resourcePtr, (Window)parentPtr->id);
    }
    (void)X11WasmJsRestackWindow(BrowserJsXId(resourcePtr->id),
	    BrowserJsXId(resourcePtr->prevSiblingPtr != NULL
		    ? resourcePtr->prevSiblingPtr->id : None));
    BrowserSyncTransientStacking();
    if (placePtr != NULL) {
	*placePtr = place;
    }
    return resourcePtr;
}
