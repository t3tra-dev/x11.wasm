#include "XlibInt.h"

Pixmap
XCreatePixmap(
    Display *display,
    Drawable drawable,
    unsigned int width,
    unsigned int height,
    unsigned int depth)
{
    X11WasmResource *drawablePtr;
    X11WasmResource *resourcePtr;

    drawablePtr = BrowserDrawableResourceOrError(&display, drawable,
	    X11_WASM_XREQ_CREATE_PIXMAP);
    if (drawablePtr == NULL) {
	return None;
    }
    if (!BrowserValidateCard16(&display, (long)width, 0,
	    X11_WASM_XREQ_CREATE_PIXMAP)) {
	return None;
    }
    if (!BrowserValidateCard16(&display, (long)height, 0,
	    X11_WASM_XREQ_CREATE_PIXMAP)) {
	return None;
    }
    Screen *screen = ScreenOfDisplay(display, drawablePtr->screen);
    int supported = False;
    for (int i = 0; i < screen->ndepths; i++)
        if ((unsigned)screen->depths[i].depth == depth) supported = True;
    if (!BrowserValueOrError(&display, depth, supported, X11_WASM_XREQ_CREATE_PIXMAP))
        return None;
    resourcePtr = X11WasmCreateResource(display, X11_WASM_RESOURCE_PIXMAP);
    resourcePtr->screen = drawablePtr->screen;
    resourcePtr->width = width;
    resourcePtr->height = height;
    resourcePtr->depth = depth;
    resourcePtr->atts.colormap = (drawablePtr->atts.colormap != None)
	    ? drawablePtr->atts.colormap : screen->cmap;
    (void)X11WasmJsCreatePixmap(BrowserJsXId(resourcePtr->id),
	    BrowserJsXId(drawable), width, height, depth);
    return (Pixmap)resourcePtr->id;
}
