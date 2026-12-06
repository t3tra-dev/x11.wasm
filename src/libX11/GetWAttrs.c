#include "XlibInt.h"

int
XGetWindowAttributes(
    Display *display,
    Window window,
    XWindowAttributes *attributes)
{
    X11WasmResource *resourcePtr;

    if (attributes == NULL) {
	return False;
    }
    memset(attributes, 0, sizeof(XWindowAttributes));
    resourcePtr = BrowserWindowResourceOrError(&display, window,
	    X11_WASM_XREQ_GET_WINDOW_ATTRIBUTES);
    if (resourcePtr == NULL) {
	return False;
    }
    attributes->x = resourcePtr->x;
    attributes->y = resourcePtr->y;
    attributes->width = (int)resourcePtr->width;
    attributes->height = (int)resourcePtr->height;
    attributes->border_width = (int)resourcePtr->borderWidth;
    attributes->depth = (int)resourcePtr->depth;
    attributes->visual = resourcePtr->visual;
    attributes->root = RootWindow(display, resourcePtr->screen);
    attributes->c_class = resourcePtr->c_class;
    attributes->bit_gravity = resourcePtr->atts.bit_gravity;
    attributes->win_gravity = resourcePtr->atts.win_gravity;
    attributes->backing_store = resourcePtr->atts.backing_store;
    attributes->backing_planes = resourcePtr->atts.backing_planes;
    attributes->backing_pixel = resourcePtr->atts.backing_pixel;
    attributes->save_under = resourcePtr->atts.save_under;
    attributes->colormap = (resourcePtr->c_class == InputOnly) ? None
	    : resourcePtr->atts.colormap;
    attributes->map_installed = attributes->colormap == *BrowserScreenInstalledColormap(resourcePtr->screen);
    attributes->map_state = BrowserResourceIsVisible(resourcePtr) ? IsViewable
	    : (resourcePtr->mapped ? IsUnviewable : IsUnmapped);
    attributes->all_event_masks = resourcePtr->atts.event_mask;
    attributes->your_event_mask = BrowserClientMask(resourcePtr, BrowserClientForDisplay(display));
    attributes->do_not_propagate_mask =
	    resourcePtr->atts.do_not_propagate_mask;
    attributes->override_redirect = resourcePtr->atts.override_redirect;
    attributes->screen = ScreenOfDisplay(display, resourcePtr->screen);
    return True;
}
