#include "XlibInt.h"

Window
XCreateWindow(
    Display *display,
    Window parent,
    int x,
    int y,
    unsigned int width,
    unsigned int height,
    unsigned int borderWidth,
    int depth,
    unsigned int clazz,
    Visual *visual,
    unsigned long valueMask,
    XSetWindowAttributes *attributes)
{
    X11WasmResource *parentPtr;
    X11WasmResource *resourcePtr;
    unsigned int windowDepth;
    unsigned int windowClass;
    Colormap colormap = None;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    parentPtr = BrowserWindowResourceOrError(&display, parent,
	    X11_WASM_XREQ_CREATE_WINDOW);
    if (parentPtr == NULL) {
	return None;
    }
    if (!BrowserValidateCard16(&display, (long)width, 0,
	    X11_WASM_XREQ_CREATE_WINDOW)) {
	return None;
    }
    if (!BrowserValidateCard16(&display, (long)height, 0,
	    X11_WASM_XREQ_CREATE_WINDOW)) {
	return None;
    }
    if (!BrowserValidateCard16(&display, (long)borderWidth, 1,
	    X11_WASM_XREQ_CREATE_WINDOW)) {
	return None;
    }
    if (!BrowserWindowClassOrError(&display, clazz, parentPtr->c_class,
	    X11_WASM_XREQ_CREATE_WINDOW, &windowClass)) {
	return None;
    }
    if ((windowClass == InputOnly)
	    && !BrowserValidateInputOnlyCreateWindow(&display, parent, depth,
		    visual, borderWidth, valueMask,
		    X11_WASM_XREQ_CREATE_WINDOW)) {
	return None;
    }
    windowDepth = windowClass == InputOnly ? 0 :
            (depth == CopyFromParent ? parentPtr->depth : (unsigned)depth);
    int visualDepth = 0;
    visual = BrowserFindVisual(ScreenOfDisplay(display, parentPtr->screen),
            visual ? visual->visualid : parentPtr->visual->visualid, &visualDepth);
    if (!visual || (windowClass == InputOutput && (parentPtr->c_class == InputOnly ||
            windowDepth != (unsigned)visualDepth ||
            (windowDepth != parentPtr->depth && !(valueMask & (CWBorderPixel | CWBorderPixmap)))))) {
        (void)BrowserBadMatchOrError(&display, parent, X11_WASM_XREQ_CREATE_WINDOW);
        return None;
    }
    if (!BrowserCheckParentPixmapDepth(&display, parentPtr, windowDepth, valueMask,
            attributes, X11_WASM_XREQ_CREATE_WINDOW)) return None;
    if (!BrowserValidateWindowAttributeValues(&display, windowDepth, parentPtr->screen,
	    valueMask, attributes, X11_WASM_XREQ_CREATE_WINDOW)) {
	return None;
    }
    if (windowClass == InputOutput) {
	Colormap requested = ((valueMask & CWColormap) && attributes)
		? attributes->colormap : CopyFromParent;
	if (!BrowserResolveWindowColormap(&display, parentPtr, visual, requested,
		&colormap, X11_WASM_XREQ_CREATE_WINDOW)) {
	    return None;
	}
    }
    resourcePtr = X11WasmCreateResource(display, X11_WASM_RESOURCE_WINDOW);
    resourcePtr->parent = parent;
    resourcePtr->screen = parentPtr->screen;
    resourcePtr->x = x;
    resourcePtr->y = y;
    resourcePtr->width = width;
    resourcePtr->height = height;
    resourcePtr->borderWidth = borderWidth;
    resourcePtr->depth = windowDepth;
    resourcePtr->visual = visual;
    resourcePtr->c_class = windowClass;
    resourcePtr->atts.colormap = colormap;
    if (valueMask & CWEventMask) {
        BrowserSelectMask(display, resourcePtr, attributes->event_mask);
    }
    BrowserApplyWindowAttributes(resourcePtr, valueMask, attributes);
    BrowserLinkChildAtTop(resourcePtr, parent);
    (void)X11WasmJsCreateWindow(BrowserJsXId(resourcePtr->id),
	    BrowserJsXId(parent), x, y, width, height, resourcePtr->depth,
	    resourcePtr->atts.event_mask, resourcePtr->c_class);
    if (borderWidth != 0) {
	(void)X11WasmJsConfigureWindow(BrowserJsXId(resourcePtr->id), x, y,
		width, height, borderWidth, CWBorderWidth);
    }
    BrowserSyncWindowEventMask(resourcePtr);
    BrowserSyncWindowColormap(resourcePtr);
    BrowserSyncWindowAttributes(resourcePtr);
    BrowserSyncWindowStyle(resourcePtr);
    BrowserSyncWindowShapeTree(resourcePtr);
    Window id = (Window)resourcePtr->id;
    (void)BrowserQueueCreateNotify(resourcePtr);
    resourcePtr->hasDrawableCanvas = X11WasmJsHasDrawableCanvas(BrowserJsXId(id));
    BrowserUpdateWindowBacking(resourcePtr);
    (void)BrowserCompleteRequest(display, 0);
    return id;
}
