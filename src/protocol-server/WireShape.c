#include "WireInt.h"
#include <X11/extensions/shape.h>
#include <X11/extensions/shapeproto.h>

static void PutRectangle(X11WasmWire *w, unsigned char *p, const XRectangle *rect)
{
    WirePut16(w, p, rect->x);
    WirePut16(w, p + 2, rect->y);
    WirePut16(w, p + 4, rect->width);
    WirePut16(w, p + 6, rect->height);
}

void WireShape(X11WasmWire *w, const unsigned char *p, size_t n)
{
    static const unsigned char header[] = {
        [X_ShapeQueryVersion] = sz_xShapeQueryVersionReq,
        [X_ShapeRectangles] = sz_xShapeRectanglesReq,
        [X_ShapeMask] = sz_xShapeMaskReq,
        [X_ShapeCombine] = sz_xShapeCombineReq,
        [X_ShapeOffset] = sz_xShapeOffsetReq,
        [X_ShapeQueryExtents] = sz_xShapeQueryExtentsReq,
        [X_ShapeSelectInput] = sz_xShapeSelectInputReq,
        [X_ShapeInputSelected] = sz_xShapeInputSelectedReq,
        [X_ShapeGetRectangles] = sz_xShapeGetRectanglesReq,
    };
    unsigned minor = p[1];
    if (minor >= sizeof(header)) {
        WireError(w, BadRequest, 0);
        return;
    }
    if (n < header[minor] || (minor == X_ShapeRectangles
            ? (n - header[minor]) % sz_xRectangle != 0 : n != header[minor])) {
        WireError(w, BadLength, 0);
        return;
    }
    Display *d = w->display;
    unsigned char *reply;
    switch (minor) {
    case X_ShapeQueryVersion: {
        int major, version;
        if (XShapeQueryVersion(d, &major, &version) && (reply = WireReply(w, 0))) {
            PUT16(8, major);
            PUT16(10, version);
        }
        return;
    }
    case X_ShapeRectangles: {
        int count = (n - header[minor]) / sz_xRectangle;
        XRectangle *rects = count ? malloc(count * sizeof(*rects)) : NULL;
        if (count && !rects) {
            WireError(w, BadAlloc, 0);
            return;
        }
        for (int i = 0; i < count; ++i) {
            size_t pos = header[minor] + i * sz_xRectangle;
            rects[i] = (XRectangle){I16(pos), I16(pos + 2), U16(pos + 4), U16(pos + 6)};
        }
        XShapeCombineRectangles(d, U32(8), p[5], I16(12), I16(14), rects, count, p[4], p[6]);
        free(rects);
        return;
    }
    case X_ShapeMask:
        XShapeCombineMask(d, U32(8), p[5], I16(12), I16(14), U32(16), p[4]);
        return;
    case X_ShapeCombine:
        XShapeCombineShape(d, U32(8), p[5], I16(12), I16(14), U32(16), p[6], p[4]);
        return;
    case X_ShapeOffset:
        XShapeOffsetShape(d, U32(8), p[4], I16(12), I16(14));
        return;
    case X_ShapeQueryExtents: {
        Bool bounding, clip;
        int bx, by, cx, cy;
        unsigned bw, bh, cw, ch;
        if (XShapeQueryExtents(d, U32(4), &bounding, &bx, &by, &bw, &bh,
                              &clip, &cx, &cy, &cw, &ch) && (reply = WireReply(w, 0))) {
            reply[8] = bounding;
            reply[9] = clip;
            PutRectangle(w, reply + 12, &(XRectangle){bx, by, bw, bh});
            PutRectangle(w, reply + 20, &(XRectangle){cx, cy, cw, ch});
        }
        return;
    }
    case X_ShapeSelectInput:
        if (p[8] > 1)
            WireError(w, BadValue, p[8]);
        else
            XShapeSelectInput(d, U32(4), p[8] ? ShapeNotifyMask : 0);
        return;
    case X_ShapeInputSelected: {
        unsigned long selected = XShapeInputSelected(d, U32(4));
        if ((reply = WireReply(w, 0)))
            reply[1] = (selected & ShapeNotifyMask) != 0;
        return;
    }
    case X_ShapeGetRectangles: {
        int count = 0, ordering = Unsorted;
        XRectangle *rects = XShapeGetRectangles(d, U32(4), p[8], &count, &ordering);
        if ((reply = WireReply(w, (size_t)count * sz_xRectangle))) {
            reply[1] = ordering;
            PUT32(8, count);
            for (int i = 0; i < count; ++i)
                PutRectangle(w, reply + 32 + i * sz_xRectangle, &rects[i]);
        }
        XFree(rects);
        return;
    }
    }
}

void WireShapeEvent(X11WasmWire *w, unsigned char *p, XEvent *event, int encode)
{
    XShapeEvent *shape = (XShapeEvent *)event;
    if (encode) {
        p[1] = shape->kind;
        WirePut32(w, p + 4, shape->window);
        PutRectangle(w, p + 8, &(XRectangle){shape->x, shape->y, shape->width, shape->height});
        WirePut32(w, p + 16, shape->time);
        p[20] = shape->shaped;
    } else {
        shape->kind = p[1];
        shape->window = U32(4);
        shape->x = I16(8);
        shape->y = I16(10);
        shape->width = U16(12);
        shape->height = U16(14);
        shape->time = U32(16);
        shape->shaped = p[20];
    }
}
