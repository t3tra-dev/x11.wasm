#include "XlibInt.h"

X11WasmResource *
BrowserWindowResourceOrError(
    Display **displayPtr,
    Window window,
    unsigned char requestCode)
{
    Display *display = (displayPtr != NULL) ? *displayPtr : NULL;
    X11WasmResource *resourcePtr;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
	if (displayPtr != NULL) {
	    *displayPtr = display;
	}
    }
    resourcePtr = X11WasmFindResource(window);
    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)) {
	(void)BrowserReportXError(display, BadWindow, (XID)window,
		requestCode, 0);
	return NULL;
    }
    return resourcePtr;
}

X11WasmResource *
BrowserDrawableResourceOrError(
    Display **displayPtr,
    Drawable drawable,
    unsigned char requestCode)
{
    Display *display = (displayPtr != NULL) ? *displayPtr : NULL;
    X11WasmResource *resourcePtr;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
	if (displayPtr != NULL) {
	    *displayPtr = display;
	}
    }
    resourcePtr = X11WasmFindResource(drawable);
    if ((resourcePtr == NULL)
	    || ((resourcePtr->type != X11_WASM_RESOURCE_WINDOW)
		    && (resourcePtr->type != X11_WASM_RESOURCE_PIXMAP))) {
	(void)BrowserReportXError(display, BadDrawable, (XID)drawable,
		requestCode, 0);
	return NULL;
    }
    if (resourcePtr->type == X11_WASM_RESOURCE_WINDOW && resourcePtr->c_class == InputOnly &&
            requestCode != X11_WASM_XREQ_GET_GEOMETRY && requestCode != X11_WASM_XREQ_CREATE_PIXMAP) {
        (void)BrowserReportXError(display, BadMatch, drawable, requestCode, 0);
        return NULL;
    }
    return resourcePtr;
}

X11WasmResource *
BrowserPixmapResourceOrError(
    Display **displayPtr,
    Pixmap pixmap,
    unsigned char requestCode)
{
    Display *display = (displayPtr != NULL) ? *displayPtr : NULL;
    X11WasmResource *resourcePtr;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
	if (displayPtr != NULL) {
	    *displayPtr = display;
	}
    }
    resourcePtr = X11WasmFindResource(pixmap);
    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_PIXMAP)) {
	(void)BrowserReportXError(display, BadPixmap, (XID)pixmap,
		requestCode, 0);
	return NULL;
    }
    return resourcePtr;
}

X11WasmResource *
BrowserFontResourceOrError(
    Display **displayPtr,
    Font font,
    unsigned char requestCode)
{
    Display *display = (displayPtr != NULL) ? *displayPtr : NULL;
    X11WasmResource *resourcePtr;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
	if (displayPtr != NULL) {
	    *displayPtr = display;
	}
    }
    resourcePtr = X11WasmFindResource(font);
    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_FONT) || resourcePtr->clientReleased) {
	(void)BrowserReportXError(display, BadFont, (XID)font, requestCode, 0);
	return NULL;
    }
    return resourcePtr;
}

X11WasmResource *
BrowserCursorResourceOrError(
    Display **displayPtr,
    Cursor cursor,
    unsigned char requestCode)
{
    Display *display = (displayPtr != NULL) ? *displayPtr : NULL;
    X11WasmResource *resourcePtr;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
	if (displayPtr != NULL) {
	    *displayPtr = display;
	}
    }
    resourcePtr = X11WasmFindResource((XID)cursor);
    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_CURSOR)
	    || resourcePtr->clientReleased) {
	(void)BrowserReportXError(display, BadCursor, (XID)cursor,
		requestCode, 0);
	return NULL;
    }
    return resourcePtr;
}

