#include "XlibInt.h"

int
BrowserValidateWindowPixmapAttribute(
    Display **displayPtr,
    unsigned int windowDepth,
    int screen,
    Pixmap pixmap,
    unsigned char requestCode,
    int isBackground)
{
    X11WasmResource *pixmapPtr;

    if (isBackground) {
	if ((pixmap == None) || (pixmap == (Pixmap)ParentRelative)) {
	    return 1;
	}
    } else if (pixmap == (Pixmap)CopyFromParent) {
	return 1;
    }
    pixmapPtr = BrowserPixmapResourceOrError(displayPtr, pixmap, requestCode);
    if (pixmapPtr == NULL) {
	return 0;
    }
    if (pixmapPtr->depth != windowDepth || pixmapPtr->screen != screen) {
	Display *display = (displayPtr != NULL) ? *displayPtr : NULL;

	if (display == NULL) {
	    display = X11WasmGetDisplay(NULL);
	    if (displayPtr != NULL) {
		*displayPtr = display;
	    }
	}
	(void)BrowserReportXError(display, BadMatch, (XID)pixmap,
		requestCode, 0);
	return 0;
    }
    return 1;
}

int
BrowserWindowClassOrError(
    Display **displayPtr,
    unsigned int clazz,
    unsigned int parentClass,
    unsigned char requestCode,
    unsigned int *classPtr)
{
    unsigned int windowClass = (clazz == CopyFromParent) ? parentClass : clazz;

    if ((windowClass != InputOutput) && (windowClass != InputOnly)) {
	return BrowserValueOrError(displayPtr, (long)clazz, 0, requestCode);
    }
    if (classPtr != NULL) {
	*classPtr = windowClass;
    }
    return 1;
}

int
BrowserValidateInputOnlyCreateWindow(
    Display **displayPtr,
    Window parent,
    int depth,
    Visual *visual,
    unsigned int borderWidth,
    unsigned long valueMask,
    unsigned char requestCode)
{
    unsigned long invalidMask =
	    valueMask & ~((unsigned long)X11_WASM_INPUT_ONLY_WINDOW_ATTR_MASK);

    (void)visual;
    if ((depth != CopyFromParent) || (borderWidth != 0U)
	    || (invalidMask != 0UL)) {
	return BrowserBadMatchOrError(displayPtr, (XID)parent, requestCode);
    }
    return 1;
}

int
BrowserCheckParentPixmapDepth(Display **display, X11WasmResource *parent, unsigned depth,
        unsigned long mask, const XSetWindowAttributes *attributes, unsigned char request)
{
    if (!parent || parent->depth == depth || !attributes) return 1;
    if (((mask & CWBackPixmap) && !(mask & CWBackPixel) &&
                attributes->background_pixmap == ParentRelative) ||
            ((mask & CWBorderPixmap) && !(mask & CWBorderPixel) &&
                attributes->border_pixmap == CopyFromParent))
        return BrowserBadMatchOrError(display, parent->id, request);
    return 1;
}

int
BrowserValidateInputOnlyChangeWindowAttributes(
    Display **displayPtr,
    X11WasmResource *resourcePtr,
    unsigned long valueMask,
    unsigned char requestCode)
{
    unsigned long invalidMask =
	    valueMask & ~((unsigned long)X11_WASM_INPUT_ONLY_WINDOW_ATTR_MASK);

    if ((resourcePtr != NULL) && (resourcePtr->c_class == InputOnly)
	    && (invalidMask != 0UL)) {
	return BrowserBadMatchOrError(displayPtr, (XID)resourcePtr->id,
		requestCode);
    }
    return 1;
}

int
BrowserValidateWindowEventMask(
    Display **displayPtr,
    long eventMask,
    unsigned long validMask,
    unsigned char requestCode)
{
    unsigned long invalidMask = ((unsigned long)eventMask) & ~validMask;

    return BrowserValueOrError(displayPtr, eventMask, invalidMask == 0UL,
	    requestCode);
}

int
BrowserResolveWindowColormap(
    Display **displayPtr,
    X11WasmResource *parentPtr,
    Visual *visual,
    Colormap requested,
    Colormap *resolved,
    unsigned char requestCode)
{
    if (requested == CopyFromParent) {
	if (!parentPtr || parentPtr->atts.colormap == None || parentPtr->visual != visual) {
	    return BrowserBadMatchOrError(displayPtr,
		    parentPtr ? parentPtr->id : None, requestCode);
	}
	*resolved = parentPtr->atts.colormap;
    } else {
	if (!BrowserColormapOrError(displayPtr, requested, requestCode, 0)) {
	    return 0;
	}
        X11WasmResource *map = BrowserColormapResource(requested);
        Visual *mapVisual = map ? map->visual : NULL;
        if (!map) {
            Display *d = *displayPtr;
            for (int i = 0; i < ScreenCount(d); i++)
                if (DefaultColormap(d, i) == requested) mapVisual = DefaultVisual(d, i);
        }
        if (mapVisual != visual)
            return BrowserBadMatchOrError(displayPtr, requested, requestCode);
	*resolved = requested;
    }
    return 1;
}

