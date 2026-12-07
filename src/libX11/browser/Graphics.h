/* Graphics contexts, drawable storage and raster operations. */

#ifndef X11WASM_LIBX11_BROWSER_GRAPHICS_H
#define X11WASM_LIBX11_BROWSER_GRAPHICS_H

#include <X11Wasm/Browser.h>

typedef struct BrowserPolygonIntersection {
    int x;
    int winding;
} BrowserPolygonIntersection;

typedef struct X11WasmGCClip {
    GC gc;
    int enabled;
    XRectangle rect;
    int rectCount;
    XRectangle *rects;
    struct X11WasmGCClip *nextPtr;
} X11WasmGCClip;

typedef struct X11WasmGCDashes {
    GC gc;
    int count;
    unsigned char *pattern;
    struct X11WasmGCDashes *nextPtr;
} X11WasmGCDashes;

typedef struct X11WasmTrackedGC {
    GC gc;
    GContext gcontext;
    unsigned int depth;
    int screen;
    unsigned long clientSerial;
    int retained;
    int temporary;
    struct X11WasmTrackedGC *nextPtr;
} X11WasmTrackedGC;

extern X11WasmGCClip *x11wasm_gcClipList;
extern X11WasmGCDashes *x11wasm_gcDashList;
extern X11WasmTrackedGC *x11wasm_gcList;
extern unsigned long x11wasm_damageSerial;

/* Graphics contexts, value masks and clipping. */
void BrowserApplyGCClip(
    GC gc,
    Drawable drawable);
void BrowserApplyGCClipAt(GC gc, Drawable drawable, int offsetX, int offsetY);
void BrowserApplyGCStyleAt(GC gc, int offsetX, int offsetY);
void BrowserApplyGCStyle(
    GC gc);
void BrowserReplaceGCReference(X11WasmResource **slot, X11WasmResource *resource);
void BrowserReleaseGCResources(GC gc);
void BrowserApplyGCValues(
    GC gc,
    unsigned long mask,
    XGCValues *values);
void BrowserCopyGCComponents(
    GC src,
    GC dest,
    unsigned long mask);
void BrowserCopyGCValueFields(
    GC src,
    XGCValues *dest,
    unsigned long mask);
void BrowserDeleteGCClip(
    GC gc);
void BrowserDeleteGCDashes(
    GC gc);
int BrowserResolveDrawableGC(
    Display **displayPtr,
    X11WasmResource *resourcePtr,
    Drawable drawable,
    GC *gcPtr,
    unsigned char requestCode);
X11WasmGCClip *BrowserFindGCClip(
    GC gc,
    int create);
X11WasmGCDashes *BrowserFindGCDashes(
    GC gc,
    int create);
int BrowserGCChangeValueMaskIsValid(
    unsigned long mask);
int BrowserGCClipContains(
    GC gc,
    int x,
    int y);
int BrowserGCClipMaskContains(
    GC gc,
    int x,
    int y);
int BrowserGCScreen(GC gc);
unsigned int BrowserGCDepth(
    GC gc);
GContext BrowserGCContext(
    GC gc);
int BrowserGCDepthsMatchOrError(
    Display **displayPtr,
    GC src,
    GC dest,
    unsigned char requestCode);
int BrowserGCGetValueMaskIsValid(
    unsigned long mask);
unsigned int BrowserGCLineWidth(
    GC gc);
GC BrowserGCOrError(
    Display **displayPtr,
    GC gc,
    unsigned char requestCode);
unsigned long BrowserGCPixel(
    GC gc);
int BrowserGCValueMaskOrError(
    Display **displayPtr,
    unsigned long mask,
    unsigned char requestCode);
int BrowserGetGCDashes(
    GC gc,
    const unsigned char **patternPtr,
    int *countPtr);
void BrowserInitGC(X11WasmGC *state);
GC BrowserCreateScreenGC(Screen *screen);
int BrowserIsKnownGC(
    GC gc);
int BrowserOptionalGCOrError(
    Display **displayPtr,
    GC gc,
    unsigned char requestCode);
void BrowserRegisterGC(
    Display *display,
    GC gc,
    GContext gcontext,
    const X11WasmResource *drawable);
int BrowserDeleteRegisteredGC(
    GC gc);
void BrowserSetGCClip(
    GC gc,
    int enabled,
    const XRectangle *rectPtr);
