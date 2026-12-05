#ifndef X11WASM_ARC_INT_H
#define X11WASM_ARC_INT_H

#include "XlibInt.h"

typedef struct {
    int x, y;
} ArcPoint, *ArcPointPtr;

typedef struct {
    int y, left, right;
} ArcSpan;

typedef struct {
    X11WasmResource *resource;
    GC gc;
    ArcSpan *spans;
    size_t count, capacity;
} ArcRaster;

typedef struct {
    int lineWidth, lineStyle, capStyle, joinStyle, fillStyle;
    int dashOffset, numInDashList;
    const unsigned char *dash;
    unsigned long fgPixel, bgPixel;
} ArcStyle;

static inline void *ArcReallocate(void *array, size_t count, size_t size)
{
    return count > SIZE_MAX / size ? NULL : realloc(array, count * size);
}

static inline void *ArcAllocate(size_t count, size_t size)
{
    return ArcReallocate(NULL, count, size);
}

void BrowserArcSpan(ArcRaster *, int y, int left, int right);
void BrowserArcSpans(ArcRaster *, int count, const ArcPoint *, const int *widths);
void BrowserArcFlush(ArcRaster *, unsigned long pixel);
void BrowserZeroArc(ArcRaster *, ArcStyle *, int, XArc *);
void BrowserWideArc(ArcRaster *, ArcStyle *, int, XArc *);

#endif