int
BrowserValidateWindowAttributeValues(
    Display **displayPtr,
    unsigned int windowDepth,
    int screen,
    unsigned long mask,
    XSetWindowAttributes *atts,
    unsigned char requestCode)
{
    unsigned long invalidMask = mask & ~((unsigned long)X11_WASM_WINDOW_ATTR_MASK);

    if (invalidMask != 0UL) {
	return BrowserValueOrError(displayPtr, (long)invalidMask, 0,
		requestCode);
    }
    if (atts == NULL) {
	return 1;
    }
    if ((mask & CWBackPixmap)
	    && !BrowserValidateWindowPixmapAttribute(displayPtr, windowDepth, screen,
		    atts->background_pixmap, requestCode, 1)) {
	return 0;
    }
    if ((mask & CWBorderPixmap)
	    && !BrowserValidateWindowPixmapAttribute(displayPtr, windowDepth, screen,
		    atts->border_pixmap, requestCode, 0)) {
	return 0;
    }
    if ((mask & CWBitGravity)
	    && !BrowserValueOrError(displayPtr, atts->bit_gravity,
		    (atts->bit_gravity >= ForgetGravity)
		    && (atts->bit_gravity <= StaticGravity), requestCode)) {
	return 0;
    }
    if ((mask & CWWinGravity)
	    && !BrowserValueOrError(displayPtr, atts->win_gravity,
		    (atts->win_gravity >= UnmapGravity)
		    && (atts->win_gravity <= StaticGravity), requestCode)) {
	return 0;
    }
    if ((mask & CWBackingStore)
	    && !BrowserValueOrError(displayPtr, atts->backing_store,
		    (atts->backing_store >= NotUseful)
		    && (atts->backing_store <= Always), requestCode)) {
	return 0;
    }
    if ((mask & CWOverrideRedirect)
	    && !BrowserValueOrError(displayPtr, atts->override_redirect,
		    (atts->override_redirect == False)
		    || (atts->override_redirect == True), requestCode)) {
	return 0;
    }
    if ((mask & CWSaveUnder)
	    && !BrowserValueOrError(displayPtr, atts->save_under,
		    (atts->save_under == False) || (atts->save_under == True),
		    requestCode)) {
	return 0;
    }
    if ((mask & CWEventMask)
	    && !BrowserValidateWindowEventMask(displayPtr, atts->event_mask,
		    x11wasm_browserDisplay.allowedWindowEventMask, requestCode)) {
	return 0;
    }
    if ((mask & CWDontPropagate)
	    && !BrowserValidateWindowEventMask(displayPtr,
		    atts->do_not_propagate_mask,
		    (unsigned long)X11_WASM_DO_NOT_PROPAGATE_EVENT_MASK,
		    requestCode)) {
	return 0;
    }
    if ((mask & CWCursor) && (atts->cursor != None)
	    && (BrowserCursorResourceOrError(displayPtr, atts->cursor,
		    requestCode) == NULL)) {
	return 0;
    }
    return 1;
}

int
BrowserValidateCard16(
    Display **displayPtr,
    long value,
    int allowZero,
    unsigned char requestCode)
{
    int lowerBoundOk = allowZero ? (value >= 0) : (value > 0);

    return BrowserValueOrError(displayPtr, value,
	    lowerBoundOk && (value <= USHRT_MAX), requestCode);
}

/* XReconfigureWMWindow handles a stacking BadMatch by sending a request
 * to the window manager. All other callers receive the usual X error. */

static int
BrowserConfigureBadMatch(
    Display **displayPtr, XID resource, unsigned char requestCode,
    int *badMatch)
{
    if (badMatch != NULL) {
	*badMatch = 1;
	return 0;
    }
    return BrowserBadMatchOrError(displayPtr, resource, requestCode);
}

