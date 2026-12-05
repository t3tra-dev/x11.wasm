#include "XlibInt.h"
#include <math.h>
#include <float.h>
#include <sys/stat.h>

#define BROWSER_COLOR_CHANNEL_BITS 8U
#define BROWSER_COLOR_RED_SHIFT 16U
#define BROWSER_COLOR_GREEN_SHIFT 8U
#define BROWSER_COLOR_BLUE_SHIFT 0U
#define BROWSER_MAX_COLOR_CELL_COMBINATIONS 4096U

static int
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

static int
BrowserValidateColorFlags(
    Display **displayPtr,
    int flags,
    unsigned char requestCode)
{
    return BrowserValueOrError(displayPtr, flags,
	    (flags & ~(DoRed | DoGreen | DoBlue)) == 0, requestCode);
}

static int
BrowserValidateCopyPlanePlane(
    Display **displayPtr,
    unsigned long plane,
    unsigned int depth,
    unsigned char requestCode)
{
    Display *display;
    unsigned long depthMask = BrowserDepthPlaneMask(depth);

    if ((plane != 0UL) && ((plane & (plane - 1UL)) == 0UL)
	    && ((plane & ~depthMask) == 0UL)) {
	return 1;
    }
    display = (displayPtr != NULL) ? *displayPtr : NULL;
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
	if (displayPtr != NULL) {
	    *displayPtr = display;
	}
    }
    (void)BrowserReportXError(display, BadValue, (XID)plane, requestCode, 0);
    return 0;
}

static void
BrowserColorFromPixel(
    unsigned long pixel,
    XColor *colorPtr)
{
    if (colorPtr == NULL) {
	return;
    }
    colorPtr->red = (unsigned short)(((pixel >> 16) & 0xff) * 257U);
    colorPtr->green = (unsigned short)(((pixel >> 8) & 0xff) * 257U);
    colorPtr->blue = (unsigned short)((pixel & 0xff) * 257U);
    colorPtr->flags = DoRed | DoGreen | DoBlue;
}

static void
BrowserStoreColorDefinition(
    Colormap colormap,
    const XColor *definitionPtr)
{
    XColor color;

    if (definitionPtr == NULL) {
	return;
    }
    color = *definitionPtr;
    if (BrowserLookupColorEntry(colormap, color.pixel, &color)) {
	if (definitionPtr->flags & DoRed) {
	    color.red = definitionPtr->red;
	}
	if (definitionPtr->flags & DoGreen) {
	    color.green = definitionPtr->green;
	}
	if (definitionPtr->flags & DoBlue) {
	    color.blue = definitionPtr->blue;
	}
	color.flags |= (unsigned char)(definitionPtr->flags
		& (DoRed | DoGreen | DoBlue));
    } else {
	if (!(definitionPtr->flags & DoRed)) {
	    color.red = (unsigned short)(((color.pixel >> 16) & 0xff) * 257U);
	}
	if (!(definitionPtr->flags & DoGreen)) {
	    color.green = (unsigned short)(((color.pixel >> 8) & 0xff) * 257U);
	}
	if (!(definitionPtr->flags & DoBlue)) {
	    color.blue = (unsigned short)((color.pixel & 0xff) * 257U);
	}
	color.flags = (unsigned char)(definitionPtr->flags
		& (DoRed | DoGreen | DoBlue));
	if (color.flags == 0) {
	    color.flags = DoRed | DoGreen | DoBlue;
	}
    }
    BrowserRememberColor(colormap, &color);
}

static unsigned long
BrowserColorCellPlaneBits(
    const unsigned long *planeMasks,
    unsigned int nplanes,
    size_t combination)
{
    unsigned long planeBits = 0;
    unsigned int i;

    for (i = 0; i < nplanes; i++) {
	if (combination & ((size_t)1 << i)) {
	    planeBits |= planeMasks[i];
	}
    }
    return planeBits;
}

static int
BrowserAppendColorPlaneMasks(
    unsigned long *planeMasks,
    unsigned int planeMaskCapacity,
    int planeCount,
    unsigned int shift,
    unsigned int *totalPlaneCountPtr,
    unsigned long *maskReturn)
{
    unsigned long mask = 0;
    unsigned int totalPlaneCount;
    int i;

    if ((planeCount < 0)
	    || (planeCount > (int)BROWSER_COLOR_CHANNEL_BITS)
	    || (shift + (unsigned int)planeCount
	    > (unsigned int)(sizeof(unsigned long) * CHAR_BIT))) {
	return 0;
    }
    totalPlaneCount = *totalPlaneCountPtr;
    if (totalPlaneCount + (unsigned int)planeCount > planeMaskCapacity) {
	return 0;
    }
    for (i = 0; i < planeCount; i++) {
	unsigned long plane = 1UL << (shift + (unsigned int)i);

	planeMasks[totalPlaneCount++] = plane;
	mask |= plane;
    }
    *totalPlaneCountPtr = totalPlaneCount;
    *maskReturn = mask;
    return 1;
}

static int
BrowserMaskHasContiguousBits(
    unsigned long mask)
{
    if (mask == 0UL) {
	return 1;
    }
    while ((mask & 1UL) == 0UL) {
	mask >>= 1;
    }
    while ((mask & 1UL) != 0UL) {
	mask >>= 1;
    }
    return mask == 0UL;
}

static int
BrowserColorCellCombinationCount(
    unsigned int nplanes,
    size_t *combinationCountPtr)
{
    size_t combinationCount;

    if (nplanes >= (unsigned int)(sizeof(size_t) * CHAR_BIT)) {
	return 0;
    }
    combinationCount = ((size_t)1) << nplanes;
    if (combinationCount > (size_t)BROWSER_MAX_COLOR_CELL_COMBINATIONS) {
	return 0;
    }
    if (combinationCountPtr != NULL) {
	*combinationCountPtr = combinationCount;
    }
    return 1;
}

static int
BrowserColorCellBlockIsFree(
    Colormap colormap,
    unsigned long basePixel,
    const unsigned long *planeMasks,
    unsigned int nplanes,
    size_t combinationCount)
{
    size_t combination;

    for (combination = 0; combination < combinationCount; combination++) {
	unsigned long pixel = basePixel | BrowserColorCellPlaneBits(
		planeMasks, nplanes, combination);

	if (BrowserLookupColorEntry(colormap, pixel, NULL)) {
	    return 0;
	}
    }
    return 1;
}

static void
BrowserRememberColorCellBlock(
    Colormap colormap,
    unsigned long basePixel,
    const unsigned long *planeMasks,
    unsigned int nplanes,
    size_t combinationCount)
{
    XColor color;
    size_t combination;

    memset(&color, 0, sizeof(color));
    color.flags = DoRed | DoGreen | DoBlue;
    for (combination = 0; combination < combinationCount; combination++) {
	color.pixel = basePixel | BrowserColorCellPlaneBits(planeMasks,
		nplanes, combination);
	BrowserRememberColor(colormap, &color);
    }
}

static int
BrowserReserveColorCellBlock(
    Colormap colormap,
    const unsigned long *planeMasks,
    unsigned int nplanes,
    unsigned long planeMaskUnion,
    unsigned long *pixelReturn)
{
    size_t combinationCount;
    unsigned long basePixel;

    if (!BrowserColorCellCombinationCount(nplanes, &combinationCount)) {
	return 0;
    }
    for (basePixel = 0; ; basePixel++) {
	if ((basePixel & planeMaskUnion) != 0) {
	    continue;
	}
	if (BrowserColorCellBlockIsFree(colormap, basePixel, planeMasks,
		nplanes, combinationCount)) {
	    BrowserRememberColorCellBlock(colormap, basePixel, planeMasks,
		    nplanes, combinationCount);
	    *pixelReturn = basePixel;
	    return 1;
	}
    }
}

int XCopyArea(Display *d, Drawable s, Drawable t, GC g, int sx, int sy,
	unsigned int w, unsigned int h, int dx, int dy)
{
    X11WasmResource *sourcePtr = BrowserDrawableResourceOrError(&d, s,
	    X11_WASM_XREQ_COPY_AREA);
    X11WasmResource *targetPtr;

    if (sourcePtr == NULL) {
	return Success;
    }
    targetPtr = BrowserDrawableResourceOrError(&d, t,
	    X11_WASM_XREQ_COPY_AREA);
    if (targetPtr == NULL) {
	return Success;
    }
    if (sourcePtr->screen != targetPtr->screen || sourcePtr->depth != targetPtr->depth) {
        (void)BrowserBadMatchOrError(&d, t, X11_WASM_XREQ_COPY_AREA);
        return Success;
    }
    if (!BrowserDrawableGCDepthMatchesOrError(&d, targetPtr, t, g,
	    X11_WASM_XREQ_COPY_AREA)) {
	return Success;
    }
    if (!BrowserValidateDrawableDimensions(&d, w, h,
	    X11_WASM_XREQ_COPY_AREA)) {
	return Success;
    }
    BrowserApplyGCStyle(g);
    BrowserApplyGCClip(g, t);
    if (!BrowserCopyWithInferiors(d, sourcePtr, targetPtr, g, sx, sy, w, h, dx, dy, 0)) {
        BrowserStorePixmapCopy(d, s, sourcePtr, targetPtr, g, sx, sy, w, h, dx,
                dy, 0, AllPlanes, 0);
        (void)X11WasmJsCopyArea(BrowserJsXId(s), BrowserJsXId(t), sx, sy, w, h,
                dx, dy);
    }
    BrowserMarkResourceDamage(targetPtr, dx, dy, w, h);
    (void)BrowserFinishCopyExposure(d, sourcePtr, targetPtr, t, g, sx, sy,
	    w, h, dx, dy, X11_WASM_XREQ_COPY_AREA);
    return XNoOp(d);
}
int XCopyPlane(Display *d, Drawable s, Drawable t, GC g, int sx, int sy,
	unsigned int w, unsigned int h, int dx, int dy, unsigned long p)
{
    X11WasmResource *sourcePtr = BrowserDrawableResourceOrError(&d, s,
	    X11_WASM_XREQ_COPY_PLANE);
    X11WasmResource *targetPtr;

    if (sourcePtr == NULL) {
	return Success;
    }
    targetPtr = BrowserDrawableResourceOrError(&d, t,
	    X11_WASM_XREQ_COPY_PLANE);
    if (targetPtr == NULL) {
	return Success;
    }
    if (sourcePtr->screen != targetPtr->screen) {
        (void)BrowserBadMatchOrError(&d, t, X11_WASM_XREQ_COPY_PLANE);
        return Success;
    }
    if (!BrowserDrawableGCDepthMatchesOrError(&d, targetPtr, t, g,
	    X11_WASM_XREQ_COPY_PLANE)) {
	return Success;
    }
    if (!BrowserValidateDrawableDimensions(&d, w, h,
	    X11_WASM_XREQ_COPY_PLANE)) {
	return Success;
    }
    if (!BrowserValidateCopyPlanePlane(&d, p, sourcePtr->depth,
	    X11_WASM_XREQ_COPY_PLANE)) {
	return Success;
    }
    BrowserApplyGCStyle(g);
    BrowserApplyGCClip(g, t);
    if (!BrowserCopyWithInferiors(d, sourcePtr, targetPtr, g, sx, sy, w, h, dx, dy, p)) {

        int sourceIsClipMask = g && ((X11WasmGC *)g)->clipMask == sourcePtr;
        BrowserStorePixmapCopy(d, s, sourcePtr, targetPtr, g, sx, sy, w, h, dx,
                dy, 1, p, sourceIsClipMask);
        (void)X11WasmJsCopyPlane(BrowserJsXId(s), BrowserJsXId(t), sx, sy,
                w, h, dx, dy, (g != NULL) ? g->foreground : 0,
                (g != NULL) ? g->background : 0xffffff, p,
                sourceIsClipMask);
    }
    BrowserMarkResourceDamage(targetPtr, dx, dy, w, h);
    (void)BrowserFinishCopyExposure(d, sourcePtr, targetPtr, t, g, sx, sy,
	    w, h, dx, dy, X11_WASM_XREQ_COPY_PLANE);
    return XNoOp(d);
}
typedef void (*PaintShape)(Drawable target, unsigned long pixel, int dx, int dy,
        void *shape);
static void BrowserPaintOnTargets(X11WasmResource *, GC, GC, unsigned long,
        int, int, unsigned int, unsigned int, PaintShape, void *);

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

static int
BrowserDrawArc(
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
    unsigned int lineWidth;
    int pad;

    if (resourcePtr == NULL) {
	return 0;
    }
    if (!BrowserDrawableGCDepthMatchesOrError(displayPtr, resourcePtr, drawable,
	    gc, requestCode)) {
	return 0;
    }
    if (!BrowserValidateDrawableDimensions(displayPtr, width, height,
	    requestCode)) {
	return 0;
    }
    lineWidth = BrowserGCLineWidth(gc);
    pad = (int)((lineWidth + 1U) / 2U) + 1;
    BrowserApplyGCStyle(gc);
    BrowserApplyGCClip(gc, drawable);
    PaintArc arc = {x, y, width, height, angle1, angle2, 0, 0, gc ? gc->line_width : 0};
    BrowserPaintOnTargets(resourcePtr, gc, gc, BrowserGCPixel(gc), x - pad, y - pad,
            width + 2 * pad, height + 2 * pad, BrowserPaintArcAt, &arc);
    BrowserMarkResourceDamage(resourcePtr, x - pad, y - pad,
	    width + (unsigned int)(pad * 2),
	    height + (unsigned int)(pad * 2));
    return 1;
}

int XDrawArc(Display *d, Drawable dr, GC g, int x, int y, unsigned int w,
	unsigned int h, int a1, int a2)
{
    if (!BrowserDrawArc(&d, dr, g, x, y, w, h, a1, a2,
	    X11_WASM_XREQ_POLY_ARC)) {
	return Success;
    }
    return XNoOp(d);
}
int XDrawArcs(Display *d, Drawable dr, GC g, XArc *a, int n)
{
    int i;

    if ((a == NULL) || (n <= 0)) {
	return Success;
    }
    if (BrowserDrawableResourceOrError(&d, dr,
	    X11_WASM_XREQ_POLY_ARC) == NULL) {
	return Success;
    }
    if (!BrowserOptionalGCOrError(&d, g, X11_WASM_XREQ_POLY_ARC)) {
	return Success;
    }
    for (i = 0; i < n; i++) {
	if (!BrowserDrawArc(&d, dr, g, a[i].x, a[i].y, a[i].width,
		a[i].height, a[i].angle1, a[i].angle2,
		X11_WASM_XREQ_POLY_ARC)) {
	    return Success;
	}
    }
    return XNoOp(d);
}
typedef struct { double x, y; } StrokePoint;
typedef struct {
    int y, left, right, odd;
    size_t order;
} StrokeSpan;
typedef struct {
    StrokeSpan *spans;
    size_t count, capacity;
    int width, height, odd;
} StrokeRaster;

static int
BrowserStrokeSpan(StrokeRaster *raster, int y, double xmin, double xmax)
{
    if (xmin >= xmax || xmax <= 0 || xmin >= raster->width) return 1;
    /* Intersecting a slanted edge through an integer pixel can leave a
     * few round-off bits on either side of that pixel. */
    double tolerance = 8 * DBL_EPSILON * (1 + raster->width + raster->height);
    int left = (int)fmax(0, ceil(xmin - tolerance));
    int right = (int)fmin(raster->width, ceil(xmax - tolerance));
    if (left >= right) return 1;
    if (raster->count == raster->capacity) {
        size_t capacity = raster->capacity ? raster->capacity * 2 : 32;
        if (capacity > SIZE_MAX / sizeof(StrokeSpan)) return 0;
        StrokeSpan *spans = realloc(raster->spans, capacity * sizeof(StrokeSpan));
        if (!spans) return 0;
        raster->spans = spans;
        raster->capacity = capacity;
    }
    raster->spans[raster->count] = (StrokeSpan){y, left, right, raster->odd, raster->count};
    raster->count++;
    return 1;
}

static int
BrowserStrokeDisk(StrokeRaster *raster, StrokePoint p, double radius)
{
    int first = (int)fmin(raster->height, fmax(0, ceil(p.y - radius)));
    for (int y = first; y < raster->height && y < p.y + radius; y++) {
        double dy = y - p.y;
        double extent = sqrt(fmax(0, radius * radius - dy * dy));
        /* The center of the uppermost pixel is on the closed top edge. */
        if (extent == 0 && dy < 0) {
            if (!BrowserStrokeSpan(raster, y, p.x, p.x + 1)) return 0;
        } else if (!BrowserStrokeSpan(raster, y, p.x - extent, p.x + extent)) {
            return 0;
        }
    }
    return 1;
}

/* A wide line covers integer pixel centers. Edges include their upper or
 * left boundary and exclude their lower or right boundary (X11 PolyLine). */
static int
BrowserStrokePolygon(StrokeRaster *raster, const StrokePoint *vertices, int count)
{
    double ymin = vertices[0].y, ymax = ymin;
    for (int i = 1; i < count; i++) {
        ymin = fmin(ymin, vertices[i].y);
        ymax = fmax(ymax, vertices[i].y);
    }
    int first = (int)fmin(raster->height, fmax(0, ceil(ymin)));
    for (int y = first; y < raster->height && y < ymax; y++) {
        double xmin = raster->width, xmax = 0;
        for (int i = 0, j = count - 1; i < count; j = i++) {
            StrokePoint a = vertices[j], b = vertices[i];
            if ((a.y <= y && y < b.y) || (b.y <= y && y < a.y)) {
                double x = a.x + (y - a.y) * (b.x - a.x) / (b.y - a.y);
                xmin = fmin(xmin, x);
                xmax = fmax(xmax, x);
            }
        }
        if (!BrowserStrokeSpan(raster, y, xmin, xmax)) return 0;
    }
    return 1;
}

static int
BrowserStrokeJoin(StrokeRaster *raster, StrokePoint p, StrokePoint a,
        StrokePoint b, int join, double radius)
{
    if (join == JoinRound) return BrowserStrokeDisk(raster, p, radius);
    double turn = a.x * b.y - a.y * b.x;
    if (turn == 0) return 1;
    double side = turn > 0 ? -radius : radius;
    StrokePoint n = {-side * a.y, side * a.x}, m = {-side * b.y, side * b.x};
    StrokePoint vertices[4] = {p, {p.x + n.x, p.y + n.y}, {p.x + m.x, p.y + m.y}};
    double dot = a.x * b.x + a.y * b.y;
    /* X11 uses a bevel below the 11-degree interior-angle cutoff. */
    if (join == JoinMiter && dot > -0.981627183447664) {
        vertices[3] = vertices[2];
        vertices[2] = (StrokePoint){p.x + (n.x + m.x) / (1 + dot),
                                    p.y + (n.y + m.y) / (1 + dot)};
        return BrowserStrokePolygon(raster, vertices, 4);
    }
    return BrowserStrokePolygon(raster, vertices, 3);
}

