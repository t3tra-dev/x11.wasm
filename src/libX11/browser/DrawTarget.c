#include "browser/Drawing.h"

int
BrowserValidateDrawableDimensions(
    Display **displayPtr,
    unsigned int width,
    unsigned int height,
    unsigned char requestCode)
{
    return BrowserValidateCard16(displayPtr, (long)width, 1, requestCode)
	    && BrowserValidateCard16(displayPtr, (long)height, 1,
		    requestCode);
}

/* The primitive can extend beyond the visible band. Preserve both the
 * rectangular GC clip and the independently applied bitmap clip mask. */
static void
BrowserClipShapeToBand(GC gc, int dx, int dy, int x, int y, int width, int height)
{
    X11WasmGCClip *clip = BrowserFindGCClip(gc, 0);
    if (!clip || !clip->enabled) {
        X11WasmJsSetClipRect(1, x, y, width, height);
        return;
    }
    XRectangle *rects = clip->rectCount ? ckalloc(clip->rectCount * sizeof(*rects)) : NULL;
    int count = 0;
    /* Express the intersections relative to the center of the CARD16
     * band, so even a band spanning a large drawable fits XRectangle. */
    int originX = x + width / 2, originY = y + height / 2;
    for (int i = 0; i < clip->rectCount; ++i) {
        XRectangle r = clip->rects[i];
        int64_t left = (int64_t)gc->clip_x_origin + dx + r.x;
        int64_t top = (int64_t)gc->clip_y_origin + dy + r.y;
        int64_t right = left + r.width, bottom = top + r.height;
        if (left < x) left = x;
        if (top < y) top = y;
        if (right > x + width) right = x + width;
        if (bottom > y + height) bottom = y + height;
        if (left < right && top < bottom) {
            rects[count++] = (XRectangle){left - originX, top - originY,
                    right - left, bottom - top};
        }
    }
    X11WasmJsSetClipRects(1, rects, count, originX, originY);
    if (rects) ckfree(rects);
}

/* Draw using the caller's active GC style and clip. IncludeInferiors uses
 * the backing surface of the topmost visible InputOutput child at each
 * point, while clip masks and patterns keep the original drawable origin. */
void
BrowserPaintOnTargets(X11WasmResource *resource, GC gc, GC style, unsigned long pixel,
        int x, int y, unsigned int width, unsigned int height, PaintShape paint, void *shape)
{
    if (!gc || gc->subwindow_mode != IncludeInferiors || !resource->firstChildPtr) {
        if (paint) paint(resource->id, pixel, 0, 0, shape);
        else X11WasmJsDrawRectangle(BrowserJsXId(resource->id), pixel, x, y, width, height, 1);
        return;
    }
    int left = x < 0 ? 0 : x, top = y < 0 ? 0 : y;
    int64_t right = (int64_t)x + width, bottom = (int64_t)y + height;
    if (right > resource->width) right = resource->width;
    if (bottom > resource->height) bottom = resource->height;
    for (int row = top; row < bottom && left < right;) {
        /* All horizontal runs in this band have the same stacking until
         * the first vertical boundary reached by any run. */
        int band = (int)bottom - row;
        for (int col = left; col < right && band > 1;) {
            int tx = col, ty = row, run = (int)right - col;
            BrowserDrawableRectangle(resource, &tx, &ty, &run, &band);
            col += run;
        }
        for (int col = left; col < right;) {
            int tx = col, ty = row, run = (int)right - col;
            X11WasmResource *target = BrowserDrawableRectangle(resource, &tx, &ty, &run, NULL);
            if (target) {
                BrowserApplyGCStyleAt(style, tx - col, ty - row);
                BrowserApplyGCClipAt(gc, target->id, tx - col, ty - row);
                if (paint) {
                    BrowserClipShapeToBand(gc, tx - col, ty - row, tx, ty, run, band);
                    paint(target->id, pixel, tx - col, ty - row, shape);
                } else {
                    X11WasmJsDrawRectangle(BrowserJsXId(target->id), pixel, tx, ty, run, band, 1);
                }
                if (target != resource) BrowserMarkResourceDamage(target, tx, ty, run, band);
            }
            col += run;
        }
        row += band;
    }
    BrowserApplyGCStyle(style);
    BrowserApplyGCClip(gc, resource->id);
}

void
BrowserPaintStyledRectangle(X11WasmResource *resource, GC gc, GC style, unsigned long pixel,
        int x, int y, unsigned int width, unsigned int height)
{
    BrowserPaintOnTargets(resource, gc, style, pixel, x, y, width, height, NULL, NULL);
}

void
BrowserPaintFilledRectangle(X11WasmResource *resource, GC gc, unsigned long pixel,
        int x, int y, unsigned int width, unsigned int height)
{
    BrowserPaintStyledRectangle(resource, gc, gc, pixel, x, y, width, height);
}
