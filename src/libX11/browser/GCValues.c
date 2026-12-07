#include "XlibInt.h"

void
BrowserInitGC(X11WasmGC *state)
{
    GC gc = &state->values;
    memset(state, 0, sizeof(*state));
    gc->function = GXcopy;
    gc->plane_mask = AllPlanes;
    gc->foreground = 0;
    gc->background = 1;
    gc->line_width = 0;
    gc->line_style = LineSolid;
    gc->cap_style = CapButt;
    gc->fill_style = FillSolid;
    gc->fill_rule = EvenOddRule;
    gc->arc_mode = ArcPieSlice;
    gc->subwindow_mode = ClipByChildren;
    gc->graphics_exposures = True;
    gc->dashes = 4;
}

GC
BrowserCreateScreenGC(Screen *screen)
{
    XGCValues colors = {.foreground = screen->black_pixel, .background = screen->white_pixel};
    return XCreateGC(screen->display, screen->root, GCForeground | GCBackground, &colors);
}

void
BrowserApplyGCValues(
    GC gc,
    unsigned long mask,
    XGCValues *values)
{
    if (values == NULL) {
	return;
    }
    X11WasmGC *state = (X11WasmGC *)gc;
    if (mask & GCFont)
        BrowserReplaceGCReference(&state->font, BrowserFindServerResource(values->font));
    if (mask & GCTile)
        BrowserReplaceGCReference(&state->tile, BrowserFindServerResource(values->tile));
    if (mask & GCStipple)
        BrowserReplaceGCReference(&state->stipple, BrowserFindServerResource(values->stipple));
    if (mask & GCClipMask)
        BrowserReplaceGCReference(&state->clipMask, BrowserFindServerResource(values->clip_mask));
#define COPY_GC_FIELD(bit, field) \
    if (mask & (bit)) { gc->field = values->field; }
    COPY_GC_FIELD(GCFunction, function);
    COPY_GC_FIELD(GCPlaneMask, plane_mask);
    COPY_GC_FIELD(GCForeground, foreground);
    COPY_GC_FIELD(GCBackground, background);
    COPY_GC_FIELD(GCLineWidth, line_width);
    COPY_GC_FIELD(GCLineStyle, line_style);
    COPY_GC_FIELD(GCCapStyle, cap_style);
    COPY_GC_FIELD(GCJoinStyle, join_style);
    COPY_GC_FIELD(GCFillStyle, fill_style);
    COPY_GC_FIELD(GCFillRule, fill_rule);
    COPY_GC_FIELD(GCTile, tile);
    COPY_GC_FIELD(GCStipple, stipple);
    COPY_GC_FIELD(GCTileStipXOrigin, ts_x_origin);
    COPY_GC_FIELD(GCTileStipYOrigin, ts_y_origin);
    COPY_GC_FIELD(GCFont, font);
    COPY_GC_FIELD(GCSubwindowMode, subwindow_mode);
    COPY_GC_FIELD(GCGraphicsExposures, graphics_exposures);
    COPY_GC_FIELD(GCClipXOrigin, clip_x_origin);
    COPY_GC_FIELD(GCClipYOrigin, clip_y_origin);
    COPY_GC_FIELD(GCClipMask, clip_mask);
    COPY_GC_FIELD(GCDashOffset, dash_offset);
    COPY_GC_FIELD(GCDashList, dashes);
    COPY_GC_FIELD(GCArcMode, arc_mode);
#undef COPY_GC_FIELD
    if (mask & GCClipMask) {
	BrowserSetGCClip(gc, 0, NULL);
    }
    if (mask & GCDashList) {
	BrowserSetGCDashes(gc, (const char *)&gc->dashes, 1);
    }
}

int
BrowserGCGetValueMaskIsValid(
    unsigned long mask)
{
    unsigned long allowedMask = GCFunction|GCPlaneMask|GCForeground
	    |GCBackground|GCLineWidth|GCLineStyle|GCCapStyle|GCJoinStyle
	    |GCFillStyle|GCFillRule|GCTile|GCStipple|GCTileStipXOrigin
	    |GCTileStipYOrigin|GCFont|GCSubwindowMode|GCGraphicsExposures
	    |GCClipXOrigin|GCClipYOrigin|GCDashOffset|GCArcMode;

    return (mask & ~allowedMask) == 0;
}

