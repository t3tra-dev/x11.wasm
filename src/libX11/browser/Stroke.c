#include "browser/Drawing.h"
#include <math.h>
#include <float.h>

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

int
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

int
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

int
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
    if (!BrowserResolveDrawableGC(displayPtr, resourcePtr, drawable,
	    &gc, requestCode)) {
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

int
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
    if (!BrowserResolveDrawableGC(displayPtr, resourcePtr, drawable,
	    &gc, requestCode)) {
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
