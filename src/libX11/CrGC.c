#include "XlibInt.h"

GContext
XGContextFromGC(
    GC gc)
{
    if (BrowserIsKnownGC(gc) && ((X11WasmGC *)gc)->hasClientGContext)
        return ((X11WasmGC *)gc)->clientGContext;
    return BrowserGCContext(gc);
}

GC
XCreateGC(
    Display *display,
    Drawable drawable,
    unsigned long valueMask,
    XGCValues *values)
{
    X11WasmResource *resourcePtr;
    GC gc;
    GContext gcontext;

    resourcePtr = BrowserDrawableResourceOrError(&display, drawable,
	    X11_WASM_XREQ_CREATE_GC);
    if (resourcePtr == NULL) {
	return NULL;
    }
    if (!BrowserGCValueMaskOrError(&display, valueMask,
	    X11_WASM_XREQ_CREATE_GC)) {
	return NULL;
    }
    if (!BrowserValidateGCValueEnums(&display, valueMask, values,
	    X11_WASM_XREQ_CREATE_GC)) {
	return NULL;
    }
    if (!BrowserValidateGCValueReferences(&display, valueMask, values,
	    resourcePtr->depth, resourcePtr->screen, X11_WASM_XREQ_CREATE_GC)) {
	return NULL;
    }
    X11WasmGC *state = ckalloc(sizeof(*state));
    BrowserInitGC(display, state);
    gc = &state->values;
    BrowserApplyGCValues(gc, valueMask, values);
    gcontext = (GContext)X11WasmAllocXId(display);
    BrowserRegisterGC(display, gc, gcontext, resourcePtr);
    (void)XNoOp(display);
    return gc;
}

void
XFlushGC(
    Display *display,
    GC gc)
{
    (void)display;
    (void)gc;
}
