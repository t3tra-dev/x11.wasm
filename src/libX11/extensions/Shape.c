#include "XlibInt.h"
#include <sys/param.h>
#include <X11/Xmd.h>
#include <X11/extensions/shape.h>
#include <X11/extensions/shapeproto.h>

/* Convert a rectangle list to non-overlapping YX bands. Only rectangles
 * crossing the current band take part in its horizontal sweep. */
typedef struct {
    int y, left, right, bottom, operand;
} ShapeBox;

typedef struct { int x, operand, step; } ShapeEdge;

typedef struct {
    XRectangle *rects;
    size_t count, capacity;
} ShapeRectangles;

static int CompareBoxes(const void *a, const void *b)
{
    const ShapeBox *one = a, *two = b;
    return one->y - two->y;
}

static int CompareEdges(const void *a, const void *b)
{
    const ShapeEdge *one = a, *two = b;
    return one->x - two->x;
}

static int AppendRectangle(ShapeRectangles *out, int left, int top, int right, int bottom)
{
    if (out->count == out->capacity) {
        if (out->capacity > SIZE_MAX / 2 / sizeof(*out->rects) ||
                out->capacity > INT_MAX / 2)
            return 0;
        size_t capacity = out->capacity ? 2 * out->capacity : 8;
        XRectangle *rects = realloc(out->rects, capacity * sizeof(*rects));
        if (!rects) return 0;
        out->rects = rects;
        out->capacity = capacity;
    }
    BrowserSetRectangleBounds(&out->rects[out->count++], left, top, right, bottom);
    return 1;
}

static void CoalesceBand(ShapeRectangles *out, size_t *previous, size_t start)
{
    size_t n = out->count - start;
    if (!n) return;
    if (start - *previous == n) {
        XRectangle *above = &out->rects[*previous], *below = &out->rects[start];
        int height = above->height + below->height;
        if ((int)above->y + above->height == below->y && height <= USHRT_MAX) {
            size_t i = 0;
            while (i < n && above[i].x == below[i].x && above[i].width == below[i].width) ++i;
            if (i == n) {
                for (i = 0; i < n; ++i) above[i].height = height;
                out->count = start;
                return;
            }
        }
    }
    *previous = start;
}

static Region TakeRectangles(ShapeRectangles *out)
{
    X11WasmRegion *region = (X11WasmRegion *)XCreateRegion();
    region->rects = out->rects;
    region->rectCount = (int)out->count;
    for (size_t i = 0; i < out->count; ++i)
        BrowserUnionRectangle(&region->extents, &region->empty, &out->rects[i]);
    return (Region)region;
}

static int ShapeIncludes(int op, int dest, int src)
{
    switch (op) {
    case ShapeSet: return src != 0;
    case ShapeUnion: return dest || src;
    case ShapeIntersect: return dest && src;
    case ShapeSubtract: return dest && !src;
    case ShapeInvert: return src && !dest;
    default: return 0;
    }
}

/* Operations on overlapping (or unordered) input rectangles return an
 * ordered YXBanded decomposition. Apply the source offset before clipping
 * its edges to the signed 16-bit coordinate space of server regions. */
