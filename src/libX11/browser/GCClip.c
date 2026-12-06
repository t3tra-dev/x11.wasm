#include "XlibInt.h"
#include <X11/extensions/shapeconst.h>
#include "browser/WindowShape.h"

X11WasmGCClip *
BrowserFindGCClip(
    GC gc,
    int create)
{
    X11WasmGCClip *clipPtr;

    if (gc == NULL) {
	return NULL;
    }
    for (clipPtr = x11wasm_gcClipList; clipPtr != NULL; clipPtr = clipPtr->nextPtr) {
	if (clipPtr->gc == gc) {
	    return clipPtr;
	}
    }
    if (!create) {
	return NULL;
    }
    clipPtr = (X11WasmGCClip *)ckalloc(sizeof(X11WasmGCClip));
    memset(clipPtr, 0, sizeof(X11WasmGCClip));
    clipPtr->gc = gc;
    clipPtr->nextPtr = x11wasm_gcClipList;
    x11wasm_gcClipList = clipPtr;
    return clipPtr;
}

void
BrowserDeleteGCClip(
    GC gc)
{
    X11WasmGCClip **linkPtr = &x11wasm_gcClipList;

    while (*linkPtr != NULL) {
	X11WasmGCClip *clipPtr = *linkPtr;

	if (clipPtr->gc == gc) {
	    *linkPtr = clipPtr->nextPtr;
	    if (clipPtr->rects != NULL) {
		ckfree(clipPtr->rects);
	    }
	    ckfree(clipPtr);
	    return;
	}
	linkPtr = &clipPtr->nextPtr;
    }
}

X11WasmGCDashes *
BrowserFindGCDashes(
    GC gc,
    int create)
{
    X11WasmGCDashes *dashPtr;

    if (gc == NULL) {
	return NULL;
    }
    for (dashPtr = x11wasm_gcDashList; dashPtr != NULL; dashPtr = dashPtr->nextPtr) {
	if (dashPtr->gc == gc) {
	    return dashPtr;
	}
    }
    if (!create) {
	return NULL;
    }
    dashPtr = (X11WasmGCDashes *)ckalloc(sizeof(X11WasmGCDashes));
    memset(dashPtr, 0, sizeof(X11WasmGCDashes));
    dashPtr->gc = gc;
    dashPtr->nextPtr = x11wasm_gcDashList;
    x11wasm_gcDashList = dashPtr;
    return dashPtr;
}

void
BrowserDeleteGCDashes(
    GC gc)
{
    X11WasmGCDashes **linkPtr = &x11wasm_gcDashList;

    while (*linkPtr != NULL) {
	X11WasmGCDashes *dashPtr = *linkPtr;

	if (dashPtr->gc == gc) {
	    *linkPtr = dashPtr->nextPtr;
	    if (dashPtr->pattern != NULL) {
		ckfree(dashPtr->pattern);
	    }
	    ckfree(dashPtr);
	    return;
	}
	linkPtr = &dashPtr->nextPtr;
    }
}

void
BrowserSetGCDashes(
    GC gc,
    const char *dashList,
    int count)
{
    X11WasmGCDashes *dashPtr;
    unsigned char *pattern = NULL;
    int i;

    if (gc == NULL) {
	return;
    }
    if ((dashList == NULL) || (count <= 0)) {
	BrowserDeleteGCDashes(gc);
	return;
    }
    pattern = (unsigned char *)ckalloc((size_t)count);
    for (i = 0; i < count; i++) {
	pattern[i] = (unsigned char)dashList[i];
	if (pattern[i] == 0) {
	    pattern[i] = 1;
	}
    }
    dashPtr = BrowserFindGCDashes(gc, 1);
    if (dashPtr != NULL) {
	if (dashPtr->pattern != NULL) {
	    ckfree(dashPtr->pattern);
	}
	dashPtr->pattern = pattern;
	dashPtr->count = count;
    } else {
	ckfree(pattern);
    }
}

int
BrowserGetGCDashes(
    GC gc,
    const unsigned char **patternPtr,
    int *countPtr)
{
    X11WasmGCDashes *dashPtr = BrowserFindGCDashes(gc, 0);

    if ((dashPtr == NULL) || (dashPtr->count <= 0)
	    || (dashPtr->pattern == NULL)) {
	if (patternPtr != NULL) {
	    *patternPtr = NULL;
	}
	if (countPtr != NULL) {
	    *countPtr = 0;
	}
	return 0;
    }
    if (patternPtr != NULL) {
	*patternPtr = dashPtr->pattern;
    }
    if (countPtr != NULL) {
	*countPtr = dashPtr->count;
    }
    return 1;
}

void
BrowserSetGCClip(
    GC gc,
    int enabled,
    const XRectangle *rectPtr)
{
    BrowserSetGCClipRects(gc, enabled, rectPtr, (rectPtr != NULL) ? 1 : 0);
}