void BrowserSetGCClipRects(
    GC gc,
    int enabled,
    const XRectangle *rects,
    int count);
void BrowserSetGCDashes(
    GC gc,
    const char *dashList,
    int count);
X11WasmTrackedGC *BrowserTrackedGC(
    GC gc);
X11WasmTrackedGC *BrowserTrackedGCForGContext(
    GContext gcontext);
int BrowserUnregisterGC(
    GC gc);
int BrowserValidateGCArcMode(
    Display **displayPtr,
    int arcMode,
    unsigned char requestCode);
int BrowserValidateGCBool(
    Display **displayPtr,
    int value,
    unsigned char requestCode);
int BrowserValidateGCCapStyle(
    Display **displayPtr,
    int capStyle,
    unsigned char requestCode);
int BrowserValidateGCClipRectangles(
    Display **displayPtr,
    const XRectangle *rectangles,
    int count,
    int ordering,
    unsigned char requestCode);
int BrowserValidateGCDashList(
    Display **displayPtr,
    const char *dashList,
    int count,
    unsigned char requestCode);
int BrowserValidateGCFillRule(
    Display **displayPtr,
    int fillRule,
    unsigned char requestCode);
int BrowserValidateGCFillStyle(
    Display **displayPtr,
    int fillStyle,
    unsigned char requestCode);
int BrowserValidateGCFunction(
    Display **displayPtr,
    int function,
    unsigned char requestCode);
int BrowserValidateGCJoinStyle(
    Display **displayPtr,
    int joinStyle,
    unsigned char requestCode);
int BrowserValidateGCLineStyle(
    Display **displayPtr,
    int lineStyle,
    unsigned char requestCode);
int BrowserValidateGCPixmapDepth(
    Display **displayPtr,
    Pixmap pixmap,
    unsigned int expectedDepth,
    int screen,
    unsigned char requestCode,
    int allowNone);
int BrowserValidateGCSubwindowMode(
    Display **displayPtr,
    int subwindowMode,
    unsigned char requestCode);
int BrowserValidateGCValueEnums(
    Display **displayPtr,
    unsigned long mask,
    XGCValues *values,
    unsigned char requestCode);
int BrowserValidateGCValueReferences(
    Display **displayPtr,
    unsigned long mask,
    XGCValues *values,
    unsigned int gcDepth,
    int screen,
    unsigned char requestCode);

/* Cursors. */
int BrowserCreateGlyphCursorImage(
    X11WasmResource *cursorPtr,
    unsigned int sourceChar,
    unsigned int maskChar,
    XColor _Xconst *foreground,
    XColor _Xconst *background);
int BrowserCreatePixmapCursorImage(
    X11WasmResource *cursorPtr,
    Pixmap source,
    Pixmap mask,
    XColor *foreground,
    XColor *background,
    unsigned int hotX,
    unsigned int hotY);
void BrowserFreeCursorSnapshot(
    X11WasmResource *resourcePtr);
int BrowserRecreateCursorImage(
    X11WasmResource *cursorPtr);
unsigned char BrowserCursorColorByte(
    unsigned short value);
int BrowserCursorColorIsDefaultBlack(
    const XColor *colorPtr);
int BrowserCursorColorIsDefaultWhite(
    const XColor *colorPtr);
int BrowserCursorFontResource(
    X11WasmResource *resourcePtr);
X11WasmResource *BrowserCursorResourceOrError(
    Display **displayPtr,
    Cursor cursor,
    unsigned char requestCode);
unsigned int BrowserCursorShape(
    Cursor cursor);
void BrowserRetainCursor(
    Cursor cursor);
void BrowserReleaseCursor(
    Cursor cursor);
void BrowserSyncCursorUsers(
    Cursor cursor);
int BrowserXCursorGlyphBit(
    const unsigned char *data,
    unsigned int offset,
    unsigned int x,
    unsigned int y);
unsigned int BrowserXCursorGlyphHotspot(
    const unsigned char *data,
    unsigned int offset);

/* Drawable storage, images and copying. */
X11WasmResource *BrowserPointDrawable(X11WasmResource *window, int *x, int *y);
X11WasmResource *BrowserDrawableRectangle(X11WasmResource *window, int *x, int *y,
        int *width, int *height);