static Region CombineRegions(int op, const XRectangle *dest, int destCount,
        const XRectangle *src, int srcCount, int dx, int dy)
{
    ShapeRectangles out = {0};
    if (op == ShapeSet) destCount = 0;
    size_t count = (size_t)destCount + srcCount;
    if (!count) return TakeRectangles(&out);
    if (count > INT_MAX / 2 || count > SIZE_MAX / (2 * sizeof(ShapeEdge))) return NULL;
    ShapeBox *boxes = malloc(count * sizeof(*boxes));
    ShapeBox **active = malloc(count * sizeof(*active));
    ShapeEdge *edges = malloc(2 * count * sizeof(*edges));
    Region result = NULL;
    if (!boxes || !active || !edges) goto done;
    int total = 0;
    for (int i = 0; i < (int)count; ++i) {
        int operand = i >= destCount;
        const XRectangle *r = operand ? &src[i - destCount] : &dest[i];
        int left = r->x + (operand ? dx : 0), top = r->y + (operand ? dy : 0);
        int right = MIN(SHRT_MAX, left + r->width);
        int bottom = MIN(SHRT_MAX, top + r->height);
        left = MAX(SHRT_MIN, left);
        top = MAX(SHRT_MIN, top);
        if (left < right && top < bottom)
            boxes[total++] = (ShapeBox){top, left, right, bottom, operand};
    }
    qsort(boxes, total, sizeof(*boxes), CompareBoxes);
    int next = 0, used = 0, y = total ? boxes[0].y : 0;
    size_t previous = 0;
    while (used || next < total) {
        while (next < total && boxes[next].y == y) active[used++] = &boxes[next++];
        int bottom = next < total ? boxes[next].y : INT_MAX;
        for (int i = 0; i < used; ++i) {
            const ShapeBox *box = active[i];
            edges[2 * i] = (ShapeEdge){box->left, box->operand, 1};
            edges[2 * i + 1] = (ShapeEdge){box->right, box->operand, -1};
            bottom = MIN(bottom, box->bottom);
        }
        qsort(edges, 2 * used, sizeof(*edges), CompareEdges);
        size_t start = out.count;
        int covered[2] = {0}, left = 0, inside = 0;
        for (int i = 0; i < 2 * used;) {
            int x = edges[i].x;
            do {
                covered[edges[i].operand] += edges[i].step;
                ++i;
            } while (i < 2 * used && edges[i].x == x);
            int after = ShapeIncludes(op, covered[0], covered[1]);
            if (!inside && after) left = x;
            if (inside && !after && !AppendRectangle(&out, left, y, x, bottom)) goto done;
            inside = after;
        }
        CoalesceBand(&out, &previous, start);
        for (int i = used; i-- > 0;) {
            if (active[i]->bottom == bottom) active[i] = active[--used];
        }
        y = used || next == total ? bottom : boxes[next].y;
    }
    result = TakeRectangles(&out);
done:
    if (!result) free(out.rects);
    free(edges);
    free(active);
    free(boxes);
    return result;
}

typedef struct BrowserShapeSelection {
    BrowserClient *client;
    struct BrowserShapeSelection *next;
} BrowserShapeSelection;

static void ShapeError(Display *display, int code, XID value, int minor)
{
    BrowserReportXError(display, code, value, X11_WASM_SHAPE_MAJOR_OPCODE, minor);
}

static X11WasmResource *ShapeWindow(Display *display, Window id, int minor)
{
    X11WasmResource *w = BrowserWindowResource(id);
    if (!w) ShapeError(display, BadWindow, id, minor);
    return w;
}

static int CheckKind(Display *display, X11WasmResource *w, int kind, int minor)
{
    if (kind < ShapeBounding || kind > ShapeInput) {
        ShapeError(display, BadValue, kind, minor);
        return 0;
    }
    if (kind == ShapeClip && w->c_class == InputOnly) {
        ShapeError(display, BadMatch, w->id, minor);
        return 0;
    }
    return 1;
}

static X11WasmResource *Destination(Display *display, Window id, int kind, int op, int minor)
{
    BrowserFlushPixmapRequests(display);
    X11WasmResource *w = ShapeWindow(display, id, minor);
    if (!w || !CheckKind(display, w, kind, minor)) return NULL;
    if (op < ShapeSet || op > ShapeInvert) {
        ShapeError(display, BadValue, op, minor);
        return NULL;
    }
    return w;
}

static XRectangle DefaultRectangle(X11WasmResource *w, int kind)
{
    int b = kind == ShapeClip ? 0 : w->borderWidth;
    XRectangle rect;
    BrowserSetRectangleBounds(&rect, -b, -b, (int)w->width + b, (int)w->height + b);
    return rect;
}

