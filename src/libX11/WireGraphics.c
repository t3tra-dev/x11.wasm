#include "WireInt.h"

static GC LookupGC(X11WasmWire *w, uint32_t id)
{
    X11WasmTrackedGC *g = BrowserTrackedGCForGContext(id);
    if (g)
        return g->gc;
    if (id == x11wasm_browserDisplay.defaultGCContext)
        return x11wasm_browserDisplay.screen.default_gc;
    WireError(w, BadGC, id);
    return NULL;
}

static void GCRequest(X11WasmWire *w, const unsigned char *p, size_t n)
{
    Display *d = w->display;
    if (p[0] == X_CreateGC || p[0] == X_ChangeGC) {
        int create = p[0] == X_CreateGC;
        unsigned off = create ? 12 : 8;
        uint32_t mask = U32(off), v[23];
        if (!WireValues(w, p, n, off + 4, mask, 23, v))
            return;
        XGCValues a = {0};
        a.function = v[0];
        a.plane_mask = v[1];
        a.foreground = v[2];
        a.background = v[3];
        a.line_width = v[4];
        a.line_style = v[5];
        a.cap_style = v[6];
        a.join_style = v[7];
        a.fill_style = v[8];
        a.fill_rule = v[9];
        a.tile = v[10];
        a.stipple = v[11];
        a.ts_x_origin = (int16_t)v[12];
        a.ts_y_origin = (int16_t)v[13];
        a.font = v[14];
        a.subwindow_mode = v[15];
        a.graphics_exposures = v[16];
        a.clip_x_origin = (int16_t)v[17];
        a.clip_y_origin = (int16_t)v[18];
        a.clip_mask = v[19];
        a.dash_offset = v[20];
        a.dashes = v[21];
        a.arc_mode = v[22];
        if (create) {
            if (WireNewID(w, U32(4)))
                XCreateGC(d, U32(8), mask, &a);
        } else {
            GC gc = LookupGC(w, U32(4));
            if (gc)
                XChangeGC(d, gc, mask, &a);
        }
        return;
    }
    GC gc = LookupGC(w, U32(4));
    if (!gc)
        return;
    switch (p[0]) {
    case X_CopyGC: {
        GC dest = LookupGC(w, U32(8));
        if (dest)
            XCopyGC(d, gc, U32(12), dest);
        break;
    }
    case X_SetDashes:
        if (WireTail(w, n, 12, U16(10), 1))
            XSetDashes(d, gc, U16(8), (const char *)p + 12, U16(10));
        break;
    case X_SetClipRectangles: {
        unsigned count = (n - 12) / 8;
        if (!WireTail(w, n, 12, count, 8))
            break;
        XRectangle *rects = ckalloc(count * sizeof(*rects));
        for (unsigned i = 0; i < count; i++) {
            size_t off = 12 + 8 * i;
            rects[i] = (XRectangle){I16(off), I16(off + 2), U16(off + 4), U16(off + 6)};
        }
        XSetClipRectangles(d, gc, I16(8), I16(10), rects, count, p[1]);
        free(rects);
        break;
    }
    case X_FreeGC:
        XFreeGC(d, gc);
        break;
    }
}

