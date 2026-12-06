#include "browser/Drawing.h"

typedef struct {
    int *coords;
    int count, fillRule;
    int originX, originY;
} PaintPolygon;

static void
BrowserPaintPolygonAt(Drawable target, unsigned long pixel, int dx, int dy, void *shape)
{
    PaintPolygon *polygon = shape;
    if (dx != polygon->originX || dy != polygon->originY) {
        for (int i = 0; i < polygon->count; i++) {
            polygon->coords[2 * i] += dx - polygon->originX;
            polygon->coords[2 * i + 1] += dy - polygon->originY;
        }
        polygon->originX = dx;
        polygon->originY = dy;
    }
    X11WasmJsFillPolygon(BrowserJsXId(target), pixel, polygon->coords,
            polygon->count, polygon->fillRule);
}

int
BrowserFillPolygon(
    Display **displayPtr,
    Drawable drawable,
    GC gc,
    XPoint *points,
    int count,
    int shape,
    int mode,
    unsigned char requestCode)
{
    X11WasmResource *resourcePtr;
    int *coords;
    int i;
    int x = 0;
    int y = 0;
    int minX = 0, minY = 0, maxX = 0, maxY = 0;
    int fillRule;

    if ((points == NULL) || (count < 3)) {
	return 0;
    }
    resourcePtr = BrowserDrawableResourceOrError(displayPtr, drawable,
	    requestCode);
    if (resourcePtr == NULL) {
	return 0;
    }
    if (!BrowserValidatePolygonShape(displayPtr, shape, requestCode)
	    || !BrowserValidateCoordMode(displayPtr, mode, requestCode)) {
	return 0;
    }
    if (!BrowserResolveDrawableGC(displayPtr, resourcePtr, drawable,
	    &gc, requestCode)) {
	return 0;
    }
    fillRule = (gc != NULL) ? gc->fill_rule : EvenOddRule;
    coords = (int *)ckalloc(sizeof(int) * (size_t)count * 2U);
    for (i = 0; i < count; i++) {
	if ((mode == CoordModePrevious) && (i > 0)) {
	    x += points[i].x;
	    y += points[i].y;
	} else {
	    x = points[i].x;
	    y = points[i].y;
	}
	coords[i * 2] = x;
	coords[i * 2 + 1] = y;
	if (i == 0) {
	    minX = maxX = x;
	    minY = maxY = y;
	} else {
	    if (x < minX) minX = x;
	    if (x > maxX) maxX = x;
	    if (y < minY) minY = y;
	    if (y > maxY) maxY = y;
	}
    }
    BrowserApplyGCStyle(gc);
    BrowserApplyGCClip(gc, drawable);
    PaintPolygon polygon = {coords, count, fillRule, 0, 0};
    BrowserPaintOnTargets(resourcePtr, gc, gc, BrowserGCPixel(gc), minX, minY,
            (unsigned int)(maxX - minX + 1), (unsigned int)(maxY - minY + 1),
            BrowserPaintPolygonAt, &polygon);
    BrowserMarkResourceDamage(resourcePtr, minX, minY,
	    (unsigned int)(maxX - minX + 1), (unsigned int)(maxY - minY + 1));
    ckfree(coords);
    return 1;
}
