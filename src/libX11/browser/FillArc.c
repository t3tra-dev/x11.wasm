#include "browser/Drawing.h"

typedef struct {
    int x, y;
    unsigned int width, height;
    int angle1, angle2, fill, pieSlice, lineWidth;
} PaintArc;

static void
BrowserPaintArcAt(Drawable target, unsigned long pixel, int dx, int dy, void *shape)
{
    PaintArc *arc = shape;
    X11WasmJsDrawArc(BrowserJsXId(target), pixel, arc->x + dx, arc->y + dy,
            arc->width, arc->height, arc->angle1, arc->angle2, arc->fill,
            arc->pieSlice, arc->lineWidth);
}

int
BrowserFillArc(
    Display **displayPtr,
    Drawable drawable,
    GC gc,
    int x,
    int y,
    unsigned int width,
    unsigned int height,
    int angle1,
    int angle2,
    unsigned char requestCode)
{
    X11WasmResource *resourcePtr = BrowserDrawableResourceOrError(displayPtr,
	    drawable, requestCode);
    int pieSlice;

    if (resourcePtr == NULL) {
	return 0;
    }
    if (!BrowserResolveDrawableGC(displayPtr, resourcePtr, drawable,
	    &gc, requestCode)) {
	return 0;
    }
    if (!BrowserValidateDrawableDimensions(displayPtr, width, height,
	    requestCode)) {
	return 0;
    }
    pieSlice = (gc == NULL) || (gc->arc_mode == ArcPieSlice);
    BrowserApplyGCStyle(gc);
    BrowserApplyGCClip(gc, drawable);
    PaintArc arc = {x, y, width, height, angle1, angle2, 1, pieSlice, 0};
    BrowserPaintOnTargets(resourcePtr, gc, gc, BrowserGCPixel(gc), x, y, width, height,
            BrowserPaintArcAt, &arc);
    BrowserMarkResourceDamage(resourcePtr, x, y, width, height);
    return 1;
}
