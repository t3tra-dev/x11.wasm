#include "XlibInt.h"

int
XWarpPointer(
    Display *display,
    Window src,
    Window dest,
    int srcX,
    int srcY,
    unsigned int srcW,
    unsigned int srcH,
    int destX,
    int destY)
{
    int rootX;
    int rootY;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    (void)display;

    if (!BrowserValidateCard16(&display, (long)srcW, 1,
	    X11_WASM_XREQ_WARP_POINTER)
	    || !BrowserValidateCard16(&display, (long)srcH, 1,
		    X11_WASM_XREQ_WARP_POINTER)) {
	return Success;
    }

    X11WasmResource *source = NULL, *destination = NULL;
    if (src != None) {
        source = BrowserWindowResourceOrError(&display, src, X11_WASM_XREQ_WARP_POINTER);
        if (!source) return Success;
    }
    if (dest != None) {
        destination = BrowserWindowResourceOrError(&display, dest, X11_WASM_XREQ_WARP_POINTER);
        if (!destination) return Success;
    }

    int physicalX, physicalY;
    int screen = BrowserPhysicalPointerPosition(&physicalX, &physicalY);
    if (source) {
	int pointerX = 0;
	int pointerY = 0;
	long long srcRight;
	long long srcBottom;
        if (source->screen != screen) return Success;
        BrowserWindowCoordinatesFromRoot(src, physicalX,
		physicalY, &pointerX, &pointerY);
	if ((pointerX < 0) || (pointerY < 0)
		|| (pointerX >= (int)source->width)
		|| (pointerY >= (int)source->height)) {
	    return Success;
	}
	srcRight = (srcW == 0) ? (long long)source->width
		: (long long)srcX + (long long)srcW;
	srcBottom = (srcH == 0) ? (long long)source->height
		: (long long)srcY + (long long)srcH;
	if (((long long)pointerX < (long long)srcX)
		|| ((long long)pointerX >= srcRight)) {
	    return Success;
	}
	if (((long long)pointerY < (long long)srcY)
		|| ((long long)pointerY >= srcBottom)) {
	    return Success;
	}
    }

    if (destination) {
        screen = destination->screen;
	BrowserWindowRootOffset(dest, &rootX, &rootY);
	rootX += destX;
	rootY += destY;
    } else {
	rootX = physicalX + destX;
	rootY = physicalY + destY;
    }

    BrowserQueuePointerWarp(RootWindow(display, screen), rootX, rootY);
    return Success;
}