static XRectangle ShapeExtents(X11WasmResource *w, int kind)
{
    return w->clientShape[kind] ? w->clientShape[kind]->extents : DefaultRectangle(w, kind);
}

static const XRectangle *ClientRectangles(X11WasmResource *w, int kind,
        XRectangle *fallback, int *count)
{
    Region region = w->clientShape[kind];
    if (region) {
        *count = region->rectCount;
        return region->rects;
    }
    *fallback = DefaultRectangle(w, kind);
    *count = 1;
    return fallback;
}

Region BrowserEffectiveShape(X11WasmResource *w, int kind)
{
    XRectangle geometry = DefaultRectangle(w, kind);
    Region region = XCreateRegion();
    XUnionRectWithRegion(&geometry, region, region);
    if (w->clientShape[ShapeBounding])
        XIntersectRegion(region, w->clientShape[ShapeBounding], region);
    if (kind != ShapeBounding && w->clientShape[kind])
        XIntersectRegion(region, w->clientShape[kind], region);
    return region;
}

static void ShapeChanged(X11WasmResource *w, int kind)
{
    BrowserWindowShapeChanged(w, kind);
    XEvent event;
    BrowserSetCommonEventFields(&event, X11_WASM_SHAPE_EVENT_BASE + ShapeNotify, w->id, CurrentTime);
    XShapeEvent *shape = (XShapeEvent *)&event;
    XRectangle extents = ShapeExtents(w, kind);
    shape->kind = kind;
    shape->x = extents.x;
    shape->y = extents.y;
    shape->width = extents.width;
    shape->height = extents.height;
    shape->time = BrowserSelectionEventTime(CurrentTime);
    shape->shaped = w->clientShape[kind] != NULL;
    for (BrowserShapeSelection *s = w->shapeSelections; s; s = s->next)
        BrowserEnqueue(s->client, &event, 0, 0);
}

static void SetShape(X11WasmResource *w, int kind, Region region)
{
    X11WasmResource *parent = BrowserWindowParentResource(w);
    X11WasmResource *scope = parent ? parent : w;
    BrowserVisibilitySnapshot before;
    int visible = kind != ShapeInput && BrowserResourceIsVisible(w) && w->c_class != InputOnly;
    if (visible) BrowserCaptureVisibilitySnapshot(scope, &before);
    XDestroyRegion(w->clientShape[kind]);
    w->clientShape[kind] = region;
    ShapeChanged(w, kind);
    if (visible) {
        BrowserQueueNewlyVisibleExposes(scope, &before, None);
        BrowserFreeVisibilitySnapshot(&before);
    }
}

static void ApplyRectangles(Display *display, X11WasmResource *w, int kind, int op,
        int x, int y, const XRectangle *rects, int count, int minor)
{
    XRectangle fallback;
    int n;
    const XRectangle *dest = ClientRectangles(w, kind, &fallback, &n);
    Region region = CombineRegions(op, dest, n, rects, count, (int16_t)x, (int16_t)y);
    if (region) SetShape(w, kind, region);
    else ShapeError(display, BadAlloc, 0, minor);
}

Bool XShapeQueryExtension(Display *display, int *eventBase, int *errorBase)
{
    return XQueryExtension(display, SHAPENAME, NULL, eventBase, errorBase);
}

Status XShapeQueryVersion(Display *display, int *major, int *minor)
{
    BrowserFlushPixmapRequests(display);
    if (major) *major = SHAPE_MAJOR_VERSION;
    if (minor) *minor = SHAPE_MINOR_VERSION;
    return True;
}

void XShapeCombineRectangles(Display *display, Window id, int kind, int x, int y,
        XRectangle *rects, int count, int op, int ordering)
{
    X11WasmResource *w = Destination(display, id, kind, op, X_ShapeRectangles);
    if (!w) return;
    if (ordering < Unsorted || ordering > YXBanded || count < 0 || (count && !rects)) {
        ShapeError(display, BadValue, ordering, X_ShapeRectangles);
        return;
    }
    ApplyRectangles(display, w, kind, op, x, y, rects, count, X_ShapeRectangles);
}