static int
BrowserCompareStrokeSpans(const void *a, const void *b)
{
    const StrokeSpan *left = a, *right = b;
    return left->y == right->y ? left->left - right->left : left->y - right->y;
}

static int
BrowserCompareStrokeOrder(const void *a, const void *b)
{
    const StrokeSpan *left = a, *right = b;
    if (left->y != right->y) return left->y - right->y;
    return (left->order > right->order) - (left->order < right->order);
}

static int
BrowserWideLine(GC gc)
{
    return gc && gc->line_width > 0;
}

/* direction points out of the stroke at its endpoint. */
static int
BrowserStrokeCap(StrokeRaster *raster, StrokePoint p, StrokePoint direction,
        double radius, int cap)
{
    if (cap == CapRound) return BrowserStrokeDisk(raster, p, radius);
    if (cap != CapProjecting) return 1;
    double dx = direction.x * radius, dy = direction.y * radius;
    StrokePoint corners[] = {{p.x - dy, p.y + dx}, {p.x + dy, p.y - dx},
                             {p.x + dy + dx, p.y - dx + dy},
                             {p.x - dy + dx, p.y + dx + dy}};
    return BrowserStrokePolygon(raster, corners, 4);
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
static void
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

static int
BrowserPaintStroke(StrokeRaster *raster, X11WasmResource *resource, GC gc)
{
    if (!raster->count) return 1;
    int twoColors = gc->line_style == LineDoubleDash;
    unsigned char *row = twoColors ? malloc(raster->width) : NULL;
    if (twoColors && !row) return 0;
    qsort(raster->spans, raster->count, sizeof(StrokeSpan),
          twoColors ? BrowserCompareStrokeOrder : BrowserCompareStrokeSpans);
    int left = raster->width, right = 0;
    unsigned long colors[] = {gc->foreground,
        gc->fill_style == FillOpaqueStippled ? gc->foreground : gc->background};
    for (size_t i = 0; i < raster->count;) {
        StrokeSpan span = raster->spans[i++];
        if (twoColors) {
            /* Intersecting parts of one wide path apply the GC exactly
             * once. The later dash selects the ink in their shared pixels. */
            size_t first = i - 1;
            while (i < raster->count && raster->spans[i].y == span.y) {
                if (raster->spans[i].left < span.left) span.left = raster->spans[i].left;
                if (raster->spans[i].right > span.right) span.right = raster->spans[i].right;
                ++i;
            }
            memset(row + span.left, 2, span.right - span.left);
            for (size_t j = first; j < i; j++) {
                StrokeSpan piece = raster->spans[j];
                memset(row + piece.left, piece.odd, piece.right - piece.left);
            }
            for (int x = span.left; x < span.right;) {
                int begin = x++;
                while (x < span.right && row[x] == row[begin]) ++x;
                if (row[begin] != 2)
                    BrowserPaintFilledRectangle(resource, gc, colors[row[begin]],
                                                begin, span.y, x - begin, 1);
            }
        } else {
            while (i < raster->count && raster->spans[i].y == span.y &&
                    raster->spans[i].left <= span.right) {
                if (raster->spans[i].right > span.right) span.right = raster->spans[i].right;
                ++i;
            }
            BrowserPaintFilledRectangle(resource, gc, gc->foreground,
                                       span.left, span.y, span.right - span.left, 1);
        }
        if (span.left < left) left = span.left;
        if (span.right > right) right = span.right;
    }
    BrowserMarkResourceDamage(resource, left, raster->spans[0].y, right - left,
            1 + raster->spans[raster->count - 1].y - raster->spans[0].y);
    free(row);
    return 1;
}

typedef struct {
    const unsigned char *list;
    int count, index;
    int odd;
    double remaining, period;
} StrokeDash;

static void
BrowserAdvanceDash(StrokeDash *dash, double distance)
{
    if (distance >= dash->period) distance = fmod(distance, dash->period);
    while (distance >= dash->remaining) {
        distance -= dash->remaining;
        dash->index = (dash->index + 1) % dash->count;
        dash->odd ^= 1;
        dash->remaining = dash->list[dash->index];
    }
    dash->remaining -= distance;
}

static void
BrowserStartDash(StrokeDash *dash, GC gc)
{
    if (!BrowserGetGCDashes(gc, &dash->list, &dash->count)) {
        dash->list = (const unsigned char *)&gc->dashes;
        dash->count = 1;
    }
    for (int i = 0; i < dash->count; ++i) dash->period += dash->list[i];
    if (dash->count % 2) dash->period *= 2;
    dash->remaining = dash->list[0];
    BrowserAdvanceDash(dash, (unsigned short)gc->dash_offset);
}

/* Parametric line clipping keeps an off-screen prefix or suffix from
 * iterating through one dash at a time. Keep room for projecting caps. */
static void
BrowserClipDashAxis(double origin, double direction, double low, double high,
        double *enter, double *leave)
{
    if (direction == 0) {
        if (origin < low || origin > high) *enter = *leave;
        return;
    }
    double a = (low - origin) / direction;
    double b = (high - origin) / direction;
    *enter = fmax(*enter, fmin(a, b));
    *leave = fmin(*leave, fmax(a, b));
}

static int
BrowserStrokeBody(StrokeRaster *raster, StrokePoint p, StrokePoint q,
        StrokePoint direction, double radius)
{
    double nx = -direction.y * radius, ny = direction.x * radius;
    StrokePoint corners[] = {{p.x + nx, p.y + ny}, {q.x + nx, q.y + ny},
                             {q.x - nx, q.y - ny}, {p.x - nx, p.y - ny}};
    return BrowserStrokePolygon(raster, corners, 4);
}

static int
BrowserDrawWidePath(Display **display, X11WasmResource *resource, GC gc,
        StrokePoint first, const XPoint *points, int count, int mode,
        const StrokePoint *absoluteEndpoints, unsigned char request)
{
    StrokeRaster raster = {.width = resource->width, .height = resource->height};
    StrokePoint p = first, previous = {0, 0}, initial = {0, 0};
    int haveSegment = 0, previousInk = 0, firstInk = 0, ok = 1;
    double radius = gc->line_width / 2.0;
    StrokeDash dash = {0};
    int dashed = gc->line_style != LineSolid;
    int onOff = gc->line_style == LineOnOffDash;
    if (dashed) {
        BrowserStartDash(&dash, gc);
        firstInk = dash.odd;
    }
    for (int i = 1; i < count && ok; ++i) {
        StrokePoint q;
        if (absoluteEndpoints) {
            q = absoluteEndpoints[i - 1];
        } else {
            q = (StrokePoint){points[i].x, points[i].y};
            if (mode == CoordModePrevious) { q.x += p.x; q.y += p.y; }
        }
        double dx = q.x - p.x, dy = q.y - p.y;
        if (!dx && !dy) continue;
        double length = hypot(dx, dy);
        StrokePoint direction = {dx / length, dy / length};
        StrokePoint backward = {-direction.x, -direction.y};
        raster.odd = dash.odd;
        if (!haveSegment) {
            initial = direction;
        } else if (!onOff || previousInk == dash.odd) {
            if (!onOff || !dash.odd)
                ok = BrowserStrokeJoin(&raster, p, previous, direction, gc->join_style, radius);
        } else {
            raster.odd = 0;
            ok = BrowserStrokeCap(&raster, p, previousInk ? backward : previous, radius, gc->cap_style);
        }
        double along = 0, leave = length;
        if (dashed) {
            double margin = 2 * radius + 1;
            BrowserClipDashAxis(p.x, direction.x, -margin, resource->width + margin, &along, &leave);
            BrowserClipDashAxis(p.y, direction.y, -margin, resource->height + margin, &along, &leave);
            if (along >= leave) along = leave = length;
            if (along > 0) BrowserAdvanceDash(&dash, along);
        }
        while (along < leave && ok) {
            int color = dash.odd;
            double segment = leave - along;
            double step = dashed ? fmin(segment, dash.remaining) : segment;
            double next = step == segment ? leave : along + step;
            StrokePoint a = {p.x + along * direction.x, p.y + along * direction.y};
            StrokePoint b = next == length ? q :
                    (StrokePoint){p.x + next * direction.x, p.y + next * direction.y};
            if (!onOff || !color) {
                raster.odd = color;
                ok = BrowserStrokeBody(&raster, a, b, direction, radius);
                if (onOff && along > 0 && ok)
                    ok = BrowserStrokeCap(&raster, a, backward, radius, gc->cap_style);
                if (onOff && next < length && ok)
                    ok = BrowserStrokeCap(&raster, b, direction, radius, gc->cap_style);
            }
            if (dashed) BrowserAdvanceDash(&dash, step);
            along = next;
        }
        if (dashed && leave < length) BrowserAdvanceDash(&dash, length - leave);
        if (dashed) previousInk = dash.odd ^ (dash.remaining == dash.list[dash.index]);
        haveSegment = 1;
        previous = direction;
        p = q;
    }
    StrokePoint backward = {-initial.x, -initial.y};
    raster.odd = firstInk;
    if (ok && haveSegment && p.x == first.x && p.y == first.y) {
        if (!onOff || (previousInk == firstInk && !firstInk))
            ok = BrowserStrokeJoin(&raster, first, previous, initial, gc->join_style, radius);
        else if (previousInk != firstInk) {
            raster.odd = 0;
            ok = BrowserStrokeCap(&raster, first, previousInk ? backward : previous, radius, gc->cap_style);
        }
    } else if (ok) {
        if (!haveSegment) {
            backward = (StrokePoint){-1, 0};
            previous = (StrokePoint){1, 0};
            previousInk = firstInk;
        }
        if (!onOff || !firstInk)
            ok = BrowserStrokeCap(&raster, first, backward, radius, gc->cap_style);
        raster.odd = previousInk;
        if (ok && (!onOff || !previousInk))
            ok = BrowserStrokeCap(&raster, p, previous, radius, gc->cap_style);
    }
    if (ok) {
        BrowserApplyGCStyle(gc);
        BrowserApplyGCClip(gc, resource->id);
        ok = BrowserPaintStroke(&raster, resource, gc);
    }
    if (!ok) (void)BrowserReportXError(*display, BadAlloc, resource->id, request, 0);
    free(raster.spans);
    return ok;
}

static int
BrowserDrawLine(
    Display **displayPtr,
    Drawable drawable,
    GC gc,
    int x1,
    int y1,
    int x2,
    int y2,
    int includeLast,
    StrokeDash *pathDash,
    unsigned char requestCode)
{
    X11WasmResource *resourcePtr = BrowserDrawableResourceOrError(displayPtr,
	    drawable, requestCode);
    int x = (x1 < x2) ? x1 : x2;
    int y = (y1 < y2) ? y1 : y2;
    unsigned int width = (unsigned int)(((x1 > x2) ? x1 - x2 : x2 - x1) + 1);
    unsigned int height = (unsigned int)(((y1 > y2) ? y1 - y2 : y2 - y1) + 1);

    if (resourcePtr == NULL) {
	return 0;
    }
    if (!BrowserDrawableGCDepthMatchesOrError(displayPtr, resourcePtr, drawable,
	    gc, requestCode)) {
	return 0;
    }
    if (BrowserWideLine(gc)) {
        StrokePoint end = {x2, y2};
        return BrowserDrawWidePath(displayPtr, resourcePtr, gc, (StrokePoint){x1, y1},
                                   NULL, 2, CoordModeOrigin, &end, requestCode);
    }
    BrowserApplyGCStyle(gc);
    BrowserApplyGCClip(gc, drawable);
    int dashed = gc && gc->line_style != LineSolid;
    if (!dashed && (x1 == x2 || y1 == y2)) {
        /* Canvas butt caps cover half a pixel at either end of an X thin line. */
        int omitLast = !includeLast || (gc && gc->cap_style == CapNotLast);
        if (omitLast && (x1 != x2 || y1 != y2)) {
            if (x1 != x2) {
                width--;
                if (x2 < x1) x++;
            }
            if (y1 != y2) {
                height--;
                if (y2 < y1) y++;
            }
        }
        if (!omitLast || x1 != x2 || y1 != y2)
            BrowserPaintFilledRectangle(resourcePtr, gc, BrowserGCPixel(gc),
                    x, y, width, height);
    } else {
        /* A thin line visits one device pixel for each step on its major
         * axis. Clip the iteration range before rasterizing off-screen lines. */
        int64_t dx = (int64_t)x2 - x1, dy = (int64_t)y2 - y1;
        int64_t ax = llabs(dx), ay = llabs(dy);
        int xMajor = ax >= ay;
        int64_t major = xMajor ? ax : ay, minor = xMajor ? ay : ax;
        int step = (xMajor ? dx : dy) > 0 ? 1 : -1;
        int minorStep = (xMajor ? dy : dx) > 0 ? 1 : -1;
        int64_t start = xMajor ? x1 : y1;
        int64_t limit = xMajor ? resourcePtr->width : resourcePtr->height;
        int64_t lo = step > 0 ? -start : start - limit + 1;
        int64_t hi = step > 0 ? limit - 1 - start : start;
        int64_t last = major - (!includeLast || (gc && gc->cap_style == CapNotLast));
        if (hi > last) hi = last;
        if (lo < 0) lo = 0;
        StrokeDash dash = {0};
        if (dashed) {
            if (pathDash && pathDash->list) dash = *pathDash;
            else BrowserStartDash(&dash, gc);
            /* Connected segments continue at the next vertex, including
             * when clipping hides either end of the current segment. */
            if (pathDash) {
                *pathDash = dash;
                BrowserAdvanceDash(pathDash, major);
            }
            BrowserAdvanceDash(&dash, lo);
        }
        for (int64_t i = lo; i <= hi; i++) {
            uint64_t offset = major
                    ? ((uint64_t)i * (uint64_t)minor + (uint64_t)major / 2) / (uint64_t)major
                    : 0;
            int a = (int)(start + step * i);
            int b = (int)((xMajor ? y1 : x1) + minorStep * (int64_t)offset);
            if ((!dash.odd || gc->line_style == LineDoubleDash) && b >= 0 &&
                    (unsigned)b < (xMajor ? resourcePtr->height : resourcePtr->width)) {
                unsigned long pixel = dash.odd && gc->fill_style != FillOpaqueStippled
                        ? gc->background : BrowserGCPixel(gc);
                BrowserPaintFilledRectangle(resourcePtr, gc, pixel,
                        xMajor ? a : b, xMajor ? b : a, 1, 1);
            }
            if (dashed) BrowserAdvanceDash(&dash, 1);
        }
    }
    BrowserMarkResourceDamage(resourcePtr, x, y, width, height);
    return 1;
}

int XDrawLine(Display *d, Drawable dr, GC g, int x1, int y1, int x2, int y2)
{
    if (!BrowserDrawLine(&d, dr, g, x1, y1, x2, y2, True, NULL,
	    X11_WASM_XREQ_POLY_LINE)) {
	return Success;
    }
    return XNoOp(d);
}
int XDrawLines(Display *d, Drawable dr, GC g, XPoint *p, int n, int m)
{
    int i;
    int x;
    int y;

    if ((p == NULL) || (n <= 1)) {
	return Success;
    }
    X11WasmResource *resource = BrowserDrawableResourceOrError(&d, dr,
            X11_WASM_XREQ_POLY_LINE);
    if (!resource) {
        return Success;
    }
    if (!BrowserValidateCoordMode(&d, m, X11_WASM_XREQ_POLY_LINE)) {
	return Success;
    }
    if (!BrowserOptionalGCOrError(&d, g, X11_WASM_XREQ_POLY_LINE)) {
	return Success;
    }
    if (BrowserWideLine(g)) {
        if (BrowserDrawableGCDepthMatchesOrError(&d, resource, dr, g, X11_WASM_XREQ_POLY_LINE) &&
                BrowserDrawWidePath(&d, resource, g, (StrokePoint){p[0].x, p[0].y},
                                    p, n, m, NULL, X11_WASM_XREQ_POLY_LINE))
            return XNoOp(d);
        return Success;
    }
    StrokeDash dash = {0};
    x = p[0].x;
    y = p[0].y;
    for (i = 1; i < n; i++) {
	int nextX = p[i].x;
	int nextY = p[i].y;

	if (m == CoordModePrevious) {
	    nextX += x;
	    nextY += y;
	}
	int last = i == n - 1 && (n == 2 || nextX != p[0].x || nextY != p[0].y);
	if (!BrowserDrawLine(&d, dr, g, x, y, nextX, nextY, last, &dash,
		X11_WASM_XREQ_POLY_LINE)) {
	    return Success;
	}
	x = nextX;
	y = nextY;
    }
    return XNoOp(d);
}

static int
BrowserDrawPoint(
    Display **displayPtr,
    Drawable drawable,
    GC gc,
    int x,
    int y,
    unsigned char requestCode)
{
    X11WasmResource *resourcePtr = BrowserDrawableResourceOrError(displayPtr,
	    drawable, requestCode);

    if (resourcePtr == NULL) {
	return 0;
    }
    if (!BrowserDrawableGCDepthMatchesOrError(displayPtr, resourcePtr, drawable,
	    gc, requestCode)) {
	return 0;
    }
    int targetX = x, targetY = y;
    if (gc && gc->subwindow_mode == IncludeInferiors && resourcePtr->firstChildPtr) {
        resourcePtr = BrowserPointDrawable(resourcePtr, &targetX, &targetY);
        if (!resourcePtr)
            return 1;
    }
    /* PolyPoint uses the foreground pixel regardless of the GC fill style. */
    (void)X11WasmJsSetDrawStyle(gc ? gc->function : GXcopy, 1, LineSolid,
            CapButt, JoinMiter, 0, 4, NULL, 0, FillSolid, None, None, 0, 0,
            0, 14, "sans-serif", gc ? gc->plane_mask : AllPlanes);
    BrowserApplyGCClipAt(gc, resourcePtr->id, targetX - x, targetY - y);
    (void)X11WasmJsDrawRectangle(BrowserJsXId(resourcePtr->id), BrowserGCPixel(gc),
            targetX, targetY, 1, 1, 1);
    BrowserMarkResourceDamage(resourcePtr, targetX, targetY, 1, 1);
    return 1;
}

int XDrawPoint(Display *d, Drawable dr, GC g, int x, int y)
{
    if (!BrowserDrawPoint(&d, dr, g, x, y, X11_WASM_XREQ_POLY_POINT)) {
	return Success;
    }
    return XNoOp(d);
}
int XDrawPoints(Display *d, Drawable dr, GC g, XPoint *p, int n, int m)
{
    int i;
    int x = 0;
    int y = 0;

    if ((p == NULL) || (n <= 0)) {
	return Success;
    }
    if (BrowserDrawableResourceOrError(&d, dr,
	    X11_WASM_XREQ_POLY_POINT) == NULL) {
	return Success;
    }
    if (!BrowserValidateCoordMode(&d, m, X11_WASM_XREQ_POLY_POINT)) {
	return Success;
    }
    if (!BrowserOptionalGCOrError(&d, g, X11_WASM_XREQ_POLY_POINT)) {
	return Success;
    }
    for (i = 0; i < n; i++) {
	if ((m == CoordModePrevious) && (i > 0)) {
	    x += p[i].x;
	    y += p[i].y;
	} else {
	    x = p[i].x;
	    y = p[i].y;
	}
	if (!BrowserDrawPoint(&d, dr, g, x, y,
		X11_WASM_XREQ_POLY_POINT)) {
	    return Success;
	}
    }
    return XNoOp(d);
}

static int
BrowserDrawRectangle(
    Display **displayPtr,
    Drawable drawable,
    GC gc,
    int x,
    int y,
    unsigned int width,
    unsigned int height,
    unsigned char requestCode)
{
    X11WasmResource *resourcePtr = BrowserDrawableResourceOrError(displayPtr,
	    drawable, requestCode);

    if (resourcePtr == NULL) {
	return 0;
    }
    if (!BrowserDrawableGCDepthMatchesOrError(displayPtr, resourcePtr, drawable,
	    gc, requestCode)) {
	return 0;
    }
    if (!BrowserValidateDrawableDimensions(displayPtr, width, height,
	    requestCode)) {
	return 0;
    }
    if (BrowserWideLine(gc)) {
        double right = (double)x + width, bottom = (double)y + height;
        StrokePoint corners[] = {{right, y}, {right, bottom}, {x, bottom}, {x, y}};
        return BrowserDrawWidePath(displayPtr, resourcePtr, gc, (StrokePoint){x, y},
                                   NULL, 5, CoordModeOrigin, corners, requestCode);
    }
    BrowserApplyGCStyle(gc);
    BrowserApplyGCClip(gc, drawable);
    (void)X11WasmJsDrawRectangle(BrowserJsXId(drawable), BrowserGCPixel(gc),
	    x, y, width, height, 0);
    BrowserMarkResourceDamage(resourcePtr, x, y, width + 1, height + 1);
    return 1;
}

int XDrawRectangle(Display *d, Drawable dr, GC g, int x, int y,
	unsigned int w, unsigned int h)
{
    if (!BrowserDrawRectangle(&d, dr, g, x, y, w, h,
	    X11_WASM_XREQ_POLY_RECTANGLE)) {
	return Success;
    }
    return XNoOp(d);
}
int XDrawRectangles(Display *d, Drawable dr, GC g, XRectangle *r, int n)
{
    int i;

    if ((r == NULL) || (n <= 0)) {
	return Success;
    }
    if (BrowserDrawableResourceOrError(&d, dr,
	    X11_WASM_XREQ_POLY_RECTANGLE) == NULL) {
	return Success;
    }
    if (!BrowserOptionalGCOrError(&d, g, X11_WASM_XREQ_POLY_RECTANGLE)) {
	return Success;
    }
    for (i = 0; i < n; i++) {
	if (!BrowserDrawRectangle(&d, dr, g, r[i].x, r[i].y, r[i].width,
		r[i].height, X11_WASM_XREQ_POLY_RECTANGLE)) {
	    return Success;
	}
    }
    return XNoOp(d);
}
int XDrawSegments(Display *d, Drawable dr, GC g, XSegment *s, int n)
{
    int i;

    if ((s == NULL) || (n <= 0)) {
	return Success;
    }
    if (BrowserDrawableResourceOrError(&d, dr,
	    X11_WASM_XREQ_POLY_SEGMENT) == NULL) {
	return Success;
    }
    if (!BrowserOptionalGCOrError(&d, g, X11_WASM_XREQ_POLY_SEGMENT)) {
	return Success;
    }
    for (i = 0; i < n; i++) {
	if (!BrowserDrawLine(&d, dr, g, s[i].x1, s[i].y1, s[i].x2,
		s[i].y2, True, NULL, X11_WASM_XREQ_POLY_SEGMENT)) {
	    return Success;
	}
    }
    return XNoOp(d);
}
static int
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
    if (!BrowserDrawableGCDepthMatchesOrError(displayPtr, resourcePtr, drawable,
	    gc, requestCode)) {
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

int XFillArc(Display *d, Drawable dr, GC g, int x, int y, unsigned int w,
	unsigned int h, int a1, int a2)
{
    if (!BrowserFillArc(&d, dr, g, x, y, w, h, a1, a2,
	    X11_WASM_XREQ_POLY_FILL_ARC)) {
	return Success;
    }
    return XNoOp(d);
}
int XFillArcs(Display *d, Drawable dr, GC g, XArc *a, int n)
{
    int i;

    if ((a == NULL) || (n <= 0)) {
	return Success;
    }
    if (BrowserDrawableResourceOrError(&d, dr,
	    X11_WASM_XREQ_POLY_FILL_ARC) == NULL) {
	return Success;
    }
    if (!BrowserOptionalGCOrError(&d, g, X11_WASM_XREQ_POLY_FILL_ARC)) {
	return Success;
    }
    for (i = 0; i < n; i++) {
	if (!BrowserFillArc(&d, dr, g, a[i].x, a[i].y, a[i].width,
		a[i].height, a[i].angle1, a[i].angle2,
		X11_WASM_XREQ_POLY_FILL_ARC)) {
	    return Success;
	}
    }
    return XNoOp(d);
}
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

static int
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
    if (!BrowserDrawableGCDepthMatchesOrError(displayPtr, resourcePtr, drawable,
	    gc, requestCode)) {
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

int XFillPolygon(Display *d, Drawable dr, GC g, XPoint *p, int n, int shape,
	int mode)
{
    if (!BrowserFillPolygon(&d, dr, g, p, n, shape, mode,
	    X11_WASM_XREQ_FILL_POLY)) {
	return Success;
    }
    return XNoOp(d);
}

static int
BrowserFillRectangle(
    Display **displayPtr,
    Drawable drawable,
    GC gc,
    int x,
    int y,
    unsigned int width,
    unsigned int height,
    unsigned char requestCode)
{
    X11WasmResource *resourcePtr = BrowserDrawableResourceOrError(displayPtr,
	    drawable, requestCode);

    if (resourcePtr == NULL) {
	return 0;
    }
    if (!BrowserDrawableGCDepthMatchesOrError(displayPtr, resourcePtr, drawable,
	    gc, requestCode)) {
	return 0;
    }
    if (!BrowserValidateDrawableDimensions(displayPtr, width, height,
	    requestCode)) {
	return 0;
    }
    BrowserApplyGCStyle(gc);
    BrowserApplyGCClip(gc, drawable);
    BrowserPaintFilledRectangle(resourcePtr, gc, BrowserGCPixel(gc), x, y, width, height);
    BrowserMarkResourceDamage(resourcePtr, x, y, width, height);
    return 1;
}

int XFillRectangle(Display *d, Drawable dr, GC g, int x, int y,
	unsigned int w, unsigned int h)
{
    if (!BrowserFillRectangle(&d, dr, g, x, y, w, h,
	    X11_WASM_XREQ_POLY_FILL_RECTANGLE)) {
	return Success;
    }
    return XNoOp(d);
}
int XFillRectangles(Display *d, Drawable dr, GC g, XRectangle *r, int n)
{
    int i;

    if ((r == NULL) || (n <= 0)) {
	return Success;
    }
    if (BrowserDrawableResourceOrError(&d, dr,
	    X11_WASM_XREQ_POLY_FILL_RECTANGLE) == NULL) {
	return Success;
    }
    if (!BrowserOptionalGCOrError(&d, g,
	    X11_WASM_XREQ_POLY_FILL_RECTANGLE)) {
	return Success;
    }
    for (i = 0; i < n; i++) {
	if (!BrowserFillRectangle(&d, dr, g, r[i].x, r[i].y, r[i].width,
		r[i].height, X11_WASM_XREQ_POLY_FILL_RECTANGLE)) {
	    return Success;
	}
    }
    return XNoOp(d);
}

Status
XAllocColor(
    Display *display,
    Colormap colormap,
    XColor *color)
{
    if (!BrowserColormapOrError(&display, colormap,
	    X11_WASM_XREQ_ALLOC_COLOR, 0)) {
	return False;
    }
    if (color != NULL) {
	XColor screenColor;

	screenColor.pixel = ((unsigned long)(color->red >> 8) << 16)
		| ((unsigned long)(color->green >> 8) << 8)
		| (unsigned long)(color->blue >> 8);
	BrowserColorFromPixel(screenColor.pixel, &screenColor);
	BrowserRememberColor(colormap, &screenColor);
	color->pixel = screenColor.pixel;
	color->red = screenColor.red;
	color->green = screenColor.green;
	color->blue = screenColor.blue;
    }
    return True;
}

Status
XAllocNamedColor(
    Display *display,
    Colormap colormap,
    _Xconst char *name,
    XColor *screenDefReturn,
    XColor *exactDefReturn)
{
    XColor exactColor;
    XColor screenColor;

    if (!BrowserColormapOrError(&display, colormap,
	    X11_WASM_XREQ_ALLOC_NAMED_COLOR, 0)) {
	return False;
    }
    if (!BrowserParseColor(name, &exactColor)) {
	return False;
    }
    screenColor = exactColor;
    if (!XAllocColor(display, colormap, &screenColor)) {
	return False;
    }
    if (screenDefReturn != NULL) *screenDefReturn = screenColor;
    if (exactDefReturn != NULL) *exactDefReturn = exactColor;
    return True;
}

Status
XAllocColorCells(
    Display *display,
    Colormap colormap,
    Bool contig,
    unsigned long *planeMasksReturn,
    unsigned int nplanes,
    unsigned long *pixelsReturn,
    unsigned int npixels)
{
    unsigned int i;
    unsigned long planeMaskUnion = 0;

    if (!BrowserColormapOrError(&display, colormap,
	    X11_WASM_XREQ_ALLOC_COLOR_CELLS, 0)) {
	return False;
    }
    if (!BrowserValidateBool(&display, contig, X11_WASM_XREQ_ALLOC_COLOR_CELLS)
	    || !BrowserValueOrError(&display, (long)nplanes,
	    nplanes <= (unsigned int)INT_MAX,
	    X11_WASM_XREQ_ALLOC_COLOR_CELLS)
	    || !BrowserValueOrError(&display, (long)npixels,
		    (npixels > 0U) && (npixels <= (unsigned int)INT_MAX),
		    X11_WASM_XREQ_ALLOC_COLOR_CELLS)
	    || !BrowserValidateCountedList(&display, planeMasksReturn,
		    (int)nplanes, X11_WASM_XREQ_ALLOC_COLOR_CELLS)
	    || !BrowserValidateCountedList(&display, pixelsReturn,
		    (int)npixels, X11_WASM_XREQ_ALLOC_COLOR_CELLS)) {
	return False;
    }
    if (!BrowserColorCellCombinationCount(nplanes, NULL)) {
	return False;
    }
    for (i = 0; i < nplanes; i++) {
	planeMasksReturn[i] = (i < (unsigned int)(sizeof(unsigned long)
		* CHAR_BIT)) ? (1UL << i) : 0UL;
	planeMaskUnion |= planeMasksReturn[i];
    }
    if (contig && !BrowserMaskHasContiguousBits(planeMaskUnion)) {
	return False;
    }
    for (i = 0; i < npixels; i++) {
	if (!BrowserReserveColorCellBlock(colormap, planeMasksReturn, nplanes,
		planeMaskUnion, &pixelsReturn[i])) {
	    return False;
	}
    }
    return True;
}

Status
XAllocColorPlanes(
    Display *display,
    Colormap colormap,
    Bool contig,
    unsigned long *pixelsReturn,
    int ncolors,
    int nreds,
    int ngreens,
    int nblues,
    unsigned long *rmaskReturn,
    unsigned long *gmaskReturn,
    unsigned long *bmaskReturn)
{
    int i;
    unsigned long planeMasks[sizeof(unsigned long) * CHAR_BIT];
    unsigned int totalPlaneCount = 0;
    unsigned long redMask = 0;
    unsigned long greenMask = 0;
    unsigned long blueMask = 0;
    unsigned long planeMaskUnion;

    if (!BrowserColormapOrError(&display, colormap,
	    X11_WASM_XREQ_ALLOC_COLOR_PLANES, 0)) {
	return False;
    }
    if (!BrowserValidateBool(&display, contig, X11_WASM_XREQ_ALLOC_COLOR_PLANES)
	    || !BrowserValidateCountedList(&display, pixelsReturn, ncolors,
	    X11_WASM_XREQ_ALLOC_COLOR_PLANES)
	    || !BrowserValueOrError(&display, ncolors, ncolors > 0,
		    X11_WASM_XREQ_ALLOC_COLOR_PLANES)
	    || !BrowserValueOrError(&display, nreds,
		    (nreds >= 0) && (nreds <= (int)BROWSER_COLOR_CHANNEL_BITS),
		    X11_WASM_XREQ_ALLOC_COLOR_PLANES)
	    || !BrowserValueOrError(&display, ngreens,
		    (ngreens >= 0)
		    && (ngreens <= (int)BROWSER_COLOR_CHANNEL_BITS),
		    X11_WASM_XREQ_ALLOC_COLOR_PLANES)
	    || !BrowserValueOrError(&display, nblues,
		    (nblues >= 0)
		    && (nblues <= (int)BROWSER_COLOR_CHANNEL_BITS),
		    X11_WASM_XREQ_ALLOC_COLOR_PLANES)
	    || !BrowserValueOrError(&display, 0,
		    (rmaskReturn != NULL) && (gmaskReturn != NULL)
		    && (bmaskReturn != NULL),
		    X11_WASM_XREQ_ALLOC_COLOR_PLANES)) {
	return False;
    }
    if (!BrowserAppendColorPlaneMasks(planeMasks,
	    (unsigned int)(sizeof(planeMasks) / sizeof(planeMasks[0])),
	    nreds, BROWSER_COLOR_RED_SHIFT, &totalPlaneCount, &redMask)
	    || !BrowserAppendColorPlaneMasks(planeMasks,
		    (unsigned int)(sizeof(planeMasks) / sizeof(planeMasks[0])),
		    ngreens, BROWSER_COLOR_GREEN_SHIFT, &totalPlaneCount,
		    &greenMask)
	    || !BrowserAppendColorPlaneMasks(planeMasks,
		    (unsigned int)(sizeof(planeMasks) / sizeof(planeMasks[0])),
		    nblues, BROWSER_COLOR_BLUE_SHIFT, &totalPlaneCount,
		    &blueMask)
	    || !BrowserColorCellCombinationCount(totalPlaneCount, NULL)) {
	return False;
    }
    if (contig && (!BrowserMaskHasContiguousBits(redMask)
	    || !BrowserMaskHasContiguousBits(greenMask)
	    || !BrowserMaskHasContiguousBits(blueMask))) {
	return False;
    }
    *rmaskReturn = redMask;
    *gmaskReturn = greenMask;
    *bmaskReturn = blueMask;
    planeMaskUnion = redMask | greenMask | blueMask;
    for (i = 0; i < ncolors; i++) {
	if (!BrowserReserveColorCellBlock(colormap, planeMasks,
		totalPlaneCount, planeMaskUnion, &pixelsReturn[i])) {
	    return False;
	}
    }
    return True;
}

Status
XLookupColor(
    Display *display,
    Colormap colormap,
    _Xconst char *name,
    XColor *exactDefReturn,
    XColor *screenDefReturn)
{
    XColor color;

    if (!BrowserColormapOrError(&display, colormap,
	    X11_WASM_XREQ_LOOKUP_COLOR, 0)) {
	return False;
    }
    if (!BrowserParseColor(name, &color)) {
	return False;
    }
    if (exactDefReturn != NULL) {
	*exactDefReturn = color;
    }
    if (screenDefReturn != NULL) {
	*screenDefReturn = color;
	BrowserColorFromPixel(color.pixel, screenDefReturn);
    }
    return True;
}

Status
XParseColor(
    Display *display,
    Colormap colormap,
    _Xconst char *spec,
    XColor *color)
{
    if (!BrowserColormapOrError(&display, colormap,
	    X11_WASM_XREQ_LOOKUP_COLOR, 0)) {
	return False;
    }
    return BrowserParseColor(spec, color) ? True : False;
}

int
XQueryColor(
    Display *display,
    Colormap colormap,
    XColor *color)
{
    return XQueryColors(display, colormap, color, (color != NULL) ? 1 : 0);
}

int
XQueryColors(
    Display *display,
    Colormap colormap,
    XColor *defs,
    int ncolors)
{
    unsigned long pixelMask;
    int i;

    if (!BrowserColormapOrError(&display, colormap,
	    X11_WASM_XREQ_QUERY_COLORS, 0)) {
	return Success;
    }
    if (!BrowserValidateCountedList(&display, defs, ncolors,
	    X11_WASM_XREQ_QUERY_COLORS)) {
	return Success;
    }
    pixelMask = BrowserDepthPlaneMask(DefaultDepth(display, DefaultScreen(display)));
    for (i = 0; i < ncolors; i++) {
	if (!BrowserValueOrError(&display, (long)defs[i].pixel,
		(defs[i].pixel & ~pixelMask) == 0, X11_WASM_XREQ_QUERY_COLORS)) {
	    return Success;
	}
    }
    for (i = 0; i < ncolors; i++) {
	if (!BrowserLookupColorEntry(colormap, defs[i].pixel, &defs[i])) {
	    BrowserColorFromPixel(defs[i].pixel, &defs[i]);
	}
	defs[i].flags = DoRed | DoGreen | DoBlue;
    }
    return Success;
}

int
XStoreColor(
    Display *display,
    Colormap colormap,
    XColor *color)
{
    return XStoreColors(display, colormap, color, (color != NULL) ? 1 : 0);
}

int
XStoreColors(
    Display *display,
    Colormap colormap,
    XColor *defs,
    int ncolors)
{
    int i;

    if (!BrowserColormapOrError(&display, colormap,
	    X11_WASM_XREQ_STORE_COLORS, 0)) {
	return Success;
    }
    if (!BrowserValidateCountedList(&display, defs, ncolors,
	    X11_WASM_XREQ_STORE_COLORS)) {
	return Success;
    }
    for (i = 0; i < ncolors; i++) {
	if (!BrowserValidateColorFlags(&display, defs[i].flags,
		X11_WASM_XREQ_STORE_COLORS)) {
	    return Success;
	}
    }
    for (i = 0; i < ncolors; i++) {
	BrowserStoreColorDefinition(colormap, &defs[i]);
    }
    return Success;
}

int
XStoreNamedColor(
    Display *display,
    Colormap colormap,
    _Xconst char *name,
    unsigned long pixel,
    int flags)
{
    XColor color;

    if (!BrowserColormapOrError(&display, colormap,
	    X11_WASM_XREQ_STORE_NAMED_COLOR, 0)) {
	return Success;
    }
    if (!BrowserValidateColorFlags(&display, flags,
	    X11_WASM_XREQ_STORE_NAMED_COLOR)) {
	return Success;
    }
    if (!BrowserParseColor(name, &color)) {
	(void)BrowserReportXError(display, BadName, (XID)colormap,
		X11_WASM_XREQ_STORE_NAMED_COLOR, 0);
	return Success;
    }
    color.pixel = pixel;
    color.flags = (unsigned char)(flags & (DoRed | DoGreen | DoBlue));
    BrowserStoreColorDefinition(colormap, &color);
    return Success;
}

Visual *
BrowserFindVisual(Screen *screen, VisualID id, int *depthReturn)
{
    for (int i = 0; i < screen->ndepths; i++) {
        Depth *depth = &screen->depths[i];
        for (int j = 0; j < depth->nvisuals; j++) {
            if (depth->visuals[j].visualid == id) {
                if (depthReturn) *depthReturn = depth->depth;
                return &depth->visuals[j];
            }
        }
    }
    return NULL;
}

void
BrowserFillVisualInfo(
    XVisualInfo *infoPtr,
    Visual *visualPtr,
    int screen,
    int depth)
{
    memset(infoPtr, 0, sizeof(*infoPtr));
    infoPtr->visual = visualPtr;
    infoPtr->visualid = (visualPtr != NULL) ? visualPtr->visualid : 0;
    infoPtr->screen = screen;
    infoPtr->depth = depth;
    if (visualPtr != NULL) {
	infoPtr->c_class = visualPtr->c_class;
	infoPtr->red_mask = visualPtr->red_mask;
	infoPtr->green_mask = visualPtr->green_mask;
	infoPtr->blue_mask = visualPtr->blue_mask;
	infoPtr->colormap_size = visualPtr->map_entries;
	infoPtr->bits_per_rgb = visualPtr->bits_per_rgb;
    }
}

int
BrowserVisualInfoMatches(
    const XVisualInfo *infoPtr,
    long mask,
    const XVisualInfo *templatePtr)
{
    if (mask == VisualNoMask) {
	return 1;
    }
    if (templatePtr == NULL) {
	return 0;
    }
    if (((mask & VisualIDMask) && (templatePtr->visualid != infoPtr->visualid))
	    || ((mask & VisualScreenMask)
	    && (templatePtr->screen != infoPtr->screen))
	    || ((mask & VisualDepthMask)
	    && (templatePtr->depth != infoPtr->depth))
	    || ((mask & VisualClassMask)
	    && (templatePtr->c_class != infoPtr->c_class))
	    || ((mask & VisualRedMaskMask)
	    && (templatePtr->red_mask != infoPtr->red_mask))
	    || ((mask & VisualGreenMaskMask)
	    && (templatePtr->green_mask != infoPtr->green_mask))
	    || ((mask & VisualBlueMaskMask)
	    && (templatePtr->blue_mask != infoPtr->blue_mask))
	    || ((mask & VisualColormapSizeMask)
	    && (templatePtr->colormap_size != infoPtr->colormap_size))
	    || ((mask & VisualBitsPerRGBMask)
	    && (templatePtr->bits_per_rgb != infoPtr->bits_per_rgb))) {
	return 0;
    }
    return 1;
}

int
BrowserCollectVisualInfos(
    Display *display,
    long mask,
    const XVisualInfo *templatePtr,
    XVisualInfo *infoList)
{
    XVisualInfo info;
    int count = 0;
    int screenCount = ScreenCount(display);
    int screenIndex;
    int depthIndex;
    int visualIndex;

    for (screenIndex = 0; screenIndex < screenCount; screenIndex++) {
	Screen *screenPtr = ScreenOfDisplay(display, screenIndex);

	if ((screenPtr == NULL) || (screenPtr->depths == NULL)) {
	    continue;
	}
	for (depthIndex = 0; depthIndex < screenPtr->ndepths; depthIndex++) {
	    Depth *depthPtr = &screenPtr->depths[depthIndex];

	    if (depthPtr->visuals == NULL) {
		continue;
	    }
	    for (visualIndex = 0; visualIndex < depthPtr->nvisuals;
		    visualIndex++) {
		BrowserFillVisualInfo(&info, &depthPtr->visuals[visualIndex],
			screenIndex, depthPtr->depth);
		if (BrowserVisualInfoMatches(&info, mask, templatePtr)) {
		    if (infoList != NULL) {
			infoList[count] = info;
		    }
		    count++;
		}
	    }
	}
    }
    return count;
}

XPixmapFormatValues *
XListPixmapFormats(
    Display *display,
    int *countReturn)
{
    XPixmapFormatValues *formatList;
    int count;
    int i;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (countReturn != NULL) {
	*countReturn = 0;
    }
    count = display->nformats;
    if ((count <= 0) || (display->pixmap_format == NULL)) {
	return NULL;
    }

    formatList = (XPixmapFormatValues *)ckalloc(
	    sizeof(XPixmapFormatValues) * (size_t)count);
    for (i = 0; i < count; i++) {
	formatList[i].depth = display->pixmap_format[i].depth;
	formatList[i].bits_per_pixel = display->pixmap_format[i].bits_per_pixel;
	formatList[i].scanline_pad = display->pixmap_format[i].scanline_pad;
    }
    if (countReturn != NULL) {
	*countReturn = count;
    }
    return formatList;
}

int *
XListDepths(
    Display *display,
    int screenNumber,
    int *countReturn)
{
    Screen *screenPtr;
    int *depthList;
    int count;
    int i;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if ((screenNumber < 0) || (screenNumber >= ScreenCount(display))) {
	return NULL;
    }
    screenPtr = ScreenOfDisplay(display, screenNumber);
    if ((screenPtr == NULL) || (screenPtr->ndepths <= 0)
	    || (screenPtr->depths == NULL)) {
	return NULL;
    }

    count = screenPtr->ndepths;
    depthList = (int *)ckalloc(sizeof(int) * (size_t)count);
    if (depthList == NULL) {
	return NULL;
    }
    for (i = 0; i < count; i++) {
	depthList[i] = screenPtr->depths[i].depth;
    }
    if (countReturn != NULL) {
	*countReturn = count;
    }
    return depthList;
}

XVisualInfo *
XGetVisualInfo(
    Display *display,
    long mask,
    XVisualInfo *templatePtr,
    int *nitemsReturn)
{
    XVisualInfo *infoPtr;
    int count = 0;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    if (nitemsReturn != NULL) {
	*nitemsReturn = 0;
    }

    if ((mask != VisualNoMask) && (templatePtr == NULL)) {
	return NULL;
    }
    count = BrowserCollectVisualInfos(display, mask, templatePtr, NULL);
    if (count == 0) {
	return NULL;
    }
    infoPtr = (XVisualInfo *)ckalloc(sizeof(XVisualInfo) * (size_t)count);
    count = BrowserCollectVisualInfos(display, mask, templatePtr, infoPtr);

    if (nitemsReturn != NULL) {
	*nitemsReturn = count;
    }
    return infoPtr;
}

Status
XMatchVisualInfo(
    Display *display,
    int screen,
    int depth,
    int cClass,
    XVisualInfo *vinfoReturn)
{
    XVisualInfo templateInfo;
    XVisualInfo *infoPtr;
    int count = 0;

    if (vinfoReturn == NULL) {
	return False;
    }
    memset(&templateInfo, 0, sizeof(templateInfo));
    templateInfo.screen = screen;
    templateInfo.depth = depth;
    templateInfo.c_class = cClass;
    infoPtr = XGetVisualInfo(display, VisualScreenMask | VisualDepthMask
	    | VisualClassMask, &templateInfo, &count);
    if ((infoPtr == NULL) || (count <= 0)) {
	return False;
    }
    *vinfoReturn = infoPtr[0];
    XFree(infoPtr);
    return True;
}

VisualID
XVisualIDFromVisual(
    Visual *visual)
{
    return (visual != NULL) ? visual->visualid : 0;
}

Atom
XInternAtom(
    Display *display,
    _Xconst char *name,
    Bool onlyIfExists)
{
    return BrowserInternAtomBytes(display, name, name ? strlen(name) : 0, onlyIfExists);
}

/* name has a trailing NUL for Xlib callers and can contain embedded NULs. */
Atom
BrowserInternAtomBytes(Display *display, const char *name, size_t length, Bool onlyIfExists)
{
    X11WasmAtomName *atomPtr;
    Atom predefined;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    if (!BrowserValidateBool(&display, onlyIfExists,
	    X11_WASM_XREQ_INTERN_ATOM)) {
	return None;
    }
    if (name == NULL) {
	return None;
    }
    predefined = strlen(name) == length ? BrowserPredefinedAtom(name) : None;
    if (predefined != None) {
	return predefined;
    }
    for (atomPtr = x11wasm_atomList; atomPtr != NULL; atomPtr = atomPtr->nextPtr) {
	if (atomPtr->length == length && memcmp(atomPtr->name, name, length) == 0) {
	    return atomPtr->atom;
	}
    }
    if (onlyIfExists) {
	return None;
    }
    atomPtr = (X11WasmAtomName *)ckalloc(sizeof(X11WasmAtomName));
    atomPtr->atom = ++x11wasm_nextAtom;
    atomPtr->length = length;
    atomPtr->name = ckalloc(length + 1);
    memcpy(atomPtr->name, name, length);
    atomPtr->nextPtr = x11wasm_atomList;
    x11wasm_atomList = atomPtr;
    return atomPtr->atom;
}

Status
XInternAtoms(
    Display *display,
    char **names,
    int count,
    Bool onlyIfExists,
    Atom *atomsReturn)
{
    int i;
    Status status = True;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    if (!BrowserValidateBool(&display, onlyIfExists,
	    X11_WASM_XREQ_INTERN_ATOM)) {
	return False;
    }
    if (!BrowserValueOrError(&display, count, count >= 0,
	    X11_WASM_XREQ_INTERN_ATOM)) {
	return False;
    }
    if (count == 0) {
	return True;
    }
    if ((names == NULL) || (atomsReturn == NULL)) {
	return False;
    }
    for (i = 0; i < count; i++) {
	atomsReturn[i] = None;
    }
    for (i = 0; i < count; i++) {
	if (names[i] == NULL) {
	    status = False;
	    continue;
	}
	atomsReturn[i] = XInternAtom(display, names[i], onlyIfExists);
	if (atomsReturn[i] == None) {
	    status = False;
	}
    }
    return status;
}

char *
XGetAtomName(
    Display *display,
    Atom atom)
{
    size_t length;
    const char *source = BrowserAtomNameBytes(display, atom, &length);
    if (!source) return NULL;
    char *copy = ckalloc(length + 1);
    memcpy(copy, source, length + 1);
    return copy;
}

const char *
BrowserAtomNameBytes(Display *display, Atom atom, size_t *length)
{
    X11WasmAtomName *atomPtr;
    const char *predefined;

    predefined = BrowserPredefinedAtomName(atom);
    if (predefined != NULL) {
	*length = strlen(predefined);
        return predefined;
    }
    for (atomPtr = x11wasm_atomList; atomPtr != NULL; atomPtr = atomPtr->nextPtr) {
	if (atomPtr->atom == atom) {
	    *length = atomPtr->length;
            return atomPtr->name;
	}
    }
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    (void)BrowserReportXError(display, BadAtom, (XID)atom,
	    X11_WASM_XREQ_GET_ATOM_NAME, 0);
    return NULL;
}

Status
XGetAtomNames(
    Display *display,
    Atom *atoms,
    int count,
    char **namesReturn)
{
    int i;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    if (!BrowserValueOrError(&display, count, count >= 0,
	    X11_WASM_XREQ_GET_ATOM_NAME)) {
	return False;
    }
    if (count == 0) {
	return True;
    }
    if ((atoms == NULL) || (namesReturn == NULL)) {
	return False;
    }
    for (i = 0; i < count; i++) {
	namesReturn[i] = NULL;
    }
    for (i = 0; i < count; i++) {
	namesReturn[i] = XGetAtomName(display, atoms[i]);
	if (namesReturn[i] == NULL) {
	    int j;

	    for (j = 0; j < i; j++) {
		if (namesReturn[j] != NULL) {
		    XFree(namesReturn[j]);
		    namesReturn[j] = NULL;
		}
	    }
	    return False;
	}
    }
    return True;
}

static char *
BrowserFontXLFDForFamily(
    const char *family,
    int pixelSize)
{
    char buffer[256];

    if ((family == NULL) || (family[0] == '\0')) {
	family = "fixed";
    }
    if (pixelSize <= 0) {
	pixelSize = 14;
    }
    snprintf(buffer, sizeof(buffer),
	    "-browser-%.80s-medium-r-normal--%d-0-0-0-p-0-iso8859-1",
	    family, pixelSize);
    return BrowserDupString(buffer);
}

/* Store the Canvas style with the client font information so its metrics
 * remain usable after a GC changes fonts or the original font XID is closed. */
typedef struct {
    XExtData extension;
    int pixels;
    char family[];
} BrowserCanvasFont;

static int
FreeCanvasFontData(XExtData *extension)
{
    /* The family is stored in the extension node itself. */
    (void)extension;
    return 0;
}

static const BrowserCanvasFont *
CanvasFontInfo(const XFontStruct *font)
{
    for (XExtData *ext = font ? font->ext_data : NULL; ext; ext = ext->next) {
        if (ext->free_private == FreeCanvasFontData) return (const BrowserCanvasFont *)ext;
    }
    return NULL;
}

static int
BrowserCanvasTextWidth(int pixels, const char *family, int fallbackCharWidth,
        const char *utf8, int length)
{
    if (!utf8 || length <= 0) return 0;
    int measured = X11WasmJsMeasureText(pixels, family, utf8, length);
    if (measured >= 0) return measured;
    int width = fallbackCharWidth > 0 ? fallbackCharWidth : 8;
    return length > INT_MAX / width ? INT_MAX : length * width;
}

int
BrowserFontResourceTextWidth(X11WasmResource *resource, int fallbackCharWidth,
        const char *utf8, int length)
{
    int pixels = 14;
    const char *family = "sans-serif";
    if (resource && resource->type == X11_WASM_RESOURCE_FONT) {
        if (resource->fontPixelSize > 0) pixels = resource->fontPixelSize;
        if (resource->fontFamily) family = resource->fontFamily;
    }
    return BrowserCanvasTextWidth(pixels, family, fallbackCharWidth, utf8, length);
}

int
BrowserFontTextWidth(const XFontStruct *font, const char *utf8, int length)
{
    const BrowserCanvasFont *canvas = CanvasFontInfo(font);
    return BrowserCanvasTextWidth(canvas ? canvas->pixels : 14,
            canvas ? canvas->family : "sans-serif", BrowserFontCharWidth(font), utf8, length);
}

static XFontStruct *
BrowserAllocFontStruct(
    Display *display,
    Font fid,
    const char *fontName,
    const char *familyName,
    int pixelSize,
    int pointSize)
{
    XFontStruct *fontPtr = (XFontStruct *)ckalloc(sizeof(XFontStruct));
    XCharStruct *perCharPtr;
    int charWidth;
    int minWidth = 0;
    int maxWidth = 0;
    int ascent;
    int descent;
    int propIndex = 0;
    int i;

    BrowserFontMetricsForPixelSize(pixelSize, &charWidth, &ascent, &descent);
    memset(fontPtr, 0, sizeof(XFontStruct));
    size_t familyBytes = strlen(familyName) + 1;
    BrowserCanvasFont *canvas = ckalloc(sizeof(*canvas) + familyBytes);
    canvas->extension = (XExtData){ .number = -1, .free_private = FreeCanvasFontData };
    canvas->pixels = pixelSize;
    memcpy(canvas->family, familyName, familyBytes);
    fontPtr->ext_data = &canvas->extension;
    fontPtr->fid = fid;
    fontPtr->direction = FontLeftToRight;
    fontPtr->min_char_or_byte2 = 0;
    fontPtr->max_char_or_byte2 = 255;
    fontPtr->all_chars_exist = True;
    fontPtr->default_char = '?';
    perCharPtr = (XCharStruct *)ckalloc(sizeof(XCharStruct) * 256);
    memset(perCharPtr, 0, sizeof(XCharStruct) * 256);
    for (i = 0; i < 256; i++) {
	char utf8[2];
	int measured = 0;
	int width;

	if ((i >= 32) && (i < 127)) {
	    utf8[0] = (char)i;
	    utf8[1] = '\0';
	    measured = X11WasmJsMeasureText(pixelSize, familyName, utf8, 1);
	}
	width = (measured > 0) ? measured : charWidth;
	perCharPtr[i].width = BrowserClampShort(width);
	perCharPtr[i].rbearing = BrowserClampShort(width);
	perCharPtr[i].ascent = BrowserClampShort(ascent);
	perCharPtr[i].descent = BrowserClampShort(descent);
	if ((minWidth == 0) || (width < minWidth)) {
	    minWidth = width;
	}
	if (width > maxWidth) {
	    maxWidth = width;
	}
    }
    if (minWidth <= 0) {
	minWidth = charWidth;
    }
    if (maxWidth <= 0) {
	maxWidth = charWidth;
    }
    fontPtr->per_char = perCharPtr;
    fontPtr->min_bounds.width = BrowserClampShort(minWidth);
    fontPtr->max_bounds.width = BrowserClampShort(maxWidth);
    fontPtr->min_bounds.rbearing = BrowserClampShort(minWidth);
    fontPtr->max_bounds.rbearing = BrowserClampShort(maxWidth);
    fontPtr->min_bounds.ascent = BrowserClampShort(ascent);
    fontPtr->max_bounds.ascent = BrowserClampShort(ascent);
    fontPtr->min_bounds.descent = BrowserClampShort(descent);
    fontPtr->max_bounds.descent = BrowserClampShort(descent);
    fontPtr->ascent = ascent;
    fontPtr->descent = descent;
    fontPtr->n_properties = 10;
    fontPtr->properties = (XFontProp *)ckalloc(sizeof(XFontProp)
	    * (size_t)fontPtr->n_properties);
    BrowserSetFontProperty(fontPtr, &propIndex, XA_FONT,
	    XInternAtom(display, fontName, False));
    BrowserSetFontProperty(fontPtr, &propIndex, XA_FONT_NAME,
	    fontPtr->properties[0].card32);
    BrowserSetFontProperty(fontPtr, &propIndex, XA_FAMILY_NAME,
	    XInternAtom(display, familyName, False));
    BrowserSetFontProperty(fontPtr, &propIndex,
	    XInternAtom(display, "PIXEL_SIZE", False), (unsigned long)pixelSize);
    BrowserSetFontProperty(fontPtr, &propIndex, XA_POINT_SIZE,
	    (unsigned long)pointSize);
    BrowserSetFontProperty(fontPtr, &propIndex, XA_RESOLUTION, 96UL);
    BrowserSetFontProperty(fontPtr, &propIndex, XA_UNDERLINE_POSITION,
	    (unsigned long)BrowserFontUnderlinePosition(fontPtr));
    BrowserSetFontProperty(fontPtr, &propIndex, XA_UNDERLINE_THICKNESS,
	    (unsigned long)BrowserFontUnderlineThickness(fontPtr));
    BrowserSetFontProperty(fontPtr, &propIndex, XA_QUAD_WIDTH,
	    (unsigned long)charWidth);
    BrowserSetFontProperty(fontPtr, &propIndex, XA_CAP_HEIGHT,
	    (unsigned long)ascent);
    fontPtr->n_properties = propIndex;
    return fontPtr;
}

static void
BrowserFreeFontStruct(
    XFontStruct *fontPtr)
{
    XFreeFontInfo(NULL, fontPtr, 1);
}

static const char *const browserDefaultFontPath[] = {
    "/browser/fonts"
};

static char **
BrowserCopyStringList(
    const char *const *source,
    int count)
{
    char **copy;
    int i;

    if (count <= 0) {
	return NULL;
    }
    copy = (char **)ckalloc(sizeof(char *) * (size_t)(count + 1));
    for (i = 0; i < count; i++) {
	copy[i] = BrowserDupString((source[i] != NULL) ? source[i] : "");
    }
    copy[count] = NULL;
    return copy;
}

void
BrowserClearFontPath(void)
{
    int i;

    if (x11wasm_browserDisplay.fontPath != NULL) {
	for (i = 0; i < x11wasm_browserDisplay.fontPathCount; i++) {
	    if (x11wasm_browserDisplay.fontPath[i] != NULL) {
		ckfree(x11wasm_browserDisplay.fontPath[i]);
	    }
	}
	ckfree(x11wasm_browserDisplay.fontPath);
    }
    x11wasm_browserDisplay.fontPathSet = 0;
    x11wasm_browserDisplay.fontPathCount = 0;
    x11wasm_browserDisplay.fontPath = NULL;
}

static int
BrowserIsSystemFontDirectory(const char *path)
{
    if (!path) return 0;
    size_t len = strlen(browserDefaultFontPath[0]);
    return !strncmp(path, browserDefaultFontPath[0], len) &&
            path[len + strspn(path + len, "/")] == '\0';
}

static int
BrowserHasSystemFontPath(void)
{
    if (!x11wasm_browserDisplay.fontPathSet) return 1;
    for (int i = 0; i < x11wasm_browserDisplay.fontPathCount; ++i) {
        if (BrowserIsSystemFontDirectory(x11wasm_browserDisplay.fontPath[i]))
            return 1;
    }
    return 0;
}

static X11WasmResource *
BrowserOpenFont(Display *display, const char *name)
{
    if (!name || !*name) return NULL;
    X11WasmResource *font = X11WasmCreateResource(display, X11_WASM_RESOURCE_FONT);
    if (!font) return NULL;
    BrowserLoadBdfFont(display, name, font);
    if (!font->bdfMetrics && !BrowserHasSystemFontPath()) {
        X11WasmDeleteResource(font->id);
        return NULL;
    }
    font->fontFamily = BrowserFontFamilyFromName(name);
    font->fontPixelSize = BrowserFontPixelSize(name);
    font->fontPointSize = BrowserFontPointSize(name, font->fontPixelSize);
    return font;
}

Font
XLoadFont(Display *display, const char *name)
{
    X11WasmResource *font = BrowserOpenFont(display, name);
    if (font) return font->id;
    (void)BrowserReportXError(display, BadName, 0, X11_WASM_XREQ_OPEN_FONT, 0);
    return None;
}

XFontStruct *
XLoadQueryFont(
    Display *display,
    _Xconst char *name)
{
    X11WasmResource *resourcePtr = BrowserOpenFont(display, name);
    if (!resourcePtr) return NULL;
    Font font = resourcePtr->id;
    XFontStruct *fontPtr;

    if (resourcePtr->bdfMetrics) {
        fontPtr = BrowserCopyFontMetrics(resourcePtr->bdfMetrics, font);
    } else {
        char *fontName = BrowserFontXLFD(name, 0);
        char *family = BrowserFontFamilyFromName(fontName);
        int pixels = BrowserFontPixelSize(name);
        fontPtr = BrowserAllocFontStruct(display, font, fontName, family,
                pixels, BrowserFontPointSize(name, pixels));
        ckfree(family);
        ckfree(fontName);
    }
    return fontPtr;
}

XFontStruct *
XQueryFont(
    Display *display,
    XID fontId)
{
    XID fid;
    X11WasmResource *resourcePtr = BrowserFontableResourceOrError(&display,
	    fontId, 0, &fid);
    const char *familyName = "fixed";
    int pixelSize = 14;
    int pointSize = 0;
    char *fontName;
    XFontStruct *fontPtr;

    if (fid == None) {
	return NULL;
    }
    if (resourcePtr && resourcePtr->bdfMetrics)
        return BrowserCopyFontMetrics(resourcePtr->bdfMetrics, fid);
    if (resourcePtr != NULL) {
	if (resourcePtr->fontFamily != NULL) {
	    familyName = resourcePtr->fontFamily;
	}
	if (resourcePtr->fontPixelSize > 0) {
	    pixelSize = resourcePtr->fontPixelSize;
	}
	if (resourcePtr->fontPointSize > 0) {
	    pointSize = resourcePtr->fontPointSize;
	}
    }
    fontName = BrowserFontXLFDForFamily(familyName, pixelSize);
    if (pointSize <= 0) {
	pointSize = BrowserFontPointSize(fontName, pixelSize);
    }
    fontPtr = BrowserAllocFontStruct(display, fid, fontName, familyName,
	    pixelSize, pointSize);
    ckfree(fontName);
    return fontPtr;
}

int
XFreeFont(
    Display *display,
    XFontStruct *font)
{
    if (font) {
        XUnloadFont(display, font->fid);
        BrowserFreeFontStruct(font);
    }
    return Success;
}

int
XUnloadFont(
    Display *display,
    Font font)
{
    X11WasmResource *resource = BrowserFontResourceOrError(&display, font, X11_WASM_XREQ_CLOSE_FONT);
    if (resource) BrowserFreeReferencedResource(resource);
    return Success;
}

char **
XListFonts(
    Display *display,
    _Xconst char *pattern,
    int maxnames,
    int *actualCountReturn)
{
    char **names;
    const char *familyPattern = NULL;
    size_t familyPatternLength = 0;
    int familyPatternHasWildcards = 0;
    int familyPatternIsWildcard = 1;
    int fullXLFDPattern = 0;
    int fallbackCount = 0;
    int count = 0;
    int i;

    (void)display;
    if (actualCountReturn != NULL) {
	*actualCountReturn = 0;
    }
    if (maxnames <= 0) {
	return NULL;
    }

    if ((pattern == NULL) || (pattern[0] == '\0')) {
	pattern = "*";
    }
    fullXLFDPattern = (pattern[0] == '-');
    if (!fullXLFDPattern) {
	familyPattern = pattern;
	familyPatternLength = strlen(pattern);
	familyPatternHasWildcards = BrowserFontPatternHasWildcards(
		familyPattern, familyPatternLength);
	familyPatternIsWildcard = BrowserFontPatternIsWildcard(
		familyPattern, familyPatternLength);
    }

    int systemFonts = BrowserHasSystemFontPath();
    while (systemFonts && x11wasm_browserFontFallbackFamilies[fallbackCount] != NULL) {
	fallbackCount++;
    }
    names = (char **)ckalloc(sizeof(char *) * (size_t)(maxnames + 1));

    count = BrowserFindBdfFonts(display, pattern, names, maxnames, NULL);
    if (fullXLFDPattern) {
	size_t patternLength = strlen(pattern);

	for (i = 0; (i < fallbackCount) && (count < maxnames); i++) {
	    char *candidate = BrowserFontXLFD(x11wasm_browserFontFallbackFamilies[i], 1);

	    if (BrowserFontPatternMatches(pattern, patternLength, candidate)) {
		names[count++] = candidate;
	    } else {
		ckfree(candidate);
	    }
	}
    } else if (familyPatternIsWildcard) {
	for (i = 0; (i < fallbackCount) && (count < maxnames); i++) {
	    names[count++] = BrowserFontXLFD(
		    x11wasm_browserFontFallbackFamilies[i], 1);
	}
    } else {
	for (i = 0; (i < fallbackCount) && (count < maxnames); i++) {
	    if (BrowserFontPatternMatches(familyPattern, familyPatternLength,
		    x11wasm_browserFontFallbackFamilies[i])) {
		names[count++] = BrowserFontXLFD(
			x11wasm_browserFontFallbackFamilies[i], 1);
	    }
	}
	if (systemFonts && (count == 0) && !familyPatternHasWildcards) {
	    names[count++] = BrowserFontXLFD(pattern, 1);
	}
    }

    names[count] = NULL;
    if (actualCountReturn != NULL) {
	*actualCountReturn = count;
    }
    if (count == 0) {
	ckfree(names);
	return NULL;
    }
    return names;
}

char **
XListFontsWithInfo(
    Display *display,
    _Xconst char *pattern,
    int maxnames,
    int *actualCountReturn,
    XFontStruct **infoReturn)
{
    char **names;
    XFontStruct *fontInfo;
    int count = 0;
    int i;

    if (actualCountReturn != NULL) {
	*actualCountReturn = 0;
    }
    if (infoReturn != NULL) {
	*infoReturn = NULL;
    }

    names = XListFonts(display, pattern, maxnames, &count);
    if (actualCountReturn != NULL) {
	*actualCountReturn = count;
    }
    if ((names == NULL) || (count <= 0) || (infoReturn == NULL)) {
	return names;
    }

    fontInfo = (XFontStruct *)ckalloc(sizeof(XFontStruct) * (size_t)count);
    memset(fontInfo, 0, sizeof(XFontStruct) * (size_t)count);
    for (i = 0; i < count; i++) {
        XFontStruct *metrics = NULL;
        if (!BrowserFindBdfFonts(display, names[i], NULL, 1, &metrics)) {
            char *family = BrowserFontFamilyFromName(names[i]);
            int pixels = BrowserFontPixelSize(names[i]);
            metrics = BrowserAllocFontStruct(display, None, names[i], family,
                    pixels, BrowserFontPointSize(names[i], pixels));
            ckfree(family);
        }
        fontInfo[i] = *metrics;
        ckfree(metrics->per_char);
        fontInfo[i].per_char = NULL;
        ckfree(metrics);
    }
    *infoReturn = fontInfo;
    return names;
}

int
XFreeFontNames(
    char **list)
{
    int i;

    if (list != NULL) {
	for (i = 0; list[i] != NULL; i++) {
	    ckfree(list[i]);
	}
	ckfree(list);
    }
    return Success;
}

int
XFreeFontInfo(
    char **names,
    XFontStruct *freeInfo,
    int actualCount)
{
    int i;

    if (names != NULL) {
	XFreeFontNames(names);
    }
    if (freeInfo != NULL) {
	if (actualCount > 0) {
	    for (i = 0; i < actualCount; i++) {
                XExtData *ext = freeInfo[i].ext_data;
                while (ext) {
                    XExtData *next = ext->next;
                    if (ext->free_private) ext->free_private(ext);
                    else ckfree(ext->private_data);
                    ckfree(ext);
                    ext = next;
                }
		if (freeInfo[i].properties != NULL) {
		    ckfree(freeInfo[i].properties);
		}
		if (freeInfo[i].per_char != NULL) {
		    ckfree(freeInfo[i].per_char);
		}
	    }
	}
	ckfree(freeInfo);
    }
    return Success;
}

char **
XGetFontPath(
    Display *display,
    int *npathsReturn)
{
    char **path;
    int count;

    (void)display;
    if (x11wasm_browserDisplay.fontPathSet) {
	count = x11wasm_browserDisplay.fontPathCount;
	path = BrowserCopyStringList((const char *const *)x11wasm_browserDisplay.fontPath,
		count);
    } else {
	count = (int)(sizeof(browserDefaultFontPath)
		/ sizeof(browserDefaultFontPath[0]));
	path = BrowserCopyStringList(browserDefaultFontPath, count);
    }
    if (npathsReturn != NULL) {
	*npathsReturn = count;
    }
    return path;
}

int
XSetFontPath(
    Display *display,
    char **directories,
    int ndirs)
{
    char **newPath = NULL;
    int i;

    if (!BrowserValueOrError(&display, ndirs, ndirs >= 0,
	    X11_WASM_XREQ_SET_FONT_PATH)) {
	return Success;
    }
    if ((ndirs > 0) && (directories == NULL)) {
	(void)BrowserValueOrError(&display, 0, 0,
		X11_WASM_XREQ_SET_FONT_PATH);
	return Success;
    }
    for (i = 0; i < ndirs; i++) {
	struct stat info;
        if (!directories[i] || (!BrowserIsSystemFontDirectory(directories[i]) &&
                (stat(directories[i], &info) != 0 || !S_ISDIR(info.st_mode)))) {
	    (void)BrowserValueOrError(&display, i, 0,
		    X11_WASM_XREQ_SET_FONT_PATH);
	    return Success;
	}
    }
    if (ndirs == 0) {
	BrowserClearFontPath();
	return Success;
    }
    newPath = BrowserCopyStringList((const char *const *)directories, ndirs);
    BrowserClearFontPath();
    x11wasm_browserDisplay.fontPathSet = 1;
    x11wasm_browserDisplay.fontPathCount = ndirs;
    x11wasm_browserDisplay.fontPath = newPath;
    return Success;
}

int
XFreeFontPath(
    char **list)
{
    return XFreeFontNames(list);
}

Bool
XGetFontProperty(
    XFontStruct *font,
    Atom atom,
    unsigned long *valueReturn)
{
    int i;

    if ((font == NULL) || (valueReturn == NULL)) {
	return False;
    }
    for (i = 0; i < font->n_properties; i++) {
	if (font->properties[i].name == atom) {
	    *valueReturn = font->properties[i].card32;
	    return True;
	}
    }
    return False;
}

int
X11WasmTextRunWidths(
    XFontStruct *font,
    const char *source,
    int numBytes,
    int *widths)
{
    const BrowserCanvasFont *canvas = CanvasFontInfo(font);
    if (!canvas || !source || numBytes < 0 || !widths) return -1;
    return X11WasmJsTextRunWidths(canvas->pixels, canvas->family, source, numBytes, widths);
}

/* A browser font is shaped using Canvas. Xlib callers may also supply their
 * own XFontStruct, whose character table is authoritative without a server. */
static const XCharStruct *
BrowserCharMetrics(const XFontStruct *font, unsigned code)
{
    unsigned row = font->max_byte1 ? code >> 8 : 0;
    unsigned col = font->max_byte1 ? code & 255 : code;
    if (row < font->min_byte1 || row > font->max_byte1 ||
            col < font->min_char_or_byte2 || col > font->max_char_or_byte2)
        return NULL;
    if (!font->per_char) return &font->min_bounds;
    unsigned cols = font->max_char_or_byte2 - font->min_char_or_byte2 + 1;
    const XCharStruct *c = font->per_char + (row - font->min_byte1) * cols +
            (col - font->min_char_or_byte2);
    if (!c->width && !c->ascent && !c->descent && !c->lbearing && !c->rbearing)
        return NULL;
    return c;
}

static int
BrowserMetricInt(int64_t value)
{
    if (value > INT_MAX) return INT_MAX;
    if (value < INT_MIN) return INT_MIN;
    return (int)value;
}

static int
BrowserMeasureCoreText(const XFontStruct *font, const char *bytes, const XChar2b *wide,
        int count, int *direction, int *ascent, int *descent, XCharStruct *overall)
{
    int64_t advance = 0, left = 0, right = 0;
    XCharStruct result = {0};
    const XCharStruct *fallback = BrowserCharMetrics(font, font->default_char);
    int haveGlyph = 0;
    for (int i = 0; (bytes || wide) && i < count; ++i) {
        unsigned code = wide ? ((unsigned)wide[i].byte1 << 8) | wide[i].byte2 :
                (unsigned char)bytes[i];
        const XCharStruct *glyph = BrowserCharMetrics(font, code);
        if (!glyph) glyph = fallback;
        if (!glyph) continue;
        if (!haveGlyph || advance + glyph->lbearing < left) left = advance + glyph->lbearing;
        if (!haveGlyph || advance + glyph->rbearing > right) right = advance + glyph->rbearing;
        if (!haveGlyph || glyph->ascent > result.ascent) result.ascent = glyph->ascent;
        if (!haveGlyph || glyph->descent > result.descent) result.descent = glyph->descent;
        advance += glyph->width;
        haveGlyph = 1;
    }
    if (direction) *direction = font->direction;
    if (ascent) *ascent = font->ascent;
    if (descent) *descent = font->descent;
    if (overall) {
        result.width = BrowserClampShort(BrowserMetricInt(advance));
        result.lbearing = BrowserClampShort(BrowserMetricInt(left));
        result.rbearing = BrowserClampShort(BrowserMetricInt(right));
        *overall = result;
    }
    return BrowserMetricInt(advance);
}

int
XTextWidth(
    XFontStruct *font,
    _Xconst char *string,
    int count)
{
    char *utf8;
    int utf8Length;
    int width;

    if (font && !CanvasFontInfo(font))
        return BrowserMeasureCoreText(font, string, NULL, count, NULL, NULL, NULL, NULL);
    utf8 = BrowserUtf8FromLatin1OrUnicodeEscapes(string, count, &utf8Length);
    if (utf8 == NULL) {
	return 0;
    }
    width = BrowserFontTextWidth(font, utf8, utf8Length);
    ckfree(utf8);
    return width;
}

int
XTextWidth16(
    XFontStruct *font,
    _Xconst XChar2b *string,
    int count)
{
    char *utf8;
    int length;
    int width;

    if (font && !CanvasFontInfo(font))
        return BrowserMeasureCoreText(font, NULL, string, count, NULL, NULL, NULL, NULL);
    utf8 = BrowserUtf8FromXChar2bString(string, count, &length);
    if (utf8 == NULL) {
	return 0;
    }
    width = BrowserFontTextWidth(font, utf8, length);
    ckfree(utf8);
    return width;
}

static void
BrowserSetTextExtents(
    int width,
    int ascent,
    int descent,
    int *directionReturn,
    int *fontAscentReturn,
    int *fontDescentReturn,
    XCharStruct *overallReturn)
{
    if (directionReturn != NULL) {
	*directionReturn = FontLeftToRight;
    }
    if (fontAscentReturn != NULL) {
	*fontAscentReturn = ascent;
    }
    if (fontDescentReturn != NULL) {
	*fontDescentReturn = descent;
    }
    if (overallReturn != NULL) {
	memset(overallReturn, 0, sizeof(*overallReturn));
	overallReturn->lbearing = 0;
	overallReturn->rbearing = BrowserClampShort(width);
	overallReturn->width = BrowserClampShort(width);
	overallReturn->ascent = BrowserClampShort(ascent);
	overallReturn->descent = BrowserClampShort(descent);
    }
}

int
XTextExtents(
    XFontStruct *font,
    _Xconst char *string,
    int nchars,
    int *directionReturn,
    int *fontAscentReturn,
    int *fontDescentReturn,
    XCharStruct *overallReturn)
{
    if (font && !CanvasFontInfo(font)) {
        BrowserMeasureCoreText(font, string, NULL, nchars, directionReturn, fontAscentReturn,
                fontDescentReturn, overallReturn);
        return Success;
    }
    int width = XTextWidth(font, string, nchars);
    int ascent = (font != NULL) ? font->ascent : 11;
    int descent = (font != NULL) ? font->descent : 3;

    BrowserSetTextExtents(width, ascent, descent, directionReturn,
	    fontAscentReturn, fontDescentReturn, overallReturn);
    return Success;
}

int
XTextExtents16(
    XFontStruct *font,
    _Xconst XChar2b *string,
    int nchars,
    int *directionReturn,
    int *fontAscentReturn,
    int *fontDescentReturn,
    XCharStruct *overallReturn)
{
    if (font && !CanvasFontInfo(font)) {
        BrowserMeasureCoreText(font, NULL, string, nchars, directionReturn, fontAscentReturn,
                fontDescentReturn, overallReturn);
        return Success;
    }
    int width = XTextWidth16(font, string, nchars);
    int ascent = (font != NULL) ? font->ascent : 11;
    int descent = (font != NULL) ? font->descent : 3;

    BrowserSetTextExtents(width, ascent, descent, directionReturn,
	    fontAscentReturn, fontDescentReturn, overallReturn);
    return Success;
}

static Status
BrowserQueryTextMetrics(Display *display, XID fontId, const char *bytes, const XChar2b *wide,
        int count, int *direction, int *ascent, int *descent, XCharStruct *overall)
{
    XID fid;
    X11WasmResource *font = BrowserFontableResourceOrError(&display, fontId,
            X11_WASM_XREQ_QUERY_TEXT_EXTENTS, &fid);
    if (fid == None) return False;
    if (font && font->bdfMetrics) {
        BrowserMeasureCoreText(font->bdfMetrics, bytes, wide, count, direction, ascent,
                descent, overall);
    } else {
        int pixels = font && font->fontPixelSize > 0 ? font->fontPixelSize : 14;
        int charWidth, fontAscent, fontDescent, length, width = 0;
        BrowserFontMetricsForPixelSize(pixels, &charWidth, &fontAscent, &fontDescent);
        char *utf8 = wide ? BrowserUtf8FromXChar2bString(wide, count, &length) :
                BrowserUtf8FromLatin1OrUnicodeEscapes(bytes, count, &length);
        if (utf8) {
            width = BrowserFontResourceTextWidth(font, charWidth, utf8, length);
            ckfree(utf8);
        }
        BrowserSetTextExtents(width, fontAscent, fontDescent, direction, ascent, descent, overall);
    }
    return True;
}

int
XQueryTextExtents(Display *display, XID fontId, const char *string, int count,
        int *direction, int *ascent, int *descent, XCharStruct *overall)
{
    return BrowserQueryTextMetrics(display, fontId, string, NULL, count, direction,
            ascent, descent, overall);
}

int
XQueryTextExtents16(Display *display, XID fontId, const XChar2b *string, int count,
        int *direction, int *ascent, int *descent, XCharStruct *overall)
{
    return BrowserQueryTextMetrics(display, fontId, NULL, string, count, direction,
            ascent, descent, overall);
}

int
BrowserDrawUtf8Text(
    Display *display,
    Drawable drawable,
    GC gc,
    int x,
    int y,
    const char *utf8,
    int length,
    unsigned char requestCode)
{
    X11WasmResource *resourcePtr;
    int width;

    if ((utf8 == NULL) || (length <= 0)) {
	return Success;
    }
    resourcePtr = BrowserDrawableResourceOrError(&display, drawable,
	    requestCode);
    if (resourcePtr == NULL) {
	return Success;
    }
    if (!BrowserDrawableGCDepthMatchesOrError(&display, resourcePtr, drawable,
	    gc, requestCode)) {
	return Success;
    }
    width = BrowserFontResourceTextWidth(
	    (gc != NULL) ? ((X11WasmGC *)gc)->font : NULL, 8,
	    utf8, length);
    BrowserApplyGCStyle(gc);
    BrowserApplyGCClip(gc, drawable);
    (void)X11WasmJsDrawText(BrowserJsXId(drawable), BrowserGCPixel(gc), x,
	    y, utf8, length);
    BrowserMarkResourceDamage(resourcePtr, x, y - 12,
	    (unsigned int)(width + 2), 16);
    return Success;
}

int
X11WasmDrawTextInContext(
    Display *display,
    Drawable drawable,
    GC gc,
    const char *source,
    int numBytes,
    int rangeStart,
    int rangeLength,
    int x,
    int y)
{
    X11WasmResource *resourcePtr;
    unsigned char requestCode = X11_WASM_XREQ_POLY_TEXT_8;

    if ((source == NULL) || (rangeStart < 0) || (rangeLength <= 0)
	    || (rangeStart > numBytes) || (rangeLength > numBytes - rangeStart)) {
	return Success;
    }
    resourcePtr = BrowserDrawableResourceOrError(&display, drawable, requestCode);
    if ((resourcePtr == NULL) || !BrowserDrawableGCDepthMatchesOrError(&display,
	    resourcePtr, drawable, gc, requestCode)) {
	return Success;
    }
    BrowserApplyGCStyle(gc);
    BrowserApplyGCClip(gc, drawable);
    (void)X11WasmJsDrawTextInContext(BrowserJsXId(drawable), BrowserGCPixel(gc),
	    x, y, source, numBytes, rangeStart, rangeLength);
    BrowserMarkResourceDamage(resourcePtr, 0, 0, resourcePtr->width,
	    resourcePtr->height);
    return Success;
}

/* ImageText always uses GXcopy and FillSolid. Clip and plane masks still apply. */
GC
BrowserImageTextStyle(GC gc, X11WasmGC *effective)
{
    if (!gc) return NULL;
    *effective = *(X11WasmGC *)gc;
    effective->values.function = GXcopy;
    effective->values.fill_style = FillSolid;
    return &effective->values;
}

int
BrowserDrawUtf8ImageString(
    Display *display,
    Drawable drawable,
    GC gc,
    int x,
    int y,
    const char *utf8,
    int length,
    unsigned char requestCode)
{
    X11WasmResource *resourcePtr;
    X11WasmResource *fontPtr = NULL;
    int charWidth = 8;
    int ascent = 12;
    int descent = 4;
    int width;

    if ((utf8 == NULL) || (length <= 0)) {
	return Success;
    }
    resourcePtr = BrowserDrawableResourceOrError(&display, drawable,
	    requestCode);
    if (resourcePtr == NULL) {
	return Success;
    }
    if (!BrowserDrawableGCDepthMatchesOrError(&display, resourcePtr, drawable,
	    gc, requestCode)) {
	return Success;
    }
    if (gc != NULL) {
	fontPtr = ((X11WasmGC *)gc)->font;
    }
    if ((fontPtr != NULL) && (fontPtr->fontPixelSize > 0)) {
	BrowserFontMetricsForPixelSize(fontPtr->fontPixelSize, &charWidth,
		&ascent, &descent);
    }
    width = BrowserFontResourceTextWidth(fontPtr, charWidth, utf8, length);
    X11WasmGC effective;
    GC style = BrowserImageTextStyle(gc, &effective);
    BrowserApplyGCStyle(style);
    BrowserApplyGCClip(gc, drawable);
    BrowserPaintStyledRectangle(resourcePtr, gc, style, gc ? gc->background : 0,
            x, y - ascent, (unsigned int)width, (unsigned int)(ascent + descent));
    (void)X11WasmJsDrawText(BrowserJsXId(drawable), BrowserGCPixel(gc), x, y,
	    utf8, length);
    BrowserMarkResourceDamage(resourcePtr, x, y - ascent,
	    (unsigned int)(width + 2), (unsigned int)(ascent + descent));
    return Success;
}

static int
DrawCoreString(Display *display, Drawable drawable, GC gc, int x, int y,
        const void *text, int count, int twoByte, int image, int *advance)
{
    unsigned char request = image
            ? (twoByte ? X11_WASM_XREQ_IMAGE_TEXT_16 : X11_WASM_XREQ_IMAGE_TEXT_8)
            : (twoByte ? X11_WASM_XREQ_POLY_TEXT_16 : X11_WASM_XREQ_POLY_TEXT_8);
    if (advance) *advance = 0;
    if (!text || count <= 0) return Success;
    X11WasmResource *font = gc && BrowserIsKnownGC(gc) ? ((X11WasmGC *)gc)->font : NULL;
    if (font && font->bdfBitmaps) {
        X11WasmResource *target = BrowserDrawableResourceOrError(&display, drawable, request);
        if (!target || !BrowserDrawableGCDepthMatchesOrError(&display, target, drawable, gc, request))
            return Success;
        X11WasmGC effective;
        GC style = image ? BrowserImageTextStyle(gc, &effective) : gc;
        BrowserApplyGCStyle(style);
        BrowserApplyGCClip(gc, drawable);
        if (image) {
            int width = BrowserBdfGlyphRun(font, NULL, gc, style, x, y, text, count, twoByte);
            BrowserPaintStyledRectangle(target, gc, style, gc->background,
                    width < 0 ? x + width : x, y - font->bdfMetrics->ascent,
                    abs(width), font->bdfMetrics->ascent + font->bdfMetrics->descent);
        }
        int width = BrowserBdfGlyphRun(font, target, gc, style, x, y, text, count, twoByte);
        BrowserMarkResourceDamage(target, 0, 0, target->width, target->height);
        if (advance) *advance = width;
        return Success;
    }
    int bytes;
    char *utf8 = twoByte ? BrowserUtf8FromXChar2bString(text, count, &bytes)
            : BrowserUtf8FromLatin1OrUnicodeEscapes(text, count, &bytes);
    if (!utf8) return Success;
    int result = image ? BrowserDrawUtf8ImageString(display, drawable, gc, x, y, utf8, bytes, request)
            : BrowserDrawUtf8Text(display, drawable, gc, x, y, utf8, bytes, request);
    if (advance) *advance = BrowserFontResourceTextWidth(font, 8, utf8, bytes);
    ckfree(utf8);
    return result;
}

int XDrawString(Display *d, Drawable dr, GC gc, int x, int y, const char *s, int n)
{
    return DrawCoreString(d, dr, gc, x, y, s, n, 0, 0, NULL);
}

int XDrawString16(Display *d, Drawable dr, GC gc, int x, int y, const XChar2b *s, int n)
{
    return DrawCoreString(d, dr, gc, x, y, s, n, 1, 0, NULL);
}

int XDrawImageString(Display *d, Drawable dr, GC gc, int x, int y, const char *s, int n)
{
    return DrawCoreString(d, dr, gc, x, y, s, n, 0, 1, NULL);
}

int XDrawImageString16(Display *d, Drawable dr, GC gc, int x, int y, const XChar2b *s, int n)
{
    return DrawCoreString(d, dr, gc, x, y, s, n, 1, 1, NULL);
}

static int
DrawTextItems(Display *display, Drawable drawable, GC gc, int x, int y,
        const XTextItem *items, const XTextItem16 *items16, int count)
{
    unsigned char request = items16 ? X11_WASM_XREQ_POLY_TEXT_16 : X11_WASM_XREQ_POLY_TEXT_8;
    if ((!items && !items16) || count <= 0 ||
            !BrowserDrawableResourceOrError(&display, drawable, request) ||
            !BrowserOptionalGCOrError(&display, gc, request)) return Success;
    for (int i = 0; i < count; i++) {
        Font font = items16 ? items16[i].font : items[i].font;
        if (font != None) {
            if (!BrowserFontResourceOrError(&display, font, request)) return Success;
            if (gc) BrowserApplyGCValues(gc, GCFont, &(XGCValues){ .font = font });
        }
        x += items16 ? items16[i].delta : items[i].delta;
        const void *text = items16 ? (const void *)items16[i].chars : (const void *)items[i].chars;
        int length = items16 ? items16[i].nchars : items[i].nchars;
        int advance;
        int result = DrawCoreString(display, drawable, gc, x, y, text, length, !!items16, 0, &advance);
        if (result != Success) return result;
        x += advance;
    }
    return Success;
}

int XDrawText(Display *d, Drawable dr, GC gc, int x, int y, XTextItem *items, int n)
{
    return DrawTextItems(d, dr, gc, x, y, items, NULL, n);
}

int XDrawText16(Display *d, Drawable dr, GC gc, int x, int y, XTextItem16 *items, int n)
{
    return DrawTextItems(d, dr, gc, x, y, NULL, items, n);
}

unsigned char
BrowserCursorColorByte(
    unsigned short value)
{
    return (unsigned char)(value >> 8);
}

static void
BrowserStoreCursorColors(
    X11WasmResource *cursorPtr,
    XColor _Xconst *foreground,
    XColor _Xconst *background)
{
    memset(&cursorPtr->cursorForeground, 0, sizeof(cursorPtr->cursorForeground));
    memset(&cursorPtr->cursorBackground, 0, sizeof(cursorPtr->cursorBackground));
    if (foreground != NULL) {
	cursorPtr->cursorForeground = *foreground;
    }
    if (background != NULL) {
	cursorPtr->cursorBackground = *background;
    } else {
	cursorPtr->cursorBackground.red = 0xffff;
	cursorPtr->cursorBackground.green = 0xffff;
	cursorPtr->cursorBackground.blue = 0xffff;
    }
}

static int
BrowserEnsureCursorPixmapBitmap(
    Display *display,
    X11WasmResource *pixmapPtr,
    Pixmap pixmap)
{
    XImage *imagePtr;

    if ((pixmapPtr == NULL) || (pixmapPtr->bitmapData != NULL)) {
	return pixmapPtr != NULL;
    }
    imagePtr = XGetImage(display, pixmap, 0, 0, pixmapPtr->width,
	    pixmapPtr->height, 1UL, XYPixmap);
    if (imagePtr != NULL) {
	BrowserStoreBitmapImage(pixmapPtr, imagePtr, 0, 0, 0, 0,
		pixmapPtr->width, pixmapPtr->height);
	(void)BrowserImageDestroy(imagePtr);
    }
    return pixmapPtr->bitmapData != NULL;
}

void
BrowserFreeCursorSnapshot(
    X11WasmResource *resourcePtr)
{
    if (resourcePtr == NULL) {
	return;
    }
    if (resourcePtr->cursorSourceBits != NULL) {
	ckfree(resourcePtr->cursorSourceBits);
	resourcePtr->cursorSourceBits = NULL;
    }
    if (resourcePtr->cursorMaskBits != NULL) {
	ckfree(resourcePtr->cursorMaskBits);
	resourcePtr->cursorMaskBits = NULL;
    }
    resourcePtr->cursorKind = X11_WASM_CURSOR_KIND_NONE;
    memset(&resourcePtr->cursorForeground, 0,
	    sizeof(resourcePtr->cursorForeground));
    memset(&resourcePtr->cursorBackground, 0,
	    sizeof(resourcePtr->cursorBackground));
    resourcePtr->cursorSourceChar = 0;
    resourcePtr->cursorMaskChar = 0;
    resourcePtr->cursorHotX = 0;
    resourcePtr->cursorHotY = 0;
    resourcePtr->cursorBitmapWidth = 0;
    resourcePtr->cursorBitmapHeight = 0;
    resourcePtr->cursorBitmapBytesPerLine = 0;
    resourcePtr->hasCursorImage = 0;
}

static int
BrowserCopyCursorBits(
    unsigned char **destPtr,
    const unsigned char *source,
    int bytesPerLine,
    unsigned int height)
{
    unsigned long byteCount;

    if ((destPtr == NULL) || (source == NULL) || (bytesPerLine <= 0)) {
	return 0;
    }
    byteCount = (unsigned long)bytesPerLine * (unsigned long)height;
    if ((byteCount == 0UL) || (byteCount > (unsigned long)UINT_MAX)) {
	return 0;
    }
    *destPtr = (unsigned char *)ckalloc((unsigned int)byteCount);
    memcpy(*destPtr, source, (unsigned int)byteCount);
    return 1;
}

static int
BrowserStorePixmapCursorSnapshot(
    X11WasmResource *cursorPtr,
    X11WasmResource *sourcePtr,
    X11WasmResource *maskPtr,
    XColor *foreground,
    XColor *background,
    unsigned int hotX,
    unsigned int hotY)
{
    if ((cursorPtr == NULL) || (sourcePtr == NULL) || (maskPtr == NULL)
	    || (sourcePtr->bitmapData == NULL) || (maskPtr->bitmapData == NULL)
	    || (sourcePtr->bitmapBytesPerLine <= 0)
	    || (maskPtr->bitmapBytesPerLine <= 0)) {
	return 0;
    }

    BrowserFreeCursorSnapshot(cursorPtr);
    cursorPtr->cursorKind = X11_WASM_CURSOR_KIND_PIXMAP;
    BrowserStoreCursorColors(cursorPtr, foreground, background);
    cursorPtr->cursorHotX = hotX;
    cursorPtr->cursorHotY = hotY;
    cursorPtr->cursorBitmapWidth = sourcePtr->width;
    cursorPtr->cursorBitmapHeight = sourcePtr->height;
    cursorPtr->cursorBitmapBytesPerLine = sourcePtr->bitmapBytesPerLine;
    if (!BrowserCopyCursorBits(&cursorPtr->cursorSourceBits,
	    sourcePtr->bitmapData, sourcePtr->bitmapBytesPerLine,
	    sourcePtr->height)) {
	BrowserFreeCursorSnapshot(cursorPtr);
	return 0;
    }
    if (!BrowserCopyCursorBits(&cursorPtr->cursorMaskBits, maskPtr->bitmapData,
	    maskPtr->bitmapBytesPerLine, maskPtr->height)) {
	BrowserFreeCursorSnapshot(cursorPtr);
	return 0;
    }
    return 1;
}

static int
BrowserCursorSnapshotBit(
    const unsigned char *data,
    int bytesPerLine,
    unsigned int x,
    unsigned int y)
{
    unsigned int bitOffset;

    if ((data == NULL) || (bytesPerLine <= 0)) {
	return 0;
    }
    bitOffset = y * (unsigned int)bytesPerLine * 8U + x;
    return (data[bitOffset >> 3] >> (bitOffset & 7U)) & 1U;
}

static int
BrowserCreatePixmapCursorImageFromSnapshot(
    X11WasmResource *cursorPtr)
{
    unsigned char *rgba;
    unsigned long pixelCount;
    int dataLength;
    unsigned int width;
    unsigned int height;
    unsigned int x, y;
    unsigned char fgRed, fgGreen, fgBlue;
    unsigned char bgRed, bgGreen, bgBlue;

    if ((cursorPtr == NULL)
	    || (cursorPtr->cursorKind != X11_WASM_CURSOR_KIND_PIXMAP)
	    || (cursorPtr->cursorSourceBits == NULL)
	    || (cursorPtr->cursorMaskBits == NULL)
	    || (cursorPtr->cursorBitmapWidth == 0)
	    || (cursorPtr->cursorBitmapHeight == 0)
	    || (cursorPtr->cursorBitmapBytesPerLine <= 0)) {
	return 0;
    }
    width = cursorPtr->cursorBitmapWidth;
    height = cursorPtr->cursorBitmapHeight;
    pixelCount = (unsigned long)width * (unsigned long)height;
    if (pixelCount > ((unsigned long)0x7fffffff / 4UL)) {
	return 0;
    }
    dataLength = (int)(pixelCount * 4UL);

    rgba = (unsigned char *)ckalloc((unsigned int)dataLength);
    memset(rgba, 0, (unsigned int)dataLength);
    fgRed = BrowserCursorColorByte(cursorPtr->cursorForeground.red);
    fgGreen = BrowserCursorColorByte(cursorPtr->cursorForeground.green);
    fgBlue = BrowserCursorColorByte(cursorPtr->cursorForeground.blue);
    bgRed = BrowserCursorColorByte(cursorPtr->cursorBackground.red);
    bgGreen = BrowserCursorColorByte(cursorPtr->cursorBackground.green);
    bgBlue = BrowserCursorColorByte(cursorPtr->cursorBackground.blue);

    for (y = 0; y < height; y++) {
	for (x = 0; x < width; x++) {
	    unsigned char *pixelPtr = rgba + ((y * width + x) * 4U);

	    if (!BrowserCursorSnapshotBit(cursorPtr->cursorMaskBits,
		    cursorPtr->cursorBitmapBytesPerLine, x, y)) {
		continue;
	    }
	    if (BrowserCursorSnapshotBit(cursorPtr->cursorSourceBits,
		    cursorPtr->cursorBitmapBytesPerLine, x, y)) {
		pixelPtr[0] = fgRed;
		pixelPtr[1] = fgGreen;
		pixelPtr[2] = fgBlue;
	    } else {
		pixelPtr[0] = bgRed;
		pixelPtr[1] = bgGreen;
		pixelPtr[2] = bgBlue;
	    }
	    pixelPtr[3] = 255;
	}
    }

    x = cursorPtr->cursorHotX;
    y = cursorPtr->cursorHotY;
    if (x >= width) {
	x = width - 1;
    }
    if (y >= height) {
	y = height - 1;
    }
    (void)X11WasmJsCreateCursor(BrowserJsXId(cursorPtr->id), rgba,
	    dataLength, width, height, x, y);
    cursorPtr->hasCursorImage = 1;
    ckfree(rgba);
    return 1;
}

int
BrowserCreatePixmapCursorImage(
    X11WasmResource *cursorPtr,
    Pixmap source,
    Pixmap mask,
    XColor *foreground,
    XColor *background,
    unsigned int hotX,
    unsigned int hotY)
{
    X11WasmResource *sourcePtr = X11WasmFindResource(source);
    X11WasmResource *maskPtr;

    if ((cursorPtr == NULL) || (sourcePtr == NULL)
	    || (sourcePtr->type != X11_WASM_RESOURCE_PIXMAP)
	    || (sourcePtr->depth != 1) || (sourcePtr->width == 0)
	    || (sourcePtr->height == 0)) {
	return 0;
    }
    if (mask == None) {
	mask = source;
    }
    maskPtr = X11WasmFindResource(mask);
    if ((maskPtr == NULL) || (maskPtr->type != X11_WASM_RESOURCE_PIXMAP)
	    || (maskPtr->depth != 1) || (maskPtr->width != sourcePtr->width)
	    || (maskPtr->height != sourcePtr->height)) {
	return 0;
    }

    if (!BrowserEnsureCursorPixmapBitmap(cursorPtr->display, sourcePtr, source)
	    || !BrowserEnsureCursorPixmapBitmap(cursorPtr->display, maskPtr,
		    mask)) {
	return 0;
    }
    if (!BrowserStorePixmapCursorSnapshot(cursorPtr, sourcePtr, maskPtr,
	    foreground, background, hotX, hotY)) {
	return 0;
    }
    return BrowserCreatePixmapCursorImageFromSnapshot(cursorPtr);
}

int
BrowserCursorColorIsDefaultBlack(
    const XColor *colorPtr)
{
    return (colorPtr != NULL) && (colorPtr->red == 0)
	    && (colorPtr->green == 0) && (colorPtr->blue == 0);
}

int
BrowserCursorColorIsDefaultWhite(
    const XColor *colorPtr)
{
    return (colorPtr != NULL) && (colorPtr->red == 0xffff)
	    && (colorPtr->green == 0xffff) && (colorPtr->blue == 0xffff);
}

int
BrowserCursorFontResource(
    X11WasmResource *resourcePtr)
{
    return (resourcePtr != NULL)
	    && (resourcePtr->type == X11_WASM_RESOURCE_FONT)
	    && (resourcePtr->fontFamily != NULL)
	    && (strcmp(resourcePtr->fontFamily, "cursor") == 0);
}

int
BrowserGlyphCursorUsesDefaultColors(
    XColor _Xconst *foreground,
    XColor _Xconst *background)
{
    return ((foreground == NULL) || BrowserCursorColorIsDefaultBlack(foreground))
	    && ((background == NULL)
		    || BrowserCursorColorIsDefaultWhite(background));
}

static void
BrowserDestroyCursorImage(
    X11WasmResource *cursorPtr)
{
    if ((cursorPtr == NULL) || !cursorPtr->hasCursorImage) {
	return;
    }
    (void)X11WasmJsDestroyResource(BrowserJsXId(cursorPtr->id));
    cursorPtr->hasCursorImage = 0;
}

int
BrowserSyntheticCursorGlyphBit(
    unsigned int glyph,
    unsigned int x,
    unsigned int y)
{
    unsigned int centerMin = 6U;
    unsigned int centerMax = 9U;

    switch (glyph) {
    case XC_watch:
	if (((y == 2U) || (y == 13U)) && (x >= 4U) && (x <= 11U)) {
	    return 1;
	}
	if (((x == 4U) || (x == 11U)) && (y >= 2U) && (y <= 13U)) {
	    return 1;
	}
	if (((x == y) || (x + y == 15U)) && (y >= 4U) && (y <= 11U)) {
	    return 1;
	}
	return (x >= centerMin) && (x <= centerMax) && (y >= centerMin)
		&& (y <= centerMax);
    case XC_xterm:
	return (x == 7U) || (x == 8U) || ((y == 1U || y == 14U)
		&& (x >= 4U) && (x <= 11U));
    case XC_left_ptr:
	return (x <= y / 2U) || ((x >= 4U) && (x <= 6U)
		&& (y >= 8U) && (y <= 13U));
    default:
	return (x == y) || (x + y == 15U) || ((x >= centerMin)
		&& (x <= centerMax) && (y >= centerMin) && (y <= centerMax));
    }
}

int
BrowserSyntheticCursorMaskBit(
    unsigned int sourceChar,
    unsigned int maskChar,
    unsigned int x,
    unsigned int y)
{
    int dx, dy;

    if (BrowserSyntheticCursorGlyphBit(sourceChar, x, y)) {
	return 1;
    }
    if (maskChar == sourceChar) {
	return 0;
    }
    for (dy = -1; dy <= 1; dy++) {
	for (dx = -1; dx <= 1; dx++) {
	    int nx = (int)x + dx;
	    int ny = (int)y + dy;

	    if ((nx < 0) || (ny < 0) || (nx >= 16) || (ny >= 16)) {
		continue;
	    }
	    if (BrowserSyntheticCursorGlyphBit(sourceChar, (unsigned int)nx,
		    (unsigned int)ny)) {
		return 1;
	    }
	}
    }
    return 0;
}

int
BrowserXCursorGlyphBit(
    const unsigned char *data,
    unsigned int offset,
    unsigned int x,
    unsigned int y)
{
    return (data[offset + (y * 2U) + (x / 8U)]
	    & (0x80U >> (x & 7U))) != 0;
}

unsigned int
BrowserXCursorGlyphHotspot(
    const unsigned char *data,
    unsigned int offset)
{
    return ((unsigned int)data[64U + offset] << 8)
	    | (unsigned int)data[65U + offset];
}

static void
BrowserStoreGlyphCursorSnapshot(
    X11WasmResource *cursorPtr,
    unsigned int sourceChar,
    unsigned int maskChar,
    XColor _Xconst *foreground,
    XColor _Xconst *background)
{
    BrowserFreeCursorSnapshot(cursorPtr);
    cursorPtr->cursorKind = X11_WASM_CURSOR_KIND_GLYPH;
    cursorPtr->cursorSourceChar = sourceChar;
    cursorPtr->cursorMaskChar = maskChar;
    BrowserStoreCursorColors(cursorPtr, foreground, background);
}

int
BrowserCreateGlyphCursorImage(
    X11WasmResource *cursorPtr,
    unsigned int sourceChar,
    unsigned int maskChar,
    XColor _Xconst *foreground,
    XColor _Xconst *background)
{
    unsigned char *rgba;
    int dataLength = 16 * 16 * 4;
    unsigned int x, y;
    unsigned char fgRed, fgGreen, fgBlue;
    unsigned char bgRed, bgGreen, bgBlue;

    if (cursorPtr == NULL) {
	return 0;
    }
    if (BrowserGlyphCursorUsesDefaultColors(foreground, background)) {
	BrowserDestroyCursorImage(cursorPtr);
	return 1;
    }

    rgba = (unsigned char *)ckalloc((unsigned int)dataLength);
    memset(rgba, 0, (unsigned int)dataLength);
    fgRed = (foreground != NULL) ? BrowserCursorColorByte(foreground->red) : 0;
    fgGreen = (foreground != NULL) ? BrowserCursorColorByte(foreground->green) : 0;
    fgBlue = (foreground != NULL) ? BrowserCursorColorByte(foreground->blue) : 0;
    bgRed = (background != NULL) ? BrowserCursorColorByte(background->red) : 255;
    bgGreen = (background != NULL) ? BrowserCursorColorByte(background->green) : 255;
    bgBlue = (background != NULL) ? BrowserCursorColorByte(background->blue) : 255;

    for (y = 0; y < 16U; y++) {
	for (x = 0; x < 16U; x++) {
	    unsigned char *pixelPtr = rgba + ((y * 16U + x) * 4U);

	    if (!BrowserSyntheticCursorMaskBit(sourceChar, maskChar, x, y)) {
		continue;
	    }
	    if (BrowserSyntheticCursorGlyphBit(sourceChar, x, y)) {
		pixelPtr[0] = fgRed;
		pixelPtr[1] = fgGreen;
		pixelPtr[2] = fgBlue;
	    } else {
		pixelPtr[0] = bgRed;
		pixelPtr[1] = bgGreen;
		pixelPtr[2] = bgBlue;
	    }
	    pixelPtr[3] = 255;
	}
    }

    (void)X11WasmJsCreateCursor(BrowserJsXId(cursorPtr->id), rgba,
	    dataLength, 16U, 16U, 7U, 7U);
    cursorPtr->hasCursorImage = 1;
    ckfree(rgba);
    return 1;
}

int
BrowserRecreateCursorImage(
    X11WasmResource *cursorPtr)
{
    if ((cursorPtr == NULL)
	    || (cursorPtr->type != X11_WASM_RESOURCE_CURSOR)) {
	return 0;
    }
    switch (cursorPtr->cursorKind) {
    case X11_WASM_CURSOR_KIND_PIXMAP:
	return BrowserCreatePixmapCursorImageFromSnapshot(cursorPtr);
    case X11_WASM_CURSOR_KIND_GLYPH:
	return BrowserCreateGlyphCursorImage(cursorPtr,
		cursorPtr->cursorSourceChar, cursorPtr->cursorMaskChar,
		&cursorPtr->cursorForeground, &cursorPtr->cursorBackground);
    default:
	return 1;
    }
}

Cursor
XCreatePixmapCursor(
    Display *display,
    Pixmap source,
    Pixmap mask,
    XColor *foreground,
    XColor *background,
    unsigned int x,
    unsigned int y)
{
    X11WasmResource *resourcePtr;
    X11WasmResource *sourcePtr;
    X11WasmResource *maskPtr = NULL;

    sourcePtr = BrowserPixmapResourceOrError(&display, source,
	    X11_WASM_XREQ_CREATE_CURSOR);
    if (sourcePtr == NULL) {
	return None;
    }
    if (mask != None) {
	maskPtr = BrowserPixmapResourceOrError(&display, mask,
		X11_WASM_XREQ_CREATE_CURSOR);
	if (maskPtr == NULL) {
	    return None;
	}
    }
    if ((sourcePtr->depth != 1) || (sourcePtr->width == 0)
	    || (sourcePtr->height == 0)
	    || ((maskPtr != NULL)
		    && ((maskPtr->depth != 1)
			    || (maskPtr->width != sourcePtr->width)
			    || (maskPtr->height != sourcePtr->height)))
	    || (x >= sourcePtr->width) || (y >= sourcePtr->height)) {
	(void)BrowserReportXError(display, BadMatch, (XID)source,
		X11_WASM_XREQ_CREATE_CURSOR, 0);
	return None;
    }
    resourcePtr = X11WasmCreateResource(display, X11_WASM_RESOURCE_CURSOR);
    resourcePtr->cursorShape = XC_X_cursor;
    (void)BrowserCreatePixmapCursorImage(resourcePtr, source, mask, foreground,
	    background, x, y);
    return (Cursor)resourcePtr->id;
}

Cursor
XCreateFontCursor(
    Display *display,
    unsigned int shape)
{
    XColor foreground;
    XColor background;
    Font cursorFont;
    Cursor cursor;

    memset(&foreground, 0, sizeof(foreground));
    memset(&background, 0, sizeof(background));
    background.red = 0xffff;
    background.green = 0xffff;
    background.blue = 0xffff;
    cursorFont = XLoadFont(display, "cursor");
    if (cursorFont == None) {
	return None;
    }
    cursor = XCreateGlyphCursor(display, cursorFont, cursorFont, shape,
	    shape + 1U, &foreground, &background);
    (void)XUnloadFont(display, cursorFont);
    return cursor;
}

static int
BrowserCursorGlyphDefined(X11WasmResource *font, unsigned int code)
{
    if (font->bdfMetrics)
        return BrowserBdfFontHasGlyph(font->bdfMetrics, code);
    if (BrowserCursorFontResource(font))
        return code < XC_num_glyphs;
    /* BrowserAllocFontStruct exposes byte values 0 through 255. */
    return code <= 255;
}

Cursor
XCreateGlyphCursor(
    Display *display,
    Font sourceFont,
    Font maskFont,
    unsigned int sourceChar,
    unsigned int maskChar,
    XColor _Xconst *foreground,
    XColor _Xconst *background)
{
    X11WasmResource *resourcePtr;
    X11WasmResource *sourcePtr;
    X11WasmResource *maskPtr = NULL;

    sourcePtr = BrowserFontResourceOrError(&display, sourceFont,
	    X11_WASM_XREQ_CREATE_GLYPH_CURSOR);
    if (sourcePtr == NULL) {
	return None;
    }
    if (!BrowserCursorGlyphDefined(sourcePtr, sourceChar)) {
	(void)BrowserReportXError(display, BadValue, (XID)sourceChar,
		X11_WASM_XREQ_CREATE_GLYPH_CURSOR, 0);
	return None;
    }
    if (maskFont != None) {
	maskPtr = BrowserFontResourceOrError(&display, maskFont,
		X11_WASM_XREQ_CREATE_GLYPH_CURSOR);
	if (maskPtr == NULL) {
	    return None;
	}
	if (!BrowserCursorGlyphDefined(maskPtr, maskChar)) {
	    (void)BrowserReportXError(display, BadValue, (XID)maskChar,
		    X11_WASM_XREQ_CREATE_GLYPH_CURSOR, 0);
	    return None;
	}
    }
    resourcePtr = X11WasmCreateResource(display, X11_WASM_RESOURCE_CURSOR);
    resourcePtr->cursorShape = sourceChar;
    if ((maskFont == None) || (maskFont == sourceFont)
	    || (BrowserCursorFontResource(sourcePtr)
		    && BrowserCursorFontResource(maskPtr))) {
	BrowserStoreGlyphCursorSnapshot(resourcePtr, sourceChar,
		(maskFont == None) ? sourceChar : maskChar, foreground,
		background);
	(void)BrowserCreateGlyphCursorImage(resourcePtr, sourceChar,
		(maskFont == None) ? sourceChar : maskChar, foreground,
		background);
    }
    return (Cursor)resourcePtr->id;
}

int XDefineCursor(Display *display, Window window, Cursor cursor)
{
    X11WasmResource *resourcePtr = BrowserWindowResourceOrError(&display,
	    window, X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES);

    if (resourcePtr == NULL) {
	return Success;
    }
    if ((cursor != None) && (BrowserCursorResourceOrError(&display, cursor,
	    X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES) == NULL)) {
	return Success;
    }
    BrowserSetWindowCursor(resourcePtr, cursor);
    BrowserSyncWindowStyle(resourcePtr);
    BrowserSyncInheritedChildStyles(resourcePtr);
    return Success;
}

int
XUndefineCursor(
    Display *display,
    Window window)
{
    return XDefineCursor(display, window, None);
}

int XFreeCursor(Display *display, Cursor cursor)
{
    X11WasmResource *resourcePtr;

    resourcePtr = BrowserCursorResourceOrError(&display, cursor,
	    X11_WASM_XREQ_FREE_CURSOR);
    if (resourcePtr == NULL) {
	return Success;
    }
    resourcePtr->clientReleased = 1;
    if (resourcePtr->referenceCount > 0) {
	return Success;
    }
    (void)X11WasmJsDestroyResource(BrowserJsXId(cursor));
    X11WasmDeleteResource(cursor);
    return Success;
}

int
XRecolorCursor(
    Display *display,
    Cursor cursor,
    XColor *foreground,
    XColor *background)
{
    X11WasmResource *resourcePtr;

    resourcePtr = BrowserCursorResourceOrError(&display, cursor,
	    X11_WASM_XREQ_RECOLOR_CURSOR);
    if (resourcePtr == NULL) {
	return Success;
    }
    BrowserStoreCursorColors(resourcePtr, foreground, background);
    (void)BrowserRecreateCursorImage(resourcePtr);
    BrowserSyncCursorUsers(cursor);
    return Success;
}

int
BrowserIsAlgorithmicUnicodeCodepoint(
    unsigned int codepoint)
{
    if (codepoint > 0x10ffffU) {
	return 0;
    }
    if ((codepoint >= 0xd800U) && (codepoint <= 0xdfffU)) {
	return 0;
    }
    return (((codepoint >= 0x20U) && (codepoint <= 0x7eU))
	    || (codepoint >= 0xa0U));
}

int
BrowserParseKeySymHex(
    const char *string,
    size_t minDigits,
    size_t maxDigits,
    unsigned long *valuePtr)
{
    size_t digits = 0;
    unsigned long value = 0;

    while ((digits < maxDigits) && (BrowserHexDigit(string[digits]) >= 0)) {
	int digit = BrowserHexDigit(string[digits]);

	if (value > ((ULONG_MAX - (unsigned long)digit) / 16UL)) {
	    return 0;
	}
	value = (value << 4) | (unsigned long)digit;
	digits++;
    }
    if ((digits < minDigits) || (string[digits] != '\0')) {
	return 0;
    }
    *valuePtr = value;
    return 1;
}

KeySym
XStringToKeysym(
    _Xconst char *name)
{
    unsigned long value;
    size_t i;

    if ((name == NULL) || (name[0] == '\0')) {
	return NoSymbol;
    }
    if (name[1] == '\0') {
	return (KeySym)(unsigned char)name[0];
    }
    if ((name[0] == 'F') && (name[1] >= '1') && (name[1] <= '9')) {
	int number = 0;
	const char *p;

	for (p = name + 1; *p != '\0'; p++) {
	    if ((*p < '0') || (*p > '9')) {
		number = 0;
		break;
	    }
	    number = number * 10 + (*p - '0');
	}
	if ((number >= 1) && (number <= 35)) {
	    return XK_F1 + (KeySym)(number - 1);
	}
    }
    if ((strncmp(name, "KP_", 3) == 0) && (name[3] >= '0')
	    && (name[3] <= '9') && (name[4] == '\0')) {
	return XK_KP_0 + (KeySym)(name[3] - '0');
    }
    if ((name[0] == 'U')
	    && BrowserParseKeySymHex(name + 1, 4, 8, &value)
	    && BrowserIsAlgorithmicUnicodeCodepoint((unsigned int)value)) {
	return BrowserKeySymFromCodepoint((unsigned int)value);
    }
    if ((name[0] == '0') && ((name[1] == 'x') || (name[1] == 'X'))
	    && BrowserParseKeySymHex(name + 2, 1, 8, &value)) {
	return (KeySym)value;
    }
    for (i = 0; i < x11wasm_browserKeySymNameCount;
	    i++) {
	if (strcmp(name, x11wasm_browserKeySymNames[i].name) == 0) {
	    return x11wasm_browserKeySymNames[i].keySym;
	}
    }
    return NoSymbol;
}

char *
XKeysymToString(
    KeySym keySym)
{
    static char buffer[16];
    unsigned int codepoint;
    size_t i;

    if ((keySym >= XK_F1) && (keySym <= XK_F35)) {
	snprintf(buffer, sizeof(buffer), "F%lu",
		(unsigned long)(keySym - XK_F1 + 1));
	return buffer;
    }
    if ((keySym >= XK_KP_0) && (keySym <= XK_KP_9)) {
	snprintf(buffer, sizeof(buffer), "KP_%lu",
		(unsigned long)(keySym - XK_KP_0));
	return buffer;
    }
    for (i = 0; i < x11wasm_browserKeySymNameCount;
	    i++) {
	if (keySym == x11wasm_browserKeySymNames[i].keySym) {
	    return (char *)x11wasm_browserKeySymNames[i].name;
	}
    }
    if ((keySym >= 0x21) && (keySym <= 0x7e)) {
	buffer[0] = (char)keySym;
	buffer[1] = '\0';
	return buffer;
    }
    if (BrowserIsUnicodeKeySym(keySym)) {
	codepoint = ((unsigned int)keySym & 0x00ffffffU);
	if (BrowserIsAlgorithmicUnicodeCodepoint(codepoint)) {
	    if (codepoint <= 0xffffU) {
		snprintf(buffer, sizeof(buffer), "U%04X", codepoint);
	    } else {
		snprintf(buffer, sizeof(buffer), "U%08X", codepoint);
	    }
	    return buffer;
	}
    } else if (BrowserIsAlgorithmicUnicodeCodepoint((unsigned int)keySym)
	    && ((unsigned int)keySym >= 0xa0U)
	    && ((unsigned int)keySym <= 0xffU)) {
	snprintf(buffer, sizeof(buffer), "U%04X", (unsigned int)keySym);
	return buffer;
    }
    return NULL;
}

KeyCode XKeysymToKeycode(Display *display, KeySym keySym)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    (void)display;
    return (KeyCode)BrowserKeycodeFromKeySym(keySym);
}

KeySym XKeycodeToKeysym(Display *display, unsigned int keycode, int index)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    (void)display;
    return BrowserKeySymForKeycodeLevel(keycode, index);
}
KeySym XkbKeycodeToKeysym(Display *display,
#if NeedWidePrototypes
    unsigned int keycode,
#else
    KeyCode keycode,
#endif
    int group, int level)
{
    if (group != 0) {
	return NoSymbol;
    }
    return XKeycodeToKeysym(display, keycode, level);
}
KeySym XLookupKeysym(XKeyEvent *event, int index)
{
    BrowserInitDisplay();
    return (event != NULL) ? BrowserKeySymForKeycodeLevel(event->keycode,
	    index) : NoSymbol;
}

int
XChangeKeyboardMapping(
    Display *display,
    int firstKeycode,
    int keysymsPerKeycode,
    KeySym *keysyms,
    int numCodes)
{
    int i;
    X11WasmDisplayState *state = &x11wasm_browserDisplay;
    int changed = 0;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if ((keysymsPerKeycode <= 0) || (keysymsPerKeycode > 255)
	    || (numCodes <= 0)
	    || (firstKeycode < display->min_keycode)
	    || (numCodes > display->max_keycode - firstKeycode + 1)
	    || (keysyms == NULL)) {
	(void)BrowserReportXError(display, BadValue, (XID)firstKeycode,
		X11_WASM_XREQ_CHANGE_KEYBOARD_MAPPING, 0);
	return Success;
    }
    if (keysymsPerKeycode > state->keysymsPerKeycode) {
	int oldLevels = state->keysymsPerKeycode - X11_WASM_KEYSYMS_PER_KEYCODE;
	int newLevels = keysymsPerKeycode - X11_WASM_KEYSYMS_PER_KEYCODE;
	KeySym (*levels)[256] = realloc(state->extraKeycodeLevels,
		newLevels * sizeof(*levels));

	if (!levels) {
	    (void)BrowserReportXError(display, BadAlloc, (XID)firstKeycode,
		    X11_WASM_XREQ_CHANGE_KEYBOARD_MAPPING, 0);
	    return Success;
	}
	memset(levels + oldLevels, 0, (newLevels - oldLevels) * sizeof(*levels));
	state->extraKeycodeLevels = levels;
	state->keysymsPerKeycode = keysymsPerKeycode;
    }
    for (i = 0; i < numCodes; i++) {
	changed += BrowserSetKeycodeMapping((unsigned int)firstKeycode
		+ (unsigned int)i, keysyms + i * keysymsPerKeycode,
		keysymsPerKeycode);
    }
    if (changed > 0) {
	x11wasm_browserDisplay.keyboardMapSerial++;
    }
    (void)BrowserQueueMappingNotify(MappingKeyboard, firstKeycode, numCodes);
    return XNoOp(display);
}

KeySym *
XGetKeyboardMapping(
    Display *display,
    KeyCode firstKeycode,
    int keycodeCount,
    int *keysymsPerKeycodeReturn)
{
    KeySym *mapping;
    int keysymsPerKeycode;
    int i;
    size_t total;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    keysymsPerKeycode = x11wasm_browserDisplay.keysymsPerKeycode;
    if (keysymsPerKeycodeReturn != NULL) {
	*keysymsPerKeycodeReturn = 0;
    }
    if ((keycodeCount <= 0)
	    || (firstKeycode < display->min_keycode)
	    || (keycodeCount
		    > display->max_keycode - (int)firstKeycode + 1)) {
	(void)BrowserReportXError(display, BadValue, (XID)firstKeycode,
		X11_WASM_XREQ_GET_KEYBOARD_MAPPING, 0);
	return NULL;
    }
    total = (size_t)keycodeCount * (size_t)keysymsPerKeycode;
    if (total > ((size_t)INT_MAX / sizeof(KeySym))) {
	(void)BrowserReportXError(display, BadAlloc, (XID)firstKeycode,
		X11_WASM_XREQ_GET_KEYBOARD_MAPPING, 0);
	return NULL;
    }
    mapping = (KeySym *)ckalloc(total * sizeof(KeySym));
    for (i = 0; i < keycodeCount; i++) {
	unsigned int keycode = (unsigned int)firstKeycode + (unsigned int)i;

	for (int level = 0; level < keysymsPerKeycode; level++) {
	    mapping[i * keysymsPerKeycode + level] =
		    BrowserKeySymForKeycodeLevel(keycode, level);
	}
    }
    if (keysymsPerKeycodeReturn != NULL) {
	*keysymsPerKeycodeReturn = keysymsPerKeycode;
    }
    return mapping;
}

Status
BrowserLookupStatus(
    int length,
    KeySym keySym)
{
    int hasChars = (length > 0);
    int hasKeySym = (keySym != NoSymbol);

    if (hasChars && hasKeySym) {
	return XLookupBoth;
    }
    if (hasChars) {
	return XLookupChars;
    }
    if (hasKeySym) {
	return XLookupKeySym;
    }
    return XLookupNone;
}

static int
BrowserLookupReboundKeySymRequired(
    KeySym keySym,
    unsigned int state,
    const unsigned char **stringPtr)
{
    X11WasmKeyBinding *bindingPtr;
    unsigned int modifierState = state & (ShiftMask | LockMask | ControlMask
	    | Mod1Mask | Mod2Mask | Mod3Mask | Mod4Mask | Mod5Mask);

    if (stringPtr != NULL) {
	*stringPtr = NULL;
    }
    for (bindingPtr = x11wasm_keyBindingList; bindingPtr != NULL;
	    bindingPtr = bindingPtr->nextPtr) {
	if ((bindingPtr->keySym == keySym)
		&& (bindingPtr->state == modifierState)) {
	    if (stringPtr != NULL) {
		*stringPtr = bindingPtr->string;
	    }
	    return bindingPtr->length;
	}
    }
    return -1;
}

int
BrowserLookupUtf8String(
    XKeyPressedEvent *event,
    char *buffer,
    int bytes,
    KeySym *keySymReturn,
    Status *statusReturn)
{
    int index = ((event != NULL) && (event->state & ShiftMask)) ? 1 : 0;
    KeySym sym = XLookupKeysym(event, index);
    const unsigned char *rebound = NULL;
    unsigned int codepoint = 0;
    unsigned char latin1;
    int required = 0;
    int length;

    if (keySymReturn != NULL) {
	*keySymReturn = sym;
    }
    required = BrowserLookupReboundKeySymRequired(sym,
	    (event != NULL) ? event->state : 0U, &rebound);
    if (required >= 0) {
	if (required == 0) {
	    if (statusReturn != NULL) {
		*statusReturn = BrowserLookupStatus(0, sym);
	    }
	    return 0;
	}
	if ((buffer == NULL) || (bytes < required)) {
	    if (statusReturn != NULL) {
		*statusReturn = XBufferOverflow;
	    }
	    return required;
	}
	memcpy(buffer, rebound, (size_t)required);
	if (statusReturn != NULL) {
	    *statusReturn = BrowserLookupStatus(required, sym);
	}
	return required;
    }
    if (BrowserIsUnicodeKeySym(sym)) {
	codepoint = ((unsigned int)sym & 0x00ffffffU);
	required = BrowserUtf8CodepointLength(codepoint);
    } else if (BrowserLatin1FromKeySym(sym, &latin1)) {
	if ((event != NULL) && (event->state & ControlMask)) {
	    latin1 = BrowserApplyControlModifier(latin1);
	}
	codepoint = (unsigned int)latin1;
	required = BrowserUtf8CodepointLength(codepoint);
    }
    if (required <= 0) {
	if (statusReturn != NULL) {
	    *statusReturn = BrowserLookupStatus(0, sym);
	}
	return 0;
    }
    if ((buffer == NULL) || (bytes < required)) {
	if (statusReturn != NULL) {
	    *statusReturn = XBufferOverflow;
	}
	return required;
    }
    length = BrowserUtf8FromCodepoint(codepoint, buffer, bytes);
    if (statusReturn != NULL) {
	*statusReturn = BrowserLookupStatus(length, sym);
    }
    return length;
}

int
BrowserIsSyntheticKeyEvent(
    XKeyPressedEvent *event)
{
    if ((event == NULL)
	    || ((event->type != KeyPress) && (event->type != KeyRelease))) {
	return 0;
    }
    if ((event->serial == 0) || (event->root != None)) {
	return 0;
    }
    return (event->time == CurrentTime) || (event->x_root == -1)
	    || (event->y_root == -1);
}

int
BrowserICAllowsLookup(
    XIC inputContext,
    XKeyPressedEvent *event)
{
    XEvent eventCopy;
    Window focusWindow;
    long eventMask;

    if (inputContext == NULL) {
	return 1;
    }
    if ((event != NULL)
	    && (event->send_event || BrowserIsSyntheticKeyEvent(event))) {
	return 1;
    }
    if (event == NULL) {
	return 0;
    }
    memset(&eventCopy, 0, sizeof(eventCopy));
    eventCopy.xkey = *event;
    eventMask = BrowserEventMask(&eventCopy);
    if ((eventMask == NoEventMask)
	    || ((inputContext->filterEvents & eventMask) == 0)) {
	return 0;
    }
    focusWindow = (inputContext->focusWindow != None)
	    ? inputContext->focusWindow : inputContext->clientWindow;
    if ((event->window == None) || (focusWindow == None)) {
	return 0;
    }
    /* Lookup operates on a previously delivered event. Its IC may have
     * lost the keyboard focus by the time the client consumes that event. */
    if (event->window == focusWindow) {
	return 1;
    }
    if ((event->type == KeyPress) || (event->type == KeyRelease)) {
	Window grabWindow = x11wasm_browserDisplay.keyboardGrabWindow;

	if (!BrowserWindowCanReceiveEvents(grabWindow)) {
	    grabWindow = BrowserGetGrabWindow();
	}
	if (BrowserWindowCanReceiveEvents(grabWindow)
		&& (event->window == grabWindow)) {
	    return (event->window == focusWindow)
		    || (inputContext->focused
			    && (x11wasm_focusedInputContext == inputContext));
	}
    }
    return 0;
}

int
BrowserIMSupportsStyle(
    XIM inputMethod,
    XIMStyle style)
{
    unsigned short i;

    if (inputMethod == NULL) {
	return 0;
    }
    for (i = 0; i < inputMethod->styleCount; i++) {
	if (inputMethod->styles[i] == style) {
	    return 1;
	}
    }
    return 0;
}

Window
BrowserInputContextWindow(
    XIC inputContext)
{
    if (inputContext == NULL) {
	return None;
    }
    return (inputContext->focusWindow != None)
	    ? inputContext->focusWindow : inputContext->clientWindow;
}

void
BrowserSyncInputContext(
    XIC inputContext)
{
    int hasSpot = 0;
    int spotRootX = 0;
    int spotRootY = 0;
    int fontPixelSize = 14;
    const char *fontFamily = "sans-serif";
    XFontSet fontSet;
    Window window;

    if ((inputContext == NULL) || !inputContext->focused
	    || (x11wasm_focusedInputContext != inputContext)) {
	return;
    }
    window = BrowserInputContextWindow(inputContext);
    if ((window == None) || (BrowserWindowResource(window) == NULL)) {
	(void)X11WasmJsSetInputContext(1, 0, 0, 0, 0, 0,
		0, 0, 14, "sans-serif", 0, 0xffffffUL);
	return;
    }
    hasSpot = inputContext->preedit.hasSpotLocation
	    && ((inputContext->inputStyle & XIMPreeditPosition) != 0);
    if (hasSpot) {
	BrowserWindowRootOffset(window, &spotRootX, &spotRootY);
	spotRootX += inputContext->preedit.spotLocation.x;
	spotRootY += inputContext->preedit.spotLocation.y;
    }
    fontSet = inputContext->preedit.hasFontSet
	    ? inputContext->preedit.fontSet : NULL;
    if ((fontSet != NULL) && (fontSet->fontStruct != NULL)) {
	X11WasmResource *fontPtr = X11WasmFindResource(fontSet->fontStruct->fid);

	if ((fontPtr != NULL) && (fontPtr->type == X11_WASM_RESOURCE_FONT)) {
	    fontPixelSize = fontPtr->fontPixelSize;
	    fontFamily = fontPtr->fontFamily;
	}
    }
    (void)X11WasmJsSetInputContext(1, BrowserJsXId(window), hasSpot,
	    spotRootX, spotRootY, (unsigned int)(uintptr_t)inputContext,
	    inputContext->preedit.spotLocation.x,
	    inputContext->preedit.spotLocation.y, fontPixelSize, fontFamily,
	    inputContext->preedit.hasForeground
		    ? inputContext->preedit.foreground : 0,
	    inputContext->preedit.hasBackground
		    ? inputContext->preedit.background : 0xffffffUL);
}

void
BrowserClearInputContext(
    void)
{
    (void)X11WasmJsSetInputContext(0, 0, 0, 0, 0, 0,
	    0, 0, 14, "sans-serif", 0, 0xffffffUL);
}
