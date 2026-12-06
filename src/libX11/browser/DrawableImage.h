#ifndef X11WASM_BROWSER_DRAWABLE_IMAGE_H
#define X11WASM_BROWSER_DRAWABLE_IMAGE_H

#include "XlibInt.h"

typedef struct {
    XImage *image;
    GC gc;
    int srcX, srcY, destX, destY;
} BrowserImageTransfer;

XImage *BrowserReadDrawableImage(Display *display, X11WasmResource *resourcePtr, int x, int y,
        unsigned int width, unsigned int height, unsigned long planeMask, int format);

void BrowserPutVisibleImage(X11WasmResource *window, BrowserImageTransfer *transfer,
        const XRectangle *region);

#endif