int
BrowserGCChangeValueMaskIsValid(
    unsigned long mask)
{
    unsigned long allowedMask = GCFunction|GCPlaneMask|GCForeground
	    |GCBackground|GCLineWidth|GCLineStyle|GCCapStyle|GCJoinStyle
	    |GCFillStyle|GCFillRule|GCTile|GCStipple|GCTileStipXOrigin
	    |GCTileStipYOrigin|GCFont|GCSubwindowMode|GCGraphicsExposures
	    |GCClipXOrigin|GCClipYOrigin|GCClipMask|GCDashOffset
	    |GCDashList|GCArcMode;

    return (mask & ~allowedMask) == 0;
}

void
BrowserCopyGCValueFields(
    GC src,
    XGCValues *dest,
    unsigned long mask)
{
#define COPY_GC_COMPONENT(bit, field) \
    if (mask & (bit)) { dest->field = src->field; }
    COPY_GC_COMPONENT(GCFunction, function);
    COPY_GC_COMPONENT(GCPlaneMask, plane_mask);
    COPY_GC_COMPONENT(GCForeground, foreground);
    COPY_GC_COMPONENT(GCBackground, background);
    COPY_GC_COMPONENT(GCLineWidth, line_width);
    COPY_GC_COMPONENT(GCLineStyle, line_style);
    COPY_GC_COMPONENT(GCCapStyle, cap_style);
    COPY_GC_COMPONENT(GCJoinStyle, join_style);
    COPY_GC_COMPONENT(GCFillStyle, fill_style);
    COPY_GC_COMPONENT(GCFillRule, fill_rule);
    COPY_GC_COMPONENT(GCTile, tile);
    COPY_GC_COMPONENT(GCStipple, stipple);
    COPY_GC_COMPONENT(GCTileStipXOrigin, ts_x_origin);
    COPY_GC_COMPONENT(GCTileStipYOrigin, ts_y_origin);
    COPY_GC_COMPONENT(GCFont, font);
    COPY_GC_COMPONENT(GCSubwindowMode, subwindow_mode);
    COPY_GC_COMPONENT(GCGraphicsExposures, graphics_exposures);
    COPY_GC_COMPONENT(GCClipXOrigin, clip_x_origin);
    COPY_GC_COMPONENT(GCClipYOrigin, clip_y_origin);
    COPY_GC_COMPONENT(GCClipMask, clip_mask);
    COPY_GC_COMPONENT(GCDashOffset, dash_offset);
    COPY_GC_COMPONENT(GCDashList, dashes);
    COPY_GC_COMPONENT(GCArcMode, arc_mode);
#undef COPY_GC_COMPONENT
}

void
BrowserCopyGCComponents(
    GC src,
    GC dest,
    unsigned long mask)
{
    if ((src == NULL) || (dest == NULL) || (src == dest)) {
	return;
    }
    X11WasmGC *from = (X11WasmGC *)src;
    X11WasmGC *to = (X11WasmGC *)dest;
    if (mask & GCFont) BrowserReplaceGCReference(&to->font, from->font);
    if (mask & GCTile) BrowserReplaceGCReference(&to->tile, from->tile);
    if (mask & GCStipple) BrowserReplaceGCReference(&to->stipple, from->stipple);
    if (mask & GCClipMask) BrowserReplaceGCReference(&to->clipMask, from->clipMask);
    BrowserCopyGCValueFields(src, dest, mask);

    if (mask & GCClipMask) {
	X11WasmGCClip *clipPtr = BrowserFindGCClip(src, 0);

	if ((clipPtr != NULL) && clipPtr->enabled) {
	    BrowserSetGCClipRects(dest, 1, clipPtr->rects, clipPtr->rectCount);
	} else {
	    BrowserSetGCClip(dest, 0, NULL);
	}
    }
    if (mask & GCDashList) {
	const unsigned char *dashPattern = NULL;
	int dashCount = 0;

	if (BrowserGetGCDashes(src, &dashPattern, &dashCount)) {
	    BrowserSetGCDashes(dest, (const char *)dashPattern, dashCount);
	} else {
	    BrowserSetGCDashes(dest, (const char *)&dest->dashes, 1);
	}
    }
}