int
BrowserColormapOrError(
    Display **displayPtr,
    Colormap colormap,
    unsigned char requestCode,
    int allowNone)
{
    Display *display = (displayPtr != NULL) ? *displayPtr : NULL;
    X11WasmResource *resourcePtr;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
	if (displayPtr != NULL) {
	    *displayPtr = display;
	}
    }
    if (((colormap == None) && allowNone)
	    || (colormap == x11wasm_browserDisplay.defaultColormap)) {
	return 1;
    }
    resourcePtr = X11WasmFindResource((XID)colormap);
    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_COLORMAP)) {
	(void)BrowserReportXError(display, BadColor, (XID)colormap,
		requestCode, 0);
	return 0;
    }
    return 1;
}

X11WasmResource *
BrowserFontableResourceOrError(
    Display **displayPtr,
    XID fontable,
    unsigned char requestCode,
    XID *resolvedId)
{
    Display *display = (displayPtr != NULL) ? *displayPtr : NULL;
    X11WasmResource *resourcePtr;
    GC gc;
    X11WasmTrackedGC *tracked;

    *resolvedId = None;
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
	if (displayPtr != NULL) {
	    *displayPtr = display;
	}
    }
    resourcePtr = X11WasmFindResource(fontable);
    if ((resourcePtr != NULL)
	    && (resourcePtr->type == X11_WASM_RESOURCE_FONT) && !resourcePtr->clientReleased) {
	*resolvedId = fontable;
	return resourcePtr;
    }
    /* X fontables use the GContext XID. Older callers also pass the GC handle. */
    tracked = BrowserTrackedGCForGContext(fontable);
    if (tracked != NULL) {
        gc = tracked->gc;
    } else if (fontable == x11wasm_browserDisplay.defaultGCContext) {
        gc = x11wasm_browserDisplay.screen.default_gc;
    } else {
        gc = (GC)(uintptr_t)fontable;
    }
    if (BrowserIsKnownGC(gc)) {
	resourcePtr = ((X11WasmGC *)gc)->font;
	if ((resourcePtr == NULL) && (gc->font != None)) {
	    if (requestCode) (void)BrowserReportXError(display, BadFont, (XID)gc->font,
		    requestCode, 0);
	    return NULL;
	}
	*resolvedId = BrowserGCContext(gc);
	return resourcePtr;
    }
    if (requestCode) (void)BrowserReportXError(display, BadFont, fontable, requestCode, 0);
    return NULL;
}

int
BrowserValueOrError(
    Display **displayPtr,
    long value,
    int valid,
    unsigned char requestCode)
{
    Display *display = (displayPtr != NULL) ? *displayPtr : NULL;

    if (valid) {
	return 1;
    }
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
	if (displayPtr != NULL) {
	    *displayPtr = display;
	}
    }
    (void)BrowserReportXError(display, BadValue, (XID)value, requestCode, 0);
    return 0;
}

int
BrowserBadMatchOrError(
    Display **displayPtr,
    XID resource,
    unsigned char requestCode)
{
    Display *display = (displayPtr != NULL) ? *displayPtr : NULL;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
	if (displayPtr != NULL) {
	    *displayPtr = display;
	}
    }
    (void)BrowserReportXError(display, BadMatch, resource, requestCode, 0);
    return 0;
}

int
BrowserValidateScreenSaverPreferBlanking(
    Display **displayPtr,
    int value,
    unsigned char requestCode)
{
    return BrowserValueOrError(displayPtr, value,
	    (value >= DontPreferBlanking) && (value <= DefaultBlanking),
	    requestCode);
}

int
BrowserValidateScreenSaverAllowExposures(
    Display **displayPtr,
    int value,
    unsigned char requestCode)
{
    return BrowserValueOrError(displayPtr, value,
	    (value >= DontAllowExposures) && (value <= DefaultExposures),
	    requestCode);
}

int
BrowserValidateCountedList(
    Display **displayPtr,
    const void *items,
    int count,
    unsigned char requestCode)
{
    if (count < 0) {
	return BrowserValueOrError(displayPtr, count, 0, requestCode);
    }
    if ((count > 0) && (items == NULL)) {
	return BrowserValueOrError(displayPtr, count, 0, requestCode);
    }
    return 1;
}