static void ShapeRequest(X11WasmWire *w, const unsigned char *p, size_t n, GC gc)
{
    Display *d = w->display;
    Drawable id = U32(4);
    size_t off = p[0] == X_FillPoly ? 16 : 12;
    unsigned stride = 4;
    switch (p[0]) {
    case X_PolySegment:
    case X_PolyRectangle:
    case X_PolyFillRectangle:
        stride = 8;
        break;
    case X_PolyArc:
    case X_PolyFillArc:
        stride = 12;
        break;
    }
    int count = (n - off) / stride;
    if (!WireTail(w, n, off, count, stride))
        return;
    /* These Xlib shape records consist entirely of 16-bit coordinates. */
    uint16_t *native = ckalloc(n - off);
    for (size_t i = 0; i < (n - off) / 2; i++)
        native[i] = U16(off + 2 * i);
    switch (p[0]) {
    case X_PolyPoint:
        XDrawPoints(d, id, gc, (XPoint *)native, count, p[1]);
        break;
    case X_PolyLine:
        XDrawLines(d, id, gc, (XPoint *)native, count, p[1]);
        break;
    case X_PolySegment:
        XDrawSegments(d, id, gc, (XSegment *)native, count);
        break;
    case X_PolyRectangle:
        XDrawRectangles(d, id, gc, (XRectangle *)native, count);
        break;
    case X_PolyFillRectangle:
        XFillRectangles(d, id, gc, (XRectangle *)native, count);
        break;
    case X_PolyArc:
        XDrawArcs(d, id, gc, (XArc *)native, count);
        break;
    case X_PolyFillArc:
        XFillArcs(d, id, gc, (XArc *)native, count);
        break;
    case X_FillPoly:
        XFillPolygon(d, id, gc, (XPoint *)native, count, p[12], p[13]);
        break;
    }
    free(native);
}

static void TextRequest(X11WasmWire *w, const unsigned char *p, size_t n, GC gc)
{
    Display *d = w->display;
    int wide = p[0] == X_PolyText16 || p[0] == X_ImageText16;
    int x = I16(12), y = I16(14);
    if (p[0] == X_ImageText8 || p[0] == X_ImageText16) {
        if (!WireTail(w, n, 16, p[1], wide ? 2 : 1))
            return;
        if (wide)
            XDrawImageString16(d, U32(4), gc, x, y, (const XChar2b *)p + 8, p[1]);
        else
            XDrawImageString(d, U32(4), gc, x, y, (const char *)p + 16, p[1]);
        return;
    }
    size_t off = 16, count = 0;
    /* A font change encodes its XID most-significant byte first, independent
     * of the client's byte order. Trailing alignment bytes are not items. */
    XTextItem *items = ckalloc(((n - off) / 2 + 1) * sizeof(*items));
    XTextItem16 *items16 = wide ? ckalloc(((n - off) / 2 + 1) * sizeof(*items16)) : NULL;
    Font font = None;
    while (off + 1 < n) {
        unsigned length = p[off++];
        if (length == 255) {
            if (n - off < 4) {
                WireError(w, BadLength, 0);
                break;
            }
            font = ((uint32_t)p[off] << 24) | ((uint32_t)p[off + 1] << 16) |
                   ((uint32_t)p[off + 2] << 8) | p[off + 3];
            off += 4;
            continue;
        }
        int delta = (int8_t)p[off++];
        size_t bytes = length * (wide ? 2u : 1u);
        if (bytes > n - off) {
            WireError(w, BadLength, 0);
            break;
        }
        if (wide)
            items16[count] = (XTextItem16){(XChar2b *)(p + off), length, delta, font};
        else
            items[count] = (XTextItem){(char *)p + off, length, delta, font};
        count++;
        off += bytes;
        font = None;
    }
    if (!w->requestError) {
        if (wide)
            XDrawText16(d, U32(4), gc, x, y, items16, count);
        else
            XDrawText(d, U32(4), gc, x, y, items, count);
        if (font)
            XSetFont(d, gc, font);
    }
    free(items16);
    free(items);
}

