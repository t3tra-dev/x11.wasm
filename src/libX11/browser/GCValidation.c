#include "XlibInt.h"

int
BrowserValidateGCPixmapDepth(
    Display **displayPtr,
    Pixmap pixmap,
    unsigned int expectedDepth,
    int screen,
    unsigned char requestCode,
    int allowNone)
{
    X11WasmResource *pixmapPtr;
    Display *display;

    if ((pixmap == None) && allowNone) {
	return 1;
    }
    pixmapPtr = BrowserPixmapResourceOrError(displayPtr, pixmap, requestCode);
    if (pixmapPtr == NULL) {
	return 0;
    }
    if (pixmapPtr->screen != screen
	    || (expectedDepth != 0U && pixmapPtr->depth != expectedDepth)) {
	display = (displayPtr != NULL) ? *displayPtr : NULL;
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
BrowserValidateGCValueReferences(
    Display **displayPtr,
    unsigned long mask,
    XGCValues *values,
    unsigned int gcDepth,
    int screen,
    unsigned char requestCode)
{
    if (values == NULL) {
	return 1;
    }
    if ((mask & GCFont)
	    && (BrowserFontResourceOrError(displayPtr, values->font,
		    requestCode) == NULL)) {
	return 0;
    }
    if ((mask & GCTile)
	    && !BrowserValidateGCPixmapDepth(displayPtr, values->tile,
		    gcDepth, screen, requestCode, 0)) {
	return 0;
    }
    if ((mask & GCStipple)
	    && !BrowserValidateGCPixmapDepth(displayPtr, values->stipple,
		    1U, screen, requestCode, 0)) {
	return 0;
    }
    if ((mask & GCClipMask)
	    && !BrowserValidateGCPixmapDepth(displayPtr, values->clip_mask,
		    1U, screen, requestCode, 1)) {
	return 0;
    }
    return 1;
}

int
BrowserValidateGCFunction(
    Display **displayPtr,
    int function,
    unsigned char requestCode)
{
    return BrowserValueOrError(displayPtr, function,
	    (function >= GXclear) && (function <= GXset), requestCode);
}

int
BrowserValidateGCLineStyle(
    Display **displayPtr,
    int lineStyle,
    unsigned char requestCode)
{
    return BrowserValueOrError(displayPtr, lineStyle,
	    (lineStyle >= LineSolid) && (lineStyle <= LineDoubleDash),
	    requestCode);
}

int
BrowserValidateGCCapStyle(
    Display **displayPtr,
    int capStyle,
    unsigned char requestCode)
{
    return BrowserValueOrError(displayPtr, capStyle,
	    (capStyle >= CapNotLast) && (capStyle <= CapProjecting),
	    requestCode);
}

int
BrowserValidateGCJoinStyle(
    Display **displayPtr,
    int joinStyle,
    unsigned char requestCode)
{
    return BrowserValueOrError(displayPtr, joinStyle,
	    (joinStyle >= JoinMiter) && (joinStyle <= JoinBevel),
	    requestCode);
}

int
BrowserValidateGCFillStyle(
    Display **displayPtr,
    int fillStyle,
    unsigned char requestCode)
{
    return BrowserValueOrError(displayPtr, fillStyle,
	    (fillStyle >= FillSolid) && (fillStyle <= FillOpaqueStippled),
	    requestCode);
}

int
BrowserValidateGCFillRule(
    Display **displayPtr,
    int fillRule,
    unsigned char requestCode)
{
    return BrowserValueOrError(displayPtr, fillRule,
	    (fillRule >= EvenOddRule) && (fillRule <= WindingRule),
	    requestCode);
}

int
BrowserValidateGCArcMode(
    Display **displayPtr,
    int arcMode,
    unsigned char requestCode)
{
    return BrowserValueOrError(displayPtr, arcMode,
	    (arcMode >= ArcChord) && (arcMode <= ArcPieSlice), requestCode);
}

int
BrowserValidateGCSubwindowMode(
    Display **displayPtr,
    int subwindowMode,
    unsigned char requestCode)
{
    return BrowserValueOrError(displayPtr, subwindowMode,
	    (subwindowMode >= ClipByChildren)
	    && (subwindowMode <= IncludeInferiors), requestCode);
}

int
BrowserValidateCoordMode(
    Display **displayPtr,
    int coordMode,
    unsigned char requestCode)
{
    return BrowserValueOrError(displayPtr, coordMode,
	    (coordMode == CoordModeOrigin) || (coordMode == CoordModePrevious),
	    requestCode);
}

int
BrowserValidatePolygonShape(
    Display **displayPtr,
    int shape,
    unsigned char requestCode)
{
    return BrowserValueOrError(displayPtr, shape,
	    (shape == Complex) || (shape == Nonconvex) || (shape == Convex),
	    requestCode);
}

int
BrowserValidateBool(
    Display **displayPtr,
    int value,
    unsigned char requestCode)
{
    return BrowserValueOrError(displayPtr, value,
	    (value == False) || (value == True), requestCode);
}

int
BrowserValidateGCBool(
    Display **displayPtr,
    int value,
    unsigned char requestCode)
{
    return BrowserValidateBool(displayPtr, value, requestCode);
}

int
BrowserValidateGCDashList(
    Display **displayPtr,
    const char *dashList,
    int count,
    unsigned char requestCode)
{
    int i;

    if (count <= 0) {
	return BrowserValueOrError(displayPtr, count, 0, requestCode);
    }
    if (dashList == NULL) {
	return BrowserValueOrError(displayPtr, 0, 0, requestCode);
    }
    for (i = 0; i < count; i++) {
	if (dashList[i] == '\0') {
	    return BrowserValueOrError(displayPtr, 0, 0, requestCode);
	}
    }
    return 1;
}

int
BrowserValidateGCClipRectangles(
    Display **displayPtr,
    const XRectangle *rectangles,
    int count,
    int ordering,
    unsigned char requestCode)
{
    if ((ordering < Unsorted) || (ordering > YXBanded)) {
	return BrowserValueOrError(displayPtr, ordering, 0, requestCode);
    }
    if (count < 0) {
	return BrowserValueOrError(displayPtr, count, 0, requestCode);
    }
    if ((count > 0) && (rectangles == NULL)) {
	return BrowserValueOrError(displayPtr, count, 0, requestCode);
    }
    return 1;
}

int
BrowserValidateGCValueEnums(
    Display **displayPtr,
    unsigned long mask,
    XGCValues *values,
    unsigned char requestCode)
{
    if (values == NULL) {
	return 1;
    }
    if ((mask & GCFunction)
	    && !BrowserValidateGCFunction(displayPtr, values->function,
		    requestCode)) {
	return 0;
    }
    if ((mask & GCLineWidth)
	    && !BrowserValidateCard16(displayPtr, values->line_width, 1,
		    requestCode)) {
	return 0;
    }
    if ((mask & GCLineStyle)
	    && !BrowserValidateGCLineStyle(displayPtr, values->line_style,
		    requestCode)) {
	return 0;
    }
    if ((mask & GCCapStyle)
	    && !BrowserValidateGCCapStyle(displayPtr, values->cap_style,
		    requestCode)) {
	return 0;
    }
    if ((mask & GCJoinStyle)
	    && !BrowserValidateGCJoinStyle(displayPtr, values->join_style,
		    requestCode)) {
	return 0;
    }
    if ((mask & GCFillStyle)
	    && !BrowserValidateGCFillStyle(displayPtr, values->fill_style,
		    requestCode)) {
	return 0;
    }
    if ((mask & GCFillRule)
	    && !BrowserValidateGCFillRule(displayPtr, values->fill_rule,
		    requestCode)) {
	return 0;
    }
    if ((mask & GCSubwindowMode)
	    && !BrowserValidateGCSubwindowMode(displayPtr,
		    values->subwindow_mode, requestCode)) {
	return 0;
    }
    if ((mask & GCGraphicsExposures)
	    && !BrowserValidateGCBool(displayPtr, values->graphics_exposures,
		    requestCode)) {
	return 0;
    }
    if ((mask & GCDashOffset)
	    && !BrowserValidateCard16(displayPtr, values->dash_offset, 1,
		    requestCode)) {
	return 0;
    }
    if ((mask & GCArcMode)
	    && !BrowserValidateGCArcMode(displayPtr, values->arc_mode,
		    requestCode)) {
	return 0;
    }
    if ((mask & GCDashList)
	    && !BrowserValidateGCDashList(displayPtr,
		    (const char *)&values->dashes, 1, requestCode)) {
	return 0;
    }
    return 1;
}

int
BrowserGCValueMaskOrError(
    Display **displayPtr,
    unsigned long mask,
    unsigned char requestCode)
{
    Display *display = (displayPtr != NULL) ? *displayPtr : NULL;

    if (BrowserGCChangeValueMaskIsValid(mask)) {
	return 1;
    }
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
	if (displayPtr != NULL) {
	    *displayPtr = display;
	}
    }
    (void)BrowserReportXError(display, BadValue, (XID)mask, requestCode, 0);
    return 0;
}

int
BrowserGCDepthsMatchOrError(
    Display **displayPtr,
    GC src,
    GC dest,
    unsigned char requestCode)
{
    Display *display = (displayPtr != NULL) ? *displayPtr : NULL;

    if (BrowserGCDepth(src) == BrowserGCDepth(dest)
	    && BrowserGCScreen(src) == BrowserGCScreen(dest)) {
	return 1;
    }
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
	if (displayPtr != NULL) {
	    *displayPtr = display;
	}
    }
    (void)BrowserReportXError(display, BadMatch, (XID)(uintptr_t)dest,
	    requestCode, 0);
    return 0;
}

int
BrowserResolveDrawableGC(
    Display **displayPtr,
    X11WasmResource *resourcePtr,
    Drawable drawable,
    GC *gcPtr,
    unsigned char requestCode)
{
    GC gc = *gcPtr;
    if (gc == NULL) {
	return 1;
    }
    gc = BrowserGCOrError(displayPtr, gc, requestCode);
    if (gc == NULL) {
	return 0;
    }
    *gcPtr = gc;
    if ((resourcePtr == NULL)
	    || (BrowserGCDepth(gc) == resourcePtr->depth
		    && BrowserGCScreen(gc) == resourcePtr->screen)) {
	return 1;
    }
    return BrowserBadMatchOrError(displayPtr, (XID)drawable, requestCode);
}
