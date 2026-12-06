#ifndef X11WASM_BROWSER_DRAWING_H
#define X11WASM_BROWSER_DRAWING_H

#include "XlibInt.h"

#pragma GCC visibility push(hidden)

typedef void (*PaintShape)(Drawable target, unsigned long pixel, int dx, int dy,
        void *shape);

int
BrowserValidateDrawableDimensions(
    Display **displayPtr,
    unsigned int width,
    unsigned int height,
    unsigned char requestCode);
void
BrowserPaintOnTargets(X11WasmResource *resource, GC gc, GC style, unsigned long pixel,
        int x, int y, unsigned int width, unsigned int height, PaintShape paint, void *shape);

typedef struct { double x, y; } StrokePoint;

typedef struct {
    const unsigned char *list;
    int count, index;
    int odd;
    double remaining, period;
} StrokeDash;

int
BrowserWideLine(GC gc);
int
BrowserDrawWidePath(Display **display, X11WasmResource *resource, GC gc,
        StrokePoint first, const XPoint *points, int count, int mode,
        const StrokePoint *absoluteEndpoints, unsigned char request);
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
    unsigned char requestCode);
int
BrowserDrawRectangle(
    Display **displayPtr,
    Drawable drawable,
    GC gc,
    int x,
    int y,
    unsigned int width,
    unsigned int height,
    unsigned char requestCode);

int
BrowserDrawPoint(
    Display **displayPtr,
    Drawable drawable,
    GC gc,
    int x,
    int y,
    unsigned char requestCode);

X11WasmResource *
BrowserArcDrawable(Display **display, Drawable drawable, GC *gc);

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
    unsigned char requestCode);

int
BrowserFillPolygon(
    Display **displayPtr,
    Drawable drawable,
    GC gc,
    XPoint *points,
    int count,
    int shape,
    int mode,
    unsigned char requestCode);

int
BrowserFillRectangle(
    Display **displayPtr,
    Drawable drawable,
    GC gc,
    int x,
    int y,
    unsigned int width,
    unsigned int height,
    unsigned char requestCode);

#pragma GCC visibility pop

#endif
