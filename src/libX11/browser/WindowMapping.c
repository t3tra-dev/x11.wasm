#include "XlibInt.h"
#include "browser/XInputHooks.h"
#include "browser/WindowManagement.h"

static void
BrowserDestroyWindowTree(X11WasmResource *resourcePtr)
{
    Window window = (Window)resourcePtr->id;
    while (resourcePtr->firstChildPtr != NULL) {
        BrowserDestroyWindowTree(resourcePtr->firstChildPtr);
    }
    const BrowserXInputHooks *xi = BrowserXInputExtension();
    if (xi) xi->destroyWindow(window);
    BrowserForgetWindowMetadataSource(window);
    (void)BrowserQueueDestroyNotify(resourcePtr);
    (void)X11WasmJsDestroyResource(BrowserJsXId(window));
    X11WasmDeleteResource(window);
}

int
BrowserDestroyWindowResource(X11WasmResource *resourcePtr)
{
    if (resourcePtr != NULL && resourcePtr->type == X11_WASM_RESOURCE_WINDOW
            && !BrowserIsRoot(resourcePtr)) {
        (void)BrowserUnmapWindowResource(resourcePtr, False);
        BrowserDestroyWindowTree(resourcePtr);
    }
    return Success;
}

/* With no background, mapping leaves the existing screen contents in place.
 * Save the parent's visible pixels (including mapped siblings) before this
 * window participates in XGetImage's child composition. */

void
BrowserPreserveMapUnderlay(Display *display, X11WasmResource *window)
{
    X11WasmResource *parent = window->parentPtr;
    Pixmap pixmap;
    int hasPixel;
    if (window->c_class != InputOutput || window->atts.backing_store == Always
            || parent == NULL || parent->depth != window->depth
            || !BrowserResourceIsVisible(parent))
        return;

    BrowserResolveWindowBackgroundStyle(window, &hasPixel, NULL, &pixmap);
    if (hasPixel || pixmap != None)
        return;

    int x = window->x + (int)window->borderWidth;
    int y = window->y + (int)window->borderWidth;
    int dx = 0, dy = 0;
    unsigned int width = window->width, height = window->height;
    if (!BrowserNormalizeCopyArea(parent, window, &x, &y, &width, &height, &dx, &dy))
        return;
    XImage *image = XGetImage(display, parent->id, x, y, width, height, AllPlanes, ZPixmap);
    if (image) {
        XPutImage(display, window->id, NULL, image, 0, 0, dx, dy, width, height);
        XDestroyImage(image);
    }
}

int
BrowserUnmapWindowResource(
    X11WasmResource *resourcePtr,
    Bool fromConfigure)
{
    X11WasmResource *parentPtr;
    X11WasmResource *visibilityRootPtr;
    BrowserVisibilitySnapshot visibilitySnapshot;

    if (resourcePtr == NULL) {
	return Success;
    }
    BrowserReleaseInputForUnviewableWindow(resourcePtr);
    if (!resourcePtr->mapped) {
	return Success;
    }
    parentPtr = BrowserWindowParentResource(resourcePtr);
    visibilityRootPtr = (parentPtr != NULL) ? parentPtr : resourcePtr;
    BrowserCaptureVisibilitySnapshot(visibilityRootPtr, &visibilitySnapshot);
    resourcePtr->mapped = 0;
    (void)X11WasmJsUnmapWindow(BrowserJsXId(resourcePtr->id));
    (void)BrowserQueueUnmapNotify(resourcePtr, fromConfigure);
    BrowserRevertInputFocusForUnviewableWindow(resourcePtr);
    const BrowserXInputHooks *xi = BrowserXInputExtension();
    if (xi) xi->unmapWindow(resourcePtr->id);
    BrowserRefreshVisibilityTree(visibilityRootPtr);
    BrowserQueueNewlyVisibleExposes(visibilityRootPtr, &visibilitySnapshot,
	    (Window)resourcePtr->id);
    BrowserFreeVisibilitySnapshot(&visibilitySnapshot);
    (void)BrowserQueuePointerCrossingEvents(x11wasm_browserDisplay.pointerState,
	    x11wasm_browserDisplay.pointerX, x11wasm_browserDisplay.pointerY, CurrentTime);
    return Success;
}