int BrowserBitmapBytesPerLine(
    unsigned int width);
int BrowserBitmapGetPixel(
    X11WasmResource *resourcePtr,
    unsigned int x,
    unsigned int y);
void BrowserBitmapPutPixel(
    X11WasmResource *resourcePtr,
    unsigned int x,
    unsigned int y,
    int bit);
XImage *BrowserConvertImageForPut(
    X11WasmResource *resourcePtr,
    GC gc,
    XImage *image,
    int srcX,
    int srcY,
    unsigned int width,
    unsigned int height);
int BrowserCopyDestinationRectangle(
    X11WasmResource *sourcePtr,
    X11WasmResource *targetPtr,
    int srcX,
    int srcY,
    unsigned int width,
    unsigned int height,
    int destX,
    int destY,
    XRectangle *rectPtr);
XRectangle *BrowserCopyRectangleList(
    const XRectangle *rects,
    int count,
    int *countPtr,
    XRectangle *extentsPtr);
int BrowserCopyTargetContains(
    GC gc,
    int x,
    int y);
int BrowserCopyWithInferiors(Display *display, X11WasmResource *source, X11WasmResource *target,
        GC gc, int sx, int sy, unsigned int width, unsigned int height, int dx, int dy,
        unsigned long plane);
int BrowserCopyTargetRectangle(
    X11WasmResource *targetPtr,
    unsigned int width,
    unsigned int height,
    int destX,
    int destY,
    XRectangle *rectPtr);
X11WasmResource *BrowserDrawableResourceOrError(
    Display **displayPtr,
    Drawable drawable,
    unsigned char requestCode);
int BrowserEnsureBitmapStorage(
    X11WasmResource *resourcePtr);
int BrowserEnsurePixmapBacking(
    X11WasmResource *resourcePtr);
void BrowserFreePixmapBacking(
    X11WasmResource *resourcePtr);
int BrowserGetImageDrawableMatches(
    Display **displayPtr,
    X11WasmResource *resourcePtr,
    Drawable drawable,
    int x,
    int y,
    unsigned int width,
    unsigned int height);
int BrowserImageAddPixel(
    XImage *image,
    long value);
void BrowserImageApplyPlaneMask(
    XImage *image,
    unsigned long planeMask);
int BrowserImageBitsPerPixel(
    unsigned int depth);
int BrowserImageBytesPerLine(
    unsigned int width,
    int bitsPerPixel,
    int bitmapPad);
int BrowserImageDataLength(
    XImage *image);
int BrowserImageDestroy(
    XImage *image);
int BrowserImageFormatIsValid(
    int format);
int BrowserImageStorageLength(
    XImage *image);
unsigned long BrowserImageGetPixel(
    XImage *image,
    int x,
    int y);
int BrowserImagePutPixel(
    XImage *image,
    int x,
    int y,
    unsigned long pixel);
XImage *BrowserImageSubImage(
    XImage *image,
    int x,
    int y,
    unsigned int width,
    unsigned int height);
void BrowserInitImageFuncs(
    XImage *image);
int BrowserInitPixmapBackingImage(
    X11WasmResource *resourcePtr,
    XImage *imagePtr);
void BrowserMarkResourceDamage(
    X11WasmResource *resourcePtr,
    int x,
    int y,
    unsigned int width,
    unsigned int height);
int BrowserNormalizeCopyArea(
    X11WasmResource *sourcePtr,
    X11WasmResource *targetPtr,
    int *srcXPtr,
    int *srcYPtr,
    unsigned int *widthPtr,
    unsigned int *heightPtr,
    int *destXPtr,
    int *destYPtr);
int BrowserMaintainsBacking(X11WasmResource *window);
void BrowserUpdateWindowBacking(X11WasmResource *window);
X11WasmResource *BrowserPixmapResourceOrError(
    Display **displayPtr,
    Pixmap pixmap,
    unsigned char requestCode);
int BrowserPutImageDrawableMatches(
    Display **displayPtr,
    X11WasmResource *resourcePtr,
    Drawable drawable,
    XImage *image);
int BrowserFinishCopyExposure(
    Display *display,
    X11WasmResource *sourcePtr,
    X11WasmResource *targetPtr,
    Drawable drawable,
    GC gc,
    int srcX,
    int srcY,
    unsigned int width,
    unsigned int height,
    int destX,
    int destY,
    unsigned char requestCode);
