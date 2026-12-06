#include "XlibInt.h"

void
BrowserWindowRootOffset(
    Window window,
    int *xPtr,
    int *yPtr)
{
    int x = 0;
    int y = 0;
    X11WasmResource *resourcePtr;

    for (resourcePtr = BrowserFindServerResource(window);
	    resourcePtr != NULL && !BrowserIsRoot(resourcePtr);
	    resourcePtr = BrowserFindServerResource(resourcePtr->parent)) {
	x += resourcePtr->x + (int)resourcePtr->borderWidth;
	y += resourcePtr->y + (int)resourcePtr->borderWidth;
    }
    if (xPtr != NULL) {
	*xPtr = x;
    }
    if (yPtr != NULL) {
	*yPtr = y;
    }
}

X11WasmResource *
BrowserWindowResource(
    Window window)
{
    X11WasmResource *resourcePtr = BrowserFindServerResource(window);

    if ((resourcePtr != NULL)
	    && (resourcePtr->type == X11_WASM_RESOURCE_WINDOW)) {
	return resourcePtr;
    }
    return NULL;
}

void
BrowserUnlinkChild(
    X11WasmResource *resourcePtr)
{
    X11WasmResource *parentPtr;

    if (resourcePtr == NULL) {
	return;
    }
    parentPtr = resourcePtr->parentPtr;
    if (parentPtr != NULL) {
	if (parentPtr->firstChildPtr == resourcePtr) {
	    parentPtr->firstChildPtr = resourcePtr->nextSiblingPtr;
	}
	if (parentPtr->lastChildPtr == resourcePtr) {
	    parentPtr->lastChildPtr = resourcePtr->prevSiblingPtr;
	}
    }
    if (resourcePtr->prevSiblingPtr != NULL) {
	resourcePtr->prevSiblingPtr->nextSiblingPtr =
		resourcePtr->nextSiblingPtr;
    }
    if (resourcePtr->nextSiblingPtr != NULL) {
	resourcePtr->nextSiblingPtr->prevSiblingPtr =
		resourcePtr->prevSiblingPtr;
    }
    resourcePtr->parentPtr = NULL;
    resourcePtr->prevSiblingPtr = NULL;
    resourcePtr->nextSiblingPtr = NULL;
}

void
BrowserLinkChildBefore(
    X11WasmResource *resourcePtr,
    X11WasmResource *parentPtr,
    X11WasmResource *siblingPtr)
{
    if ((resourcePtr == NULL) || (parentPtr == NULL)
	    || (resourcePtr == parentPtr) || (resourcePtr == siblingPtr)) {
	return;
    }
    BrowserUnlinkChild(resourcePtr);
    resourcePtr->parentPtr = parentPtr;
    resourcePtr->nextSiblingPtr = siblingPtr;
    if (siblingPtr != NULL) {
	resourcePtr->prevSiblingPtr = siblingPtr->prevSiblingPtr;
	siblingPtr->prevSiblingPtr = resourcePtr;
    } else {
	resourcePtr->prevSiblingPtr = parentPtr->lastChildPtr;
	parentPtr->lastChildPtr = resourcePtr;
    }
    if (resourcePtr->prevSiblingPtr != NULL) {
	resourcePtr->prevSiblingPtr->nextSiblingPtr = resourcePtr;
    } else {
	parentPtr->firstChildPtr = resourcePtr;
    }
    if (resourcePtr->nextSiblingPtr == NULL) {
	parentPtr->lastChildPtr = resourcePtr;
    }
}

void
BrowserLinkChildAfter(
    X11WasmResource *resourcePtr,
    X11WasmResource *parentPtr,
    X11WasmResource *siblingPtr)
{
    if ((resourcePtr == NULL) || (parentPtr == NULL)
	    || (resourcePtr == parentPtr) || (resourcePtr == siblingPtr)) {
	return;
    }
    BrowserUnlinkChild(resourcePtr);
    resourcePtr->parentPtr = parentPtr;
    resourcePtr->prevSiblingPtr = siblingPtr;
    if (siblingPtr != NULL) {
	resourcePtr->nextSiblingPtr = siblingPtr->nextSiblingPtr;
	siblingPtr->nextSiblingPtr = resourcePtr;
    } else {
	resourcePtr->nextSiblingPtr = parentPtr->firstChildPtr;
	parentPtr->firstChildPtr = resourcePtr;
    }
    if (resourcePtr->nextSiblingPtr != NULL) {
	resourcePtr->nextSiblingPtr->prevSiblingPtr = resourcePtr;
    } else {
	parentPtr->lastChildPtr = resourcePtr;
    }
    if (resourcePtr->prevSiblingPtr == NULL) {
	parentPtr->firstChildPtr = resourcePtr;
    }
}