void
BrowserSetGCClipRects(
    GC gc,
    int enabled,
    const XRectangle *rects,
    int count)
{
    X11WasmGCClip *clipPtr;
    XRectangle extents;
    int rectCount = 0;
    XRectangle *copy = NULL;

    if (gc == NULL) {
	return;
    }
    if (!enabled) {
	clipPtr = BrowserFindGCClip(gc, 0);
	if (clipPtr != NULL) {
	    clipPtr->enabled = 0;
	    BrowserClearRectangle(&clipPtr->rect);
	    clipPtr->rectCount = 0;
	    if (clipPtr->rects != NULL) {
		ckfree(clipPtr->rects);
		clipPtr->rects = NULL;
	    }
	}
	return;
    }
    copy = BrowserCopyRectangleList(rects, count, &rectCount, &extents);
    clipPtr = BrowserFindGCClip(gc, 1);
    if (clipPtr != NULL) {
	clipPtr->enabled = 1;
	clipPtr->rect = extents;
	if (clipPtr->rects != NULL) {
	    ckfree(clipPtr->rects);
	}
	clipPtr->rects = copy;
	clipPtr->rectCount = rectCount;
    } else if (copy != NULL) {
	ckfree(copy);
    }
}

void
BrowserApplyGCClip(
    GC gc,
    Drawable drawable)
{
    BrowserApplyGCClipAt(gc, drawable, 0, 0);
}

void
BrowserApplyGCClipAt(GC gc, Drawable drawable, int offsetX, int offsetY)
{
    X11WasmGCClip *clipPtr = BrowserFindGCClip(gc, 0);
    X11WasmResource *resourcePtr = BrowserFindServerResource(drawable);

    int originX = (gc ? gc->clip_x_origin : 0) + offsetX;
    int originY = (gc ? gc->clip_y_origin : 0) + offsetY;

    int subtractChildren = BrowserDrawableClipsInferiors(gc, resourcePtr);
    if (resourcePtr && resourcePtr->type == X11_WASM_RESOURCE_WINDOW &&
            (subtractChildren || BrowserHasWindowShape(resourcePtr, False))) {
        Region available = BrowserMaintainsBacking(resourcePtr) ? BrowserEffectiveShape(resourcePtr, ShapeClip) :
                BrowserInheritedShape(resourcePtr, ShapeClip);
        if (subtractChildren) {
            for (X11WasmResource *child = resourcePtr->firstChildPtr; child;
                    child = child->nextSiblingPtr)
                BrowserSubtractWindow(available, child, resourcePtr);
        }
        if (clipPtr && clipPtr->enabled) {
            Region client = XCreateRegion();
            BrowserRegionSetRectangles(client, clipPtr->rects, clipPtr->rectCount);
            XOffsetRegion(client, originX, originY);
            XIntersectRegion(available, client, available);
            XDestroyRegion(client);
        }
        X11WasmJsSetClipRects(1, available->rects, available->rectCount, 0, 0);
        XDestroyRegion(available);
    } else if ((clipPtr != NULL) && clipPtr->enabled) {
	(void)X11WasmJsSetClipRects(1, clipPtr->rects, clipPtr->rectCount,
		originX, originY);
    } else {
	(void)X11WasmJsSetClipRect(0, 0, 0, 0, 0);
    }
    X11WasmResource *mask = gc ? ((X11WasmGC *)gc)->clipMask : NULL;
    if (mask) {
	(void)X11WasmJsSetClipMask(1, BrowserJsXId(mask->id), originX, originY);
    } else {
	(void)X11WasmJsSetClipMask(0, 0, 0, 0);
    }
}

void
BrowserApplyGCStyle(
    GC gc)
{
    BrowserApplyGCStyleAt(gc, 0, 0);
}

void
BrowserApplyGCStyleAt(GC gc, int offsetX, int offsetY)
{
    const unsigned char *dashPattern = NULL;
    int dashCount = 0;
    X11WasmResource *fontPtr = NULL;
    int fontPixelSize = 14;
    const char *fontFamily = "sans-serif";

    if (gc == NULL) {
	(void)X11WasmJsSetDrawStyle(GXcopy, 1, LineSolid, CapButt,
		JoinMiter, 0, 4, NULL, 0, FillSolid, None, None, 0, 0,
		0xffffff, fontPixelSize, fontFamily, AllPlanes);
	return;
    }
    fontPtr = ((X11WasmGC *)gc)->font;
    if ((fontPtr != NULL) && (fontPtr->type == X11_WASM_RESOURCE_FONT)) {
	if (fontPtr->fontPixelSize > 0) {
	    fontPixelSize = fontPtr->fontPixelSize;
	}
	if (fontPtr->fontFamily != NULL) {
	    fontFamily = fontPtr->fontFamily;
	}
    }
    X11WasmGC *state = (X11WasmGC *)gc;
    /* GC origins are cached as Xlib ints but sent to the server as INT16. */
    int16_t tileOriginX = (int16_t)gc->ts_x_origin;
    int16_t tileOriginY = (int16_t)gc->ts_y_origin;
    (void)BrowserGetGCDashes(gc, &dashPattern, &dashCount);
    (void)X11WasmJsSetDrawStyle(gc->function, BrowserGCLineWidth(gc),
	    gc->line_style, gc->cap_style, gc->join_style,
	    gc->dash_offset, (unsigned int)((unsigned char)gc->dashes),
	    dashPattern, dashCount, gc->fill_style,
            state->stipple ? BrowserJsXId(state->stipple->id) : None,
            state->tile ? BrowserJsXId(state->tile->id) : None,
            tileOriginX + offsetX, tileOriginY + offsetY, gc->background, fontPixelSize,
            fontFamily, gc->plane_mask);
}
