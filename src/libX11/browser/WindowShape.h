#ifndef X11WASM_BROWSER_WINDOW_SHAPE_H
#define X11WASM_BROWSER_WINDOW_SHAPE_H

#include "XlibInt.h"
#include <X11Wasm/Wire.h>

typedef struct {
    Region (*region)(X11WasmResource *, int);
    Bool (*run)(X11WasmResource *, int, int, int, int *, int *);
    Bool (*ancestorRun)(X11WasmResource *, int, int, int *, int *);
    void (*syncTree)(X11WasmResource *);
    void (*forgetSelection)(X11WasmResource *, BrowserClient *);
    void (*freeWindow)(X11WasmResource *);
    void (*wireEvent)(X11WasmWire *, unsigned char *, XEvent *, int);
} BrowserShapeHooks;

static inline const BrowserShapeHooks *BrowserGetShapeHooks(void)
{
    return X11WasmExtensionHooks(X11_WASM_SHAPE_MAJOR_OPCODE);
}

/* A resource with private SHAPE data belongs to a server on which SHAPE
 * was installed. The registration is immutable while clients are running. */
static inline Region BrowserClientShape(X11WasmResource *window, int kind)
{
    return window->shape ? BrowserGetShapeHooks()->region(window, kind) : NULL;
}

static inline void BrowserLimitRun(int *size, int distance)
{
    if (size && distance < *size) *size = distance;
}

XRectangle BrowserWindowRectangle(X11WasmResource *window, int kind);

int BrowserDrawableClipsInferiors(
    GC gc,
    X11WasmResource *resourcePtr);

int BrowserHasWindowShape(X11WasmResource *window, int input);

Region BrowserInheritedShape(X11WasmResource *window, int kind);

void BrowserSubtractWindow(Region region, X11WasmResource *child, X11WasmResource *origin);

#endif
