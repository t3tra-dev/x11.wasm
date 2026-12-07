#include "extensions/ShapeInt.h"
#include "protocol-server/WireInt.h"

/* Recompute descendants in their own coordinate systems, including the
 * intersection with clip and input shapes set on their ancestors. */

static void
ShapeSyncTree(X11WasmResource *window)
{
    int shaped = BrowserHasWindowShape(window, True);
    if (shaped || (window->shape && window->shape->presented)) {
        for (int kind = ShapeBounding; kind <= ShapeInput; kind++) {
            Region region = shaped ? BrowserInheritedShape(window, kind) : NULL;
            X11WasmJsSetWindowShape(BrowserJsXId(window->id), kind,
                    region ? region->rects : NULL, region ? region->rectCount : -1,
                    window->borderWidth);
            XDestroyRegion(region);
        }
        ShapeWindowData(window)->presented = shaped;
    }
    for (X11WasmResource *child = window->firstChildPtr; child; child = child->nextSiblingPtr)
        ShapeSyncTree(child);
}

void
BrowserWindowShapeChanged(X11WasmResource *window, int kind)
{
    ShapeSyncTree(window);
    if (kind != ShapeInput) {
        X11WasmResource *parent = BrowserWindowParentResource(window);
        BrowserRefreshVisibilityTree(parent ? parent : window);
    }
    BrowserQueuePointerCrossingEvents(x11wasm_browserDisplay.pointerState,
            x11wasm_browserDisplay.pointerX, x11wasm_browserDisplay.pointerY, CurrentTime);
}

/* A run may cross neither a horizontal nor a vertical edge of the shape.
 * This preserves the rectangular fast path for windows without a client shape. */
static Bool
ShapeRun(X11WasmResource *window, int kind, int x, int y, int *width, int *height)
{
    Region shape = ShapeRegion(window, kind);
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

static Bool
ShapeAncestorRun(X11WasmResource *window, int x, int y, int *width, int *height)
{
    if (window->shape->presented && !BrowserMaintainsBacking(window)) {
        int px = x, py = y;
        for (X11WasmResource *p = window; p->parentPtr; ) {
            px += p->x + (int)p->borderWidth;
            py += p->y + (int)p->borderWidth;
            p = p->parentPtr;
            if (px < 0) BrowserLimitRun(width, -px);
            if (py < 0) BrowserLimitRun(height, -py);
            if (px < 0 || py < 0 || px >= (int)p->width || py >= (int)p->height)
                return False;
            BrowserLimitRun(width, (int)p->width - px);
            BrowserLimitRun(height, (int)p->height - py);
            if (!ShapeRun(p, ShapeBounding, px, py, width, height) ||
                    !ShapeRun(p, ShapeClip, px, py, width, height))
                return False;
        }
    }
    return True;
}

int X11WasmInstallShape(void)
{
    static const X11WasmExtensionInfo info = {
        "SHAPE", X11_WASM_SHAPE_MAJOR_OPCODE, X11_WASM_SHAPE_EVENT_BASE, 0
    };
    static const BrowserShapeHooks hooks = {
        .region = ShapeRegion,
        .run = ShapeRun,
        .ancestorRun = ShapeAncestorRun,
        .syncTree = ShapeSyncTree,
        .forgetSelection = ShapeForgetSelection,
        .freeWindow = ShapeFreeWindow,
        .wireEvent = WireShapeEvent,
    };
    return X11WasmRegisterExtension(&info, WireShape, &hooks);
}
