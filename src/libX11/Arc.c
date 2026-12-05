#include "ArcInt.h"

void
BrowserArcSpan(ArcRaster *raster, int y, int left, int right)
{
    if ((unsigned)y >= raster->resource->height) return;
    if (left < 0) left = 0;
    if (right > (int)raster->resource->width) right = raster->resource->width;
    if (left >= right) return;
    if (raster->count == raster->capacity) {
        size_t capacity = raster->capacity ? raster->capacity * 2 : 64;
        ArcSpan *spans = ArcReallocate(raster->spans, capacity, sizeof(*spans));
        if (!spans) return;
        raster->spans = spans;
        raster->capacity = capacity;
    }
    raster->spans[raster->count++] = (ArcSpan){y, left, right};
}

void
BrowserArcSpans(ArcRaster *raster, int count, const ArcPoint *points, const int *widths)
{
    for (int i = 0; i < count; ++i)
        BrowserArcSpan(raster, points[i].y, points[i].x, points[i].x + (widths ? widths[i] : 1));
}

static int
CompareArcSpans(const void *lhs, const void *rhs)
{
    const ArcSpan *a = lhs, *b = rhs;
    return a->y != b->y ? a->y - b->y : a->left - b->left;
}

void
BrowserArcFlush(ArcRaster *raster, unsigned long pixel)
{
    if (!raster->count) return;
    qsort(raster->spans, raster->count, sizeof(*raster->spans), CompareArcSpans);
    int left = raster->resource->width, right = 0;
    for (size_t i = 0; i < raster->count;) {
        ArcSpan span = raster->spans[i++];
        while (i < raster->count && raster->spans[i].y == span.y &&
               raster->spans[i].left <= span.right) {
            if (raster->spans[i].right > span.right) span.right = raster->spans[i].right;
            ++i;
        }
        BrowserPaintFilledRectangle(raster->resource, raster->gc, pixel,
                                    span.left, span.y, span.right - span.left, 1);
        if (span.left < left) left = span.left;
        if (span.right > right) right = span.right;
    }
    BrowserMarkResourceDamage(raster->resource, left, raster->spans[0].y, right - left,
                              raster->spans[raster->count - 1].y - raster->spans[0].y + 1);
    raster->count = 0;
}

void
BrowserStrokeArcs(X11WasmResource *resource, GC gc, XArc *arcs, int count)
{
    unsigned char singleDash = gc && gc->dashes ? gc->dashes : 4;
    ArcStyle style = {
        .lineWidth = gc ? gc->line_width : 0,
        .lineStyle = gc ? gc->line_style : LineSolid,
        .capStyle = gc ? gc->cap_style : CapButt,
        .joinStyle = gc ? gc->join_style : JoinMiter,
        .fillStyle = gc ? gc->fill_style : FillSolid,
        .fgPixel = BrowserGCPixel(gc), .bgPixel = gc ? gc->background : 0xffffff,
        .dashOffset = gc ? (unsigned short)gc->dash_offset : 0,
        .dash = &singleDash, .numInDashList = 1
    };
    unsigned char *doubleList = NULL;
    if (style.lineStyle != LineSolid) {
        if (!BrowserGetGCDashes(gc, &style.dash, &style.numInDashList)) {
            style.dash = &singleDash;
            style.numInDashList = 1;
        }
        /* In the protocol an odd-length dash list repeats with the opposite ink. */
        if (style.numInDashList & 1) {
            if (style.numInDashList > INT_MAX / 2) return;
            doubleList = malloc(2 * style.numInDashList);
            if (!doubleList) return;
            memcpy(doubleList, style.dash, style.numInDashList);
            memcpy(doubleList + style.numInDashList, style.dash, style.numInDashList);
            style.dash = doubleList;
            style.numInDashList *= 2;
        }
    }
    BrowserApplyGCStyle(gc);
    BrowserApplyGCClip(gc, resource->id);
    ArcRaster raster = {.resource = resource, .gc = gc};
    if (style.lineWidth)
        BrowserWideArc(&raster, &style, count, arcs);
    else
        BrowserZeroArc(&raster, &style, count, arcs);
    free(raster.spans);
    free(doubleList);
}