static void ImageRequest(X11WasmWire *w, const unsigned char *p, size_t n)
{
    Display *d = w->display;
    if (p[0] == X_GetImage) {
        Drawable drawable = U32(4);
        X11WasmResource *r = BrowserDrawableResourceOrError(&d, drawable, X_GetImage);
        if (!r)
            return;
        unsigned width = U16(12), height = U16(14);
        if (p[1] == XYPixmap && !(U32(16) & BrowserDepthPlaneMask(r->depth))) {
            if (!width || !height) {
                WireError(w, BadValue, 0);
                return;
            }
            if (!BrowserGetImageDrawableMatches(&d, r, drawable, I16(8), I16(10), width, height))
                return;
            unsigned char *reply = WireReply(w, 0);
            if (reply) {
                reply[1] = r->depth;
                PUT32(8,
                      r->type == X11_WASM_RESOURCE_WINDOW ? DefaultVisual(d, 0)->visualid : None);
            }
            return;
        }
        if ((uint64_t)width * height * 4 > INT_MAX) {
            WireError(w, BadAlloc, 0);
            return;
        }
        XImage *image = XGetImage(d, U32(4), I16(8), I16(10), U16(12), U16(14), U32(16), p[1]);
        if (!image) {
            if (!w->requestError)
                WireError(w, BadMatch, 0);
            return;
        }
        size_t planes = p[1] == XYPixmap ? (size_t)image->depth : 1;
        size_t len = (size_t)image->bytes_per_line * image->height * planes;
        unsigned char *reply = WireReply(w, len);
        if (reply) {
            reply[1] = r->depth;
            PUT32(8,
                  r && r->type == X11_WASM_RESOURCE_WINDOW ? DefaultVisual(d, 0)->visualid : None);
            if (len)
                memcpy(reply + 32, image->data, len);
        }
        XDestroyImage(image);
        return;
    }
    GC gc = LookupGC(w, U32(8));
    if (!gc)
        return;
    unsigned width = U16(12), height = U16(14), depth = p[21], left = p[20];
    if (p[1] > ZPixmap || (p[1] == ZPixmap ? left != 0 : left >= 32)) {
        WireError(w, BadValue, left);
        return;
    }
    if ((depth != 1 && depth != 24) || (p[1] == XYBitmap && depth != 1)) {
        WireError(w, BadMatch, 0);
        return;
    }
    size_t bits = width * (p[1] == ZPixmap && depth == 24 ? 32u : 1u) + left;
    size_t stride = ((bits + 31) / 32) * 4;
    size_t lines = (size_t)height * (p[1] == XYPixmap ? depth : 1);
    if (!stride || !lines || !WireTail(w, n, 24, lines, stride))
        return;
    XImage *image = XCreateImage(d, DefaultVisual(d, 0), depth, p[1], left, (char *)p + 24, width,
                                 height, 32, stride);
    if (!image) {
        WireError(w, BadMatch, 0);
        return;
    }
    XPutImage(d, U32(4), gc, image, 0, 0, I16(16), I16(18), width, height);
    image->data = NULL;
    XDestroyImage(image);
}

void WireGraphics(X11WasmWire *w, const unsigned char *p, size_t n)
{
    Display *d = w->display;
    if (p[0] <= X_GetFontPath) {
        WireFonts(w, p, n);
        return;
    }
    if (p[0] >= X_CreateColormap) {
        WireColors(w, p, n);
        return;
    }
    if (p[0] >= X_CreateGC && p[0] <= X_FreeGC) {
        GCRequest(w, p, n);
        return;
    }
    switch (p[0]) {
    case X_CreatePixmap:
        if (WireNewID(w, U32(4)))
            XCreatePixmap(d, U32(8), U16(12), U16(14), p[1]);
        return;
    case X_FreePixmap:
        XFreePixmap(d, U32(4));
        return;
    case X_ClearArea:
        XClearArea(d, U32(4), I16(8), I16(10), U16(12), U16(14), p[1]);
        return;
    case X_CopyArea:
    case X_CopyPlane: {
        GC gc = LookupGC(w, U32(12));
        if (!gc)
            return;
        if (p[0] == X_CopyArea)
            XCopyArea(d, U32(4), U32(8), gc, I16(16), I16(18), U16(24), U16(26), I16(20), I16(22));
        else
            XCopyPlane(d, U32(4), U32(8), gc, I16(16), I16(18), U16(24), U16(26), I16(20), I16(22),
                       U32(28));
        return;
    }
    case X_PutImage:
    case X_GetImage:
        ImageRequest(w, p, n);
        return;
    default: {
        GC gc = LookupGC(w, U32(8));
        if (!gc)
            return;
        if (p[0] <= X_PolyFillArc)
            ShapeRequest(w, p, n, gc);
        else
            TextRequest(w, p, n, gc);
    }
    }
}
