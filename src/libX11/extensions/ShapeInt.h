#ifndef X11WASM_EXTENSIONS_SHAPE_INT_H
#define X11WASM_EXTENSIONS_SHAPE_INT_H

#include "browser/WindowShape.h"
#include <X11/extensions/shapeconst.h>

typedef struct BrowserWindowShape {
    Region regions[3];
    struct BrowserShapeSelection *selections;
    Bool presented;
} BrowserWindowShape;

static inline BrowserWindowShape *ShapeWindowData(X11WasmResource *window)
{
    if (!window->shape) window->shape = ckalloc(sizeof(*window->shape));
    return window->shape;
}

static inline Region ShapeRegion(X11WasmResource *window, int kind)
{
    return window->shape ? window->shape->regions[kind] : NULL;
}

void BrowserWindowShapeChanged(X11WasmResource *, int);
void ShapeForgetSelection(X11WasmResource *, BrowserClient *);
void ShapeFreeWindow(X11WasmResource *);

#endif
