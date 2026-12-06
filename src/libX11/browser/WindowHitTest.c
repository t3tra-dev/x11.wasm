#include "XlibInt.h"
#include <X11/extensions/shapeconst.h>

/* Limit a rectangle starting at (x,y) to a region with the same visible
 * drawable. Each stacking or border boundary can split the rectangle. */
static void
BrowserLimitRun(int *size, int distance)
{
    if (size && distance < *size) *size = distance;
}

/* A run may cross neither a horizontal nor a vertical edge of the shape.
 * This preserves the rectangular fast path for windows without a client shape. */
static int
BrowserShapeRun(Region shape, int x, int y, int *width, int *height)
{
    if (!shape) return True;
    if (width || height) {
        for (int i = 0; i < shape->rectCount; i++) {
            XRectangle r = shape->rects[i];
            if (r.x > x) BrowserLimitRun(width, r.x - x);
            if (r.x + r.width > x) BrowserLimitRun(width, r.x + r.width - x);
            if (r.y > y) BrowserLimitRun(height, r.y - y);
            if (r.y + r.height > y) BrowserLimitRun(height, r.y + r.height - y);
        }
    }
    return XPointInRegion(shape, x, y);
}

static X11WasmResource *
BrowserTopChildAt(X11WasmResource *parent, int x, int y, int includeInputOnly,
        int *width, int *height)
{
    if (!parent || x < 0 || y < 0 || (unsigned)x >= parent->width ||
            (unsigned)y >= parent->height) return NULL;
    if (!BrowserShapeRun(parent->clientShape[ShapeClip], x, y, width, height) ||
            !BrowserShapeRun(parent->clientShape[ShapeBounding], x, y, width, height))
        return NULL;
    int drawingToBacking = !includeInputOnly && BrowserMaintainsBacking(parent);
    for (X11WasmResource *child = parent->lastChildPtr; child; child = child->prevSiblingPtr) {
        if (child->type != X11_WASM_RESOURCE_WINDOW ||
                (!includeInputOnly && child->c_class == InputOnly) ||
                !(drawingToBacking ? child->mapped : BrowserResourceIsVisible(child)))
            continue;
        int right = child->x + (int)(child->width + 2 * child->borderWidth);
        int bottom = child->y + (int)(child->height + 2 * child->borderWidth);
        if (x >= right || y >= bottom) continue;
        if (x < child->x || y < child->y) {
            if (x < child->x) BrowserLimitRun(width, child->x - x);
            if (y < child->y) BrowserLimitRun(height, child->y - y);
            continue;
        }
        BrowserLimitRun(width, right - x);
        BrowserLimitRun(height, bottom - y);
        int cx = x - child->x - (int)child->borderWidth;
        int cy = y - child->y - (int)child->borderWidth;
        if (!BrowserShapeRun(child->clientShape[ShapeBounding], cx, cy, width, height) ||
                (includeInputOnly && !BrowserShapeRun(child->clientShape[ShapeInput],
                        cx, cy, width, height))) continue;
        return child;
    }
    return NULL;
}

X11WasmResource *
BrowserFindTopVisibleChildAt(X11WasmResource *parent, int x, int y)
{
    return BrowserTopChildAt(parent, x, y, True, NULL, NULL);
}

X11WasmResource *
BrowserDrawableRectangle(X11WasmResource *window, int *x, int *y, int *width, int *height)
{
    X11WasmResource *child;
    if (window->hasPresentedShape && !BrowserMaintainsBacking(window)) {
        int px = *x, py = *y;
        for (X11WasmResource *p = window; p->parentPtr; ) {
            px += p->x + (int)p->borderWidth;
            py += p->y + (int)p->borderWidth;
            p = p->parentPtr;
            if (px < 0) BrowserLimitRun(width, -px);
            if (py < 0) BrowserLimitRun(height, -py);
            if (px < 0 || py < 0 || px >= (int)p->width || py >= (int)p->height)
                return NULL;
            BrowserLimitRun(width, (int)p->width - px);
            BrowserLimitRun(height, (int)p->height - py);
            if (!BrowserShapeRun(p->clientShape[ShapeBounding], px, py, width, height) ||
                    !BrowserShapeRun(p->clientShape[ShapeClip], px, py, width, height))
                return NULL;
        }
    }
    while ((child = BrowserTopChildAt(window, *x, *y, False, width, height)) != NULL) {
        *x -= child->x + (int)child->borderWidth;
        *y -= child->y + (int)child->borderWidth;
        if (child->depth != window->depth) return NULL;
        if (*x < 0 || *y < 0) {
            if (*x < 0) BrowserLimitRun(width, -*x);
            if (*y < 0) BrowserLimitRun(height, -*y);
            return NULL;
        }
        if ((unsigned)*x >= child->width || (unsigned)*y >= child->height) return NULL;
        BrowserLimitRun(width, (int)child->width - *x);
        BrowserLimitRun(height, (int)child->height - *y);
        window = child;
    }
    if (!BrowserShapeRun(window->clientShape[ShapeBounding], *x, *y, width, height) ||
            !BrowserShapeRun(window->clientShape[ShapeClip], *x, *y, width, height)) return NULL;
    return window;
}

X11WasmResource *
BrowserPointDrawable(X11WasmResource *window, int *x, int *y)
{
    return BrowserDrawableRectangle(window, x, y, NULL, NULL);
}

Window
BrowserHitTestRoot(
    int rootX,
    int rootY,
    int *xPtr,
    int *yPtr)
{
    X11WasmResource *resourcePtr;
    X11WasmResource *childPtr;
    int x = rootX;
    int y = rootY;

    BrowserInitDisplay();
    resourcePtr = BrowserWindowResource(RootWindow(&x11wasm_browserDisplay.display,
            x11wasm_browserDisplay.pointerScreen));
    while ((childPtr = BrowserFindTopVisibleChildAt(resourcePtr, x, y))
	    != NULL) {
	x -= childPtr->x + (int)childPtr->borderWidth;
	y -= childPtr->y + (int)childPtr->borderWidth;
	resourcePtr = childPtr;
    }
    if (xPtr != NULL) {
	*xPtr = x;
    }
    if (yPtr != NULL) {
	*yPtr = y;
    }
    return (Window)resourcePtr->id;
}