void XShapeCombineRegion(Display *display, Window w, int kind, int x, int y, Region region, int op)
{
    XShapeCombineRectangles(display, w, kind, x, y, region ? region->rects : NULL,
            region ? region->rectCount : 0, op, Unsorted);
}

static int SameScreen(Display *d, X11WasmResource *a, X11WasmResource *b)
{
    Window rootA, rootB;
    XGetGeometry(d, a->id, &rootA, NULL, NULL, NULL, NULL, NULL, NULL);
    XGetGeometry(d, b->id, &rootB, NULL, NULL, NULL, NULL, NULL, NULL);
    return rootA == rootB;
}

void XShapeCombineMask(Display *display, Window id, int kind, int x, int y, Pixmap mask, int op)
{
    X11WasmResource *w = Destination(display, id, kind, op, X_ShapeMask);
    if (!w) return;
    if (mask == None) {
        if (w->clientShape[kind]) SetShape(w, kind, NULL);
        return;
    }
    X11WasmResource *p = BrowserFindServerResource(mask);
    if (!p || p->type != X11_WASM_RESOURCE_PIXMAP) {
        ShapeError(display, BadPixmap, mask, X_ShapeMask);
        return;
    }
    if (p->depth != 1 || !SameScreen(display, w, p)) {
        ShapeError(display, BadMatch, mask, X_ShapeMask);
        return;
    }
    XImage *image = XGetImage(display, mask, 0, 0, p->width, p->height, 1, ZPixmap);
    if (!image) {
        ShapeError(display, BadAlloc, 0, X_ShapeMask);
        return;
    }
    ShapeRectangles runs = {0};
    size_t previous = 0;
    for (int row = 0; row < image->height; ++row) {
        size_t start = runs.count;
        for (int col = 0; col < image->width;) {
            if (!XGetPixel(image, col, row)) { ++col; continue; }
            int left = col++;
            while (col < image->width && XGetPixel(image, col, row)) ++col;
            if (!AppendRectangle(&runs, left, row, col, row + 1)) {
                ShapeError(display, BadAlloc, 0, X_ShapeMask);
                goto done;
            }
        }
        CoalesceBand(&runs, &previous, start);
    }
    ApplyRectangles(display, w, kind, op, x, y, runs.rects, (int)runs.count, X_ShapeMask);
done:
    free(runs.rects);
    XDestroyImage(image);
}

void XShapeCombineShape(Display *display, Window id, int kind, int x, int y,
        Window source, int sourceKind, int op)
{
    X11WasmResource *w = Destination(display, id, kind, op, X_ShapeCombine);
    if (!w) return;
    X11WasmResource *src = ShapeWindow(display, source, X_ShapeCombine);
    if (!src || !CheckKind(display, src, sourceKind, X_ShapeCombine)) return;
    if (!SameScreen(display, w, src)) {
        ShapeError(display, BadMatch, source, X_ShapeCombine);
        return;
    }
    XRectangle fallback;
    int n;
    const XRectangle *rects = ClientRectangles(src, sourceKind, &fallback, &n);
    ApplyRectangles(display, w, kind, op, x, y, rects, n, X_ShapeCombine);
}

void XShapeOffsetShape(Display *display, Window id, int kind, int x, int y)
{
    X11WasmResource *w = ShapeWindow(display, id, X_ShapeOffset);
    if (!w || !CheckKind(display, w, kind, X_ShapeOffset)) return;
    Region src = w->clientShape[kind];
    if (src)
        ApplyRectangles(display, w, kind, ShapeSet, x, y, src->rects, src->rectCount, X_ShapeOffset);
    else
        ShapeChanged(w, kind);
}

