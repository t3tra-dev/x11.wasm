#include "XlibInt.h"
#include <X11/extensions/shapeconst.h>
#include "browser/WindowShape.h"

static int
BrowserDrawableHasVisibleInferiors(
    X11WasmResource *resourcePtr)
{
    X11WasmResource *childPtr;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)
	    || (resourcePtr->c_class == InputOnly)) {
	return 0;
    }
    for (childPtr = resourcePtr->firstChildPtr; childPtr != NULL;
	    childPtr = childPtr->nextSiblingPtr) {
	if ((childPtr->type == X11_WASM_RESOURCE_WINDOW)
		&& (childPtr->c_class != InputOnly)
		&& (BrowserMaintainsBacking(resourcePtr) ? childPtr->mapped : BrowserResourceIsVisible(childPtr))) {
	    return 1;
	}
    }
    return 0;
}

int
BrowserMaintainsBacking(X11WasmResource *window)
{
    return window && window->hasDrawableCanvas &&
            (window->atts.backing_store == Always || (window->atts.backing_store == WhenMapped &&
                    BrowserResourceIsVisible(window)));
}

int
BrowserDrawableClipsInferiors(
    GC gc,
    X11WasmResource *resourcePtr)
{
    if ((gc != NULL) && !BrowserIsKnownGC(gc)) {
	return 0;
    }
    if ((gc != NULL) && (gc->subwindow_mode != ClipByChildren)) {
	return 0;
    }
    return BrowserDrawableHasVisibleInferiors(resourcePtr);
}

XRectangle BrowserWindowRectangle(X11WasmResource *w, int kind)
{
    int b = kind == ShapeClip ? 0 : w->borderWidth;
    XRectangle rect;
    BrowserSetRectangleBounds(&rect, -b, -b, (int)w->width + b, (int)w->height + b);
    return rect;
}

Region BrowserEffectiveShape(X11WasmResource *w, int kind)
{
    XRectangle geometry = BrowserWindowRectangle(w, kind);
    Region region = XCreateRegion();
    XUnionRectWithRegion(&geometry, region, region);
    if (w->shape) {
        Region bounding = BrowserClientShape(w, ShapeBounding);
        Region client = BrowserClientShape(w, kind);
        if (bounding) XIntersectRegion(region, bounding, region);
        if (kind != ShapeBounding && client) XIntersectRegion(region, client, region);
    }
    return region;
}

/* All region helpers return a caller-owned region in the requested window's
 * inner coordinates. A shaped ancestor clips the graphics of its descendants. */

static Region
BrowserRelativeShape(X11WasmResource *window, int kind, X11WasmResource *origin)
{
    Region result = BrowserEffectiveShape(window, kind);
    if (window != origin) {
        int x, y, ox, oy;
        BrowserWindowRootOffset(window->id, &x, &y);
        BrowserWindowRootOffset(origin->id, &ox, &oy);
        XOffsetRegion(result, x - ox, y - oy);
    }
    return result;
}

int
BrowserHasWindowShape(X11WasmResource *window, int input)
{
    if (!BrowserGetShapeHooks()) return False;
    for (; window; window = BrowserWindowParentResource(window)) {
        if (BrowserClientShape(window, ShapeBounding) || BrowserClientShape(window, ShapeClip) ||
                (input && BrowserClientShape(window, ShapeInput))) return 1;
    }
    return 0;
}

Region
BrowserInheritedShape(X11WasmResource *window, int kind)
{
    Region result = BrowserEffectiveShape(window, kind);
    for (X11WasmResource *p = BrowserWindowParentResource(window); p;
            p = BrowserWindowParentResource(p)) {
        Region clip = BrowserRelativeShape(p, ShapeClip, window);
        XIntersectRegion(result, clip, result);
        XDestroyRegion(clip);
        if (kind == ShapeInput && BrowserClientShape(p, ShapeInput)) {
            Region input = BrowserRelativeShape(p, ShapeInput, window);
            XIntersectRegion(result, input, result);
            XDestroyRegion(input);
        }
    }
    return result;
}

void
BrowserSyncWindowShapeTree(X11WasmResource *window)
{
    const BrowserShapeHooks *hooks = BrowserGetShapeHooks();
    if (hooks) hooks->syncTree(window);
}

void
BrowserFreeWindowShapes(X11WasmResource *window)
{
    if (window->shape) BrowserGetShapeHooks()->freeWindow(window);
}

void
BrowserForgetShapeSelection(X11WasmResource *window, BrowserClient *client)
{
    if (window->shape) BrowserGetShapeHooks()->forgetSelection(window, client);
}

void
BrowserSubtractWindow(Region region, X11WasmResource *child, X11WasmResource *origin)
{
    if (!child->mapped || child->c_class == InputOnly) return;
    Region cover = BrowserRelativeShape(child, ShapeBounding, origin);
    XSubtractRegion(region, cover, region);
    XDestroyRegion(cover);
}

/* An absent return leaves the unshaped copy path unchanged. A shaped
 * window has no source pixels beyond its effective clip. */

Region
BrowserCopyWindowShape(X11WasmResource *window, GC gc)
{
    if (!window || window->type != X11_WASM_RESOURCE_WINDOW ||
            (!BrowserMaintainsBacking(window) && !BrowserHasWindowShape(window, False))) return NULL;
    Region region = BrowserMaintainsBacking(window) ? BrowserEffectiveShape(window, ShapeClip) :
            BrowserInheritedShape(window, ShapeClip);
    if (!gc || gc->subwindow_mode == ClipByChildren) {
        for (X11WasmResource *child = window->firstChildPtr; child; child = child->nextSiblingPtr)
            BrowserSubtractWindow(region, child, window);
    }
    return region;
}