void
BrowserLinkChildAtTop(
    X11WasmResource *resourcePtr,
    Window parent)
{
    X11WasmResource *parentPtr = BrowserWindowResource(parent);

    BrowserUnlinkChild(resourcePtr);
    if (parentPtr != NULL) {
	BrowserLinkChildBefore(resourcePtr, parentPtr, NULL);
    }
}

void
BrowserLinkChildAtBottom(
    X11WasmResource *resourcePtr,
    Window parent)
{
    X11WasmResource *parentPtr = BrowserWindowResource(parent);

    BrowserUnlinkChild(resourcePtr);
    if (parentPtr != NULL) {
	BrowserLinkChildAfter(resourcePtr, parentPtr, NULL);
    }
}

int
BrowserResourceIsVisible(
    X11WasmResource *resourcePtr)
{
    while (resourcePtr != NULL) {
	if ((resourcePtr->type == X11_WASM_RESOURCE_WINDOW)
		&& !resourcePtr->mapped) {
	    return 0;
	}
	if (BrowserIsRoot(resourcePtr)) {
	    return 1;
	}
	resourcePtr = (resourcePtr->parentPtr != NULL)
		? resourcePtr->parentPtr
		: BrowserFindServerResource(resourcePtr->parent);
    }
    return 0;
}

X11WasmResource *
BrowserWindowParentResource(
    X11WasmResource *resourcePtr)
{
    if ((resourcePtr == NULL) || (BrowserIsRoot(resourcePtr))) {
	return NULL;
    }
    if (resourcePtr->parentPtr != NULL) {
	return resourcePtr->parentPtr;
    }
    return BrowserWindowResource(resourcePtr->parent);
}

int
BrowserWindowTreeDepth(
    X11WasmResource *resourcePtr)
{
    int depth = 0;

    while ((resourcePtr != NULL)
	    && (!BrowserIsRoot(resourcePtr))) {
	resourcePtr = BrowserWindowParentResource(resourcePtr);
	depth++;
    }
    return depth;
}

X11WasmResource *
BrowserWindowAncestorResource(
    X11WasmResource *resourcePtr,
    int levels)
{
    while ((resourcePtr != NULL) && (levels > 0)) {
	resourcePtr = BrowserWindowParentResource(resourcePtr);
	levels--;
    }
    return resourcePtr;
}

X11WasmResource *
BrowserWindowCommonAncestorResource(
    X11WasmResource *sourcePtr,
    X11WasmResource *destPtr,
    int *upLevelsPtr,
    int *downLevelsPtr)
{
    X11WasmResource *sourceAncestorPtr = sourcePtr;
    X11WasmResource *destAncestorPtr = destPtr;
    int sourceDepth = BrowserWindowTreeDepth(sourcePtr);
    int destDepth = BrowserWindowTreeDepth(destPtr);
    int upLevels = 0;
    int downLevels = 0;

    while (sourceDepth > destDepth) {
	sourceAncestorPtr = BrowserWindowParentResource(sourceAncestorPtr);
	sourceDepth--;
	upLevels++;
    }
    while (destDepth > sourceDepth) {
	destAncestorPtr = BrowserWindowParentResource(destAncestorPtr);
	destDepth--;
	downLevels++;
    }
    while ((sourceAncestorPtr != NULL) && (destAncestorPtr != NULL)
	    && (sourceAncestorPtr != destAncestorPtr)) {
	sourceAncestorPtr = BrowserWindowParentResource(sourceAncestorPtr);
	destAncestorPtr = BrowserWindowParentResource(destAncestorPtr);
	upLevels++;
	downLevels++;
    }
    if (sourceAncestorPtr != destAncestorPtr) {
	sourceAncestorPtr = NULL;
    }
    if (upLevelsPtr != NULL) {
	*upLevelsPtr = upLevels;
    }
    if (downLevelsPtr != NULL) {
	*downLevelsPtr = downLevels;
    }
    return sourceAncestorPtr;
}

int
BrowserWindowInTree(
    Window window,
    Window ancestor)
{
    X11WasmResource *resourcePtr;

    if ((window == None) || (ancestor == None)) {
	return 0;
    }
    if (window == ancestor) {
	return 1;
    }
    for (resourcePtr = BrowserFindServerResource(window);
	    resourcePtr != NULL && !BrowserIsRoot(resourcePtr);
	    resourcePtr = BrowserFindServerResource(resourcePtr->parent)) {
	if (resourcePtr->parent == ancestor) {
	    return 1;
	}
    }
    return 0;
}