Status XShapeQueryExtents(Display *display, Window id, Bool *boundingShaped,
        int *bx, int *by, unsigned *bw, unsigned *bh, Bool *clipShaped,
        int *cx, int *cy, unsigned *cw, unsigned *ch)
{
    BrowserFlushPixmapRequests(display);
    X11WasmResource *w = ShapeWindow(display, id, X_ShapeQueryExtents);
    if (!w) return False;
    XRectangle bounding = ShapeExtents(w, ShapeBounding);
    XRectangle clip = ShapeExtents(w, ShapeClip);
    if (boundingShaped) *boundingShaped = w->clientShape[ShapeBounding] != NULL;
    if (clipShaped) *clipShaped = w->clientShape[ShapeClip] != NULL;
    if (bx) *bx = bounding.x;
    if (by) *by = bounding.y;
    if (bw) *bw = bounding.width;
    if (bh) *bh = bounding.height;
    if (cx) *cx = clip.x;
    if (cy) *cy = clip.y;
    if (cw) *cw = clip.width;
    if (ch) *ch = clip.height;
    return True;
}

static BrowserShapeSelection **FindSelection(X11WasmResource *w, BrowserClient *client)
{
    BrowserShapeSelection **s = &w->shapeSelections;
    while (*s && (*s)->client != client) s = &(*s)->next;
    return s;
}

void BrowserForgetShapeSelection(X11WasmResource *w, BrowserClient *client)
{
    BrowserShapeSelection **s = FindSelection(w, client);
    if (*s) {
        BrowserShapeSelection *old = *s;
        *s = old->next;
        free(old);
    }
}

void BrowserFreeWindowShapes(X11WasmResource *w)
{
    for (int kind = ShapeBounding; kind <= ShapeInput; ++kind)
        XDestroyRegion(w->clientShape[kind]);
    while (w->shapeSelections)
        BrowserForgetShapeSelection(w, w->shapeSelections->client);
}

void XShapeSelectInput(Display *display, Window id, unsigned long mask)
{
    BrowserFlushPixmapRequests(display);
    X11WasmResource *w = ShapeWindow(display, id, X_ShapeSelectInput);
    if (!w) return;
    BrowserClient *client = BrowserClientForDisplay(display);
    if (!client) return;
    if (!(mask & ShapeNotifyMask)) {
        BrowserForgetShapeSelection(w, client);
        return;
    }
    BrowserShapeSelection **s = FindSelection(w, client);
    if (!*s) {
        *s = calloc(1, sizeof(**s));
        if (!*s) {
            ShapeError(display, BadAlloc, 0, X_ShapeSelectInput);
            return;
        }
        (*s)->client = client;
    }
}

unsigned long XShapeInputSelected(Display *display, Window id)
{
    BrowserFlushPixmapRequests(display);
    X11WasmResource *w = ShapeWindow(display, id, X_ShapeInputSelected);
    return w && *FindSelection(w, BrowserClientForDisplay(display)) ? ShapeNotifyMask : 0;
}

XRectangle *XShapeGetRectangles(Display *display, Window id, int kind, int *count, int *ordering)
{
    BrowserFlushPixmapRequests(display);
    X11WasmResource *w = ShapeWindow(display, id, X_ShapeGetRectangles);
    if (!w || !CheckKind(display, w, kind, X_ShapeGetRectangles)) return NULL;
    XRectangle fallback;
    int n;
    const XRectangle *rects = ClientRectangles(w, kind, &fallback, &n);
    XRectangle *copy = n ? malloc((size_t)n * sizeof(*copy)) : NULL;
    if (n && !copy) {
        ShapeError(display, BadAlloc, 0, X_ShapeGetRectangles);
        return NULL;
    }
    if (n) memcpy(copy, rects, (size_t)n * sizeof(*copy));
    if (count) *count = n;
    if (ordering) *ordering = YXBanded;
    return copy;
}