int BrowserReadPixmapBacking(
    X11WasmResource *resourcePtr,
    XImage *destImage,
    int srcX,
    int srcY,
    unsigned int width,
    unsigned int height);
void BrowserSetImageMasks(
    XImage *imagePtr);
void BrowserStoreBitmapImage(
    X11WasmResource *resourcePtr,
    XImage *image,
    int srcX,
    int srcY,
    int destX,
    int destY,
    unsigned int width,
    unsigned int height);
void BrowserStorePixmapCopy(
    Display *display,
    Drawable source,
    X11WasmResource *sourcePtr,
    X11WasmResource *targetPtr,
    GC gc,
    int srcX,
    int srcY,
    unsigned int width,
    unsigned int height,
    int destX,
    int destY,
    int copyPlane,
    unsigned long plane,
    int transparentZero);
void BrowserStorePixmapCopyImage(
    X11WasmResource *targetPtr,
    GC gc,
    XImage *sourceImage,
    int destX,
    int destY,
    unsigned int width,
    unsigned int height,
    int copyPlane,
    unsigned long foreground,
    unsigned long background,
    unsigned long plane,
    int transparentZero);
void BrowserStorePixmapImage(
    X11WasmResource *resourcePtr,
    GC gc,
    XImage *image,
    int srcX,
    int srcY,
    int destX,
    int destY,
    unsigned int width,
    unsigned int height);
unsigned int BrowserStylePixmap(
    Pixmap pixmap);

/* Geometry, regions and rasterization. */
void BrowserAppendPolygonSpan(
    XRectangle **rectsPtr,
    int *countPtr,
    int left,
    int right,
    int y);
void BrowserAppendRectangle(
    XRectangle **rectsPtr,
    int *countPtr,
    const XRectangle *rectPtr);
void BrowserPaintStyledRectangle(X11WasmResource *resource, GC gc, GC style, unsigned long pixel,
        int x, int y, unsigned int width, unsigned int height);
void BrowserStrokeArcs(X11WasmResource *resource, GC gc, XArc *arcs, int count);
void BrowserPaintFilledRectangle(X11WasmResource *resource, GC gc, unsigned long pixel,
        int x, int y, unsigned int width, unsigned int height);
unsigned long BrowserApplyRasterFunction(
    int function,
    unsigned long source,
    unsigned long dest,
    unsigned int depth);
unsigned long BrowserApplyPlaneMaskedRasterFunction(
    int function,
    unsigned long source,
    unsigned long dest,
    unsigned int depth,
    unsigned long planeMask);
void BrowserClearRectangle(
    XRectangle *rectPtr);
unsigned long BrowserDepthPlaneMask(
    unsigned int depth);
int BrowserIntersectRectangles(
    const XRectangle *aPtr,
    const XRectangle *bPtr,
    XRectangle *destPtr);
int BrowserRectangleCoveredByList(
    const XRectangle *rectPtr,
    const XRectangle *rects,
    int count);
int BrowserRectangleIsEmpty(
    const XRectangle *rectPtr);
void BrowserRegionAppendRectangle(
    X11WasmRegion *regionPtr,
    const XRectangle *rectPtr);
void BrowserRegionClear(
    X11WasmRegion *regionPtr);
void BrowserRegionSetRectangles(
    X11WasmRegion *regionPtr,
    const XRectangle *rects,
    int count);
void BrowserSortPolygonIntersections(
    BrowserPolygonIntersection *intersections,
    int count);
void BrowserSetRectangleBounds(
    XRectangle *rectPtr,
    int left,
    int top,
    int right,
    int bottom);
void BrowserSubtractRectangle(
    const XRectangle *sourcePtr,
    const XRectangle *subtractPtr,
    XRectangle **rectsPtr,
    int *countPtr);
void BrowserUnionRectangle(
    XRectangle *destPtr,
    int *emptyPtr,
    const XRectangle *sourcePtr);
int BrowserValidateCoordMode(
    Display **displayPtr,
    int coordMode,
    unsigned char requestCode);
int BrowserValidatePolygonShape(
    Display **displayPtr,
    int shape,
    unsigned char requestCode);

#endif /* X11WASM_LIBX11_BROWSER_GRAPHICS_H */