int
BrowserValidateConfigureWindowValues(
    Display **displayPtr,
    X11WasmResource *resourcePtr,
    unsigned int valueMask,
    XWindowChanges *changes,
    unsigned char requestCode,
    int *badMatch)
{
    const unsigned int validMask = CWX | CWY | CWWidth | CWHeight
	    | CWBorderWidth | CWSibling | CWStackMode;
    unsigned int invalidMask = valueMask & ~validMask;

    if (invalidMask != 0U) {
	return BrowserValueOrError(displayPtr, (long)invalidMask, 0,
		requestCode);
    }
    if (changes == NULL) {
	return 1;
    }
    if ((valueMask & CWWidth)
	    && !BrowserValidateCard16(displayPtr, changes->width, 0,
		    requestCode)) {
	return 0;
    }
    if ((valueMask & CWHeight)
	    && !BrowserValidateCard16(displayPtr, changes->height, 0,
		    requestCode)) {
	return 0;
    }
    if ((valueMask & CWBorderWidth)
	    && !BrowserValidateCard16(displayPtr, changes->border_width, 1,
		    requestCode)) {
	return 0;
    }
    if ((resourcePtr != NULL) && (resourcePtr->c_class == InputOnly)
	    && (valueMask & CWBorderWidth) && (changes->border_width != 0)) {
	return BrowserConfigureBadMatch(displayPtr, (XID)resourcePtr->id,
		requestCode, badMatch);
    }
    if ((valueMask & CWStackMode)
	    && !BrowserValueOrError(displayPtr, changes->stack_mode,
		    (changes->stack_mode >= Above)
		    && (changes->stack_mode <= Opposite), requestCode)) {
	return 0;
    }
    if ((valueMask & CWSibling) && !(valueMask & CWStackMode)) {
	return BrowserConfigureBadMatch(displayPtr, (XID)changes->sibling,
		requestCode, badMatch);
    }
    if (valueMask & CWSibling) {
	X11WasmResource *siblingPtr = BrowserWindowResourceOrError(displayPtr,
		changes->sibling, requestCode);

	if (siblingPtr == NULL) {
	    return 0;
	}
	if ((resourcePtr != NULL) && ((siblingPtr == resourcePtr)
		|| (siblingPtr->parentPtr != resourcePtr->parentPtr))) {
	    return BrowserConfigureBadMatch(displayPtr, (XID)changes->sibling,
		    requestCode, badMatch);
	}
    }
    return 1;
}

void
BrowserApplyWindowAttributes(
    X11WasmResource *resourcePtr,
    unsigned long mask,
    XSetWindowAttributes *atts)
{
    if ((resourcePtr == NULL) || (atts == NULL)) {
	return;
    }
    if (mask & CWBackPixmap) {
	resourcePtr->atts.background_pixmap = atts->background_pixmap;
	resourcePtr->hasBackgroundPixel = 0;
    }
    if (mask & CWBackPixel) {
	resourcePtr->atts.background_pixel = atts->background_pixel;
	resourcePtr->hasBackgroundPixel = 1;
    }
    if (mask & CWBorderPixmap) {
	resourcePtr->atts.border_pixmap = atts->border_pixmap;
	resourcePtr->hasBorderPixel = 0;
    }
    if (mask & CWBorderPixel) {
	resourcePtr->atts.border_pixel = atts->border_pixel;
	resourcePtr->hasBorderPixel = 1;
    }
    if (mask & CWBitGravity) {
	resourcePtr->atts.bit_gravity = atts->bit_gravity;
    }
    if (mask & CWWinGravity) {
	resourcePtr->atts.win_gravity = atts->win_gravity;
    }
    if (mask & CWBackingStore) {
	resourcePtr->atts.backing_store = atts->backing_store;
    }
    if (mask & CWBackingPlanes) {
	resourcePtr->atts.backing_planes = atts->backing_planes;
    }
    if (mask & CWBackingPixel) {
	resourcePtr->atts.backing_pixel = atts->backing_pixel;
    }
    if (mask & CWOverrideRedirect) {
	resourcePtr->atts.override_redirect = atts->override_redirect;
    }
    if (mask & CWSaveUnder) {
	resourcePtr->atts.save_under = atts->save_under;
    }
    if (mask & CWDontPropagate) {
	resourcePtr->atts.do_not_propagate_mask = atts->do_not_propagate_mask;
    }
    if (mask & CWCursor) {
	BrowserSetWindowCursor(resourcePtr, atts->cursor);
    }
}

void
BrowserSyncWindowEventMask(
    X11WasmResource *resourcePtr)
{
    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)) {
	return;
    }
    (void)X11WasmJsSetWindowEventMask(BrowserJsXId(resourcePtr->id),
	    (unsigned long)resourcePtr->atts.event_mask,
	    (unsigned long)resourcePtr->atts.do_not_propagate_mask);
}

void
BrowserSyncWindowAttributes(
    X11WasmResource *resourcePtr)
{
    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)) {
	return;
    }
    (void)X11WasmJsSetWindowAttributes(BrowserJsXId(resourcePtr->id),
	    resourcePtr->atts.override_redirect,
	    resourcePtr->atts.save_under,
	    resourcePtr->atts.bit_gravity,
	    resourcePtr->atts.win_gravity,
	    resourcePtr->atts.backing_store,
	    resourcePtr->atts.backing_planes,
	    resourcePtr->atts.backing_pixel);
}
