#include "XlibInt.h"

int
BrowserResourceWantsEvent(
    X11WasmResource *resourcePtr,
    long mask)
{
    return (resourcePtr != NULL) && ((resourcePtr->atts.event_mask & mask) != 0);
}

int
BrowserQueueCreateNotify(
    X11WasmResource *resourcePtr)
{
    X11WasmResource *parentPtr;
    XEvent event;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)) {
	return 0;
    }
    parentPtr = BrowserWindowResource(resourcePtr->parent);
    if ((parentPtr == NULL)
	    || !BrowserResourceWantsEvent(parentPtr, SubstructureNotifyMask)) {
	return 0;
    }
    BrowserSetCommonEventFields(&event, CreateNotify,
	    (Window)parentPtr->id, CurrentTime);
    event.xcreatewindow.parent = (Window)parentPtr->id;
    event.xcreatewindow.window = (Window)resourcePtr->id;
    event.xcreatewindow.x = resourcePtr->x;
    event.xcreatewindow.y = resourcePtr->y;
    event.xcreatewindow.width = (int)resourcePtr->width;
    event.xcreatewindow.height = (int)resourcePtr->height;
    event.xcreatewindow.border_width = (int)resourcePtr->borderWidth;
    event.xcreatewindow.override_redirect =
	    resourcePtr->atts.override_redirect;
    return BrowserQueueEvent(&event);
}

int
BrowserQueueMapNotify(
    X11WasmResource *resourcePtr)
{
    X11WasmResource *parentPtr;
    XEvent event;
    int queued = 0;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)) {
	return 0;
    }
    if (BrowserResourceWantsEvent(resourcePtr, StructureNotifyMask)) {
	BrowserSetCommonEventFields(&event, MapNotify, (Window)resourcePtr->id,
		CurrentTime);
	event.xmap.event = (Window)resourcePtr->id;
	event.xmap.window = (Window)resourcePtr->id;
	event.xmap.override_redirect = resourcePtr->atts.override_redirect;
	queued += BrowserQueueEvent(&event);
    }
    parentPtr = BrowserWindowResource(resourcePtr->parent);
    if (BrowserResourceWantsEvent(parentPtr, SubstructureNotifyMask)) {
	BrowserSetCommonEventFields(&event, MapNotify, (Window)parentPtr->id,
		CurrentTime);
	event.xmap.event = (Window)parentPtr->id;
	event.xmap.window = (Window)resourcePtr->id;
	event.xmap.override_redirect = resourcePtr->atts.override_redirect;
	queued += BrowserQueueEvent(&event);
    }
    return queued;
}

int
BrowserQueueMapRequest(
    X11WasmResource *resourcePtr)
{
    X11WasmResource *parentPtr;
    XEvent event;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)) {
	return 0;
    }
    parentPtr = BrowserWindowResource(resourcePtr->parent);
    if (!BrowserResourceWantsEvent(parentPtr, SubstructureRedirectMask)) {
	return 0;
    }
    BrowserSetCommonEventFields(&event, MapRequest, (Window)parentPtr->id,
	    CurrentTime);
    event.xmaprequest.parent = (Window)parentPtr->id;
    event.xmaprequest.window = (Window)resourcePtr->id;
    return BrowserQueueEvent(&event);
}

int
BrowserQueueUnmapNotify(
    X11WasmResource *resourcePtr,
    Bool fromConfigure)
{
    X11WasmResource *parentPtr;
    XEvent event;
    int queued = 0;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)) {
	return 0;
    }
    if (BrowserResourceWantsEvent(resourcePtr, StructureNotifyMask)) {
	BrowserSetCommonEventFields(&event, UnmapNotify,
		(Window)resourcePtr->id, CurrentTime);
	event.xunmap.event = (Window)resourcePtr->id;
	event.xunmap.window = (Window)resourcePtr->id;
	event.xunmap.from_configure = fromConfigure;
	queued += BrowserQueueEvent(&event);
    }
    parentPtr = BrowserWindowResource(resourcePtr->parent);
    if (BrowserResourceWantsEvent(parentPtr, SubstructureNotifyMask)) {
	BrowserSetCommonEventFields(&event, UnmapNotify,
		(Window)parentPtr->id, CurrentTime);
	event.xunmap.event = (Window)parentPtr->id;
	event.xunmap.window = (Window)resourcePtr->id;
	event.xunmap.from_configure = fromConfigure;
	queued += BrowserQueueEvent(&event);
    }
    return queued;
}

int
BrowserQueueReparentNotify(
    X11WasmResource *resourcePtr,
    Window oldParent,
    Window newParent,
    int x,
    int y)
{
    X11WasmResource *oldParentPtr;
    X11WasmResource *newParentPtr;
    XEvent event;
    int queued = 0;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)) {
	return 0;
    }
    if (BrowserResourceWantsEvent(resourcePtr, StructureNotifyMask)) {
	BrowserSetCommonEventFields(&event, ReparentNotify,
		(Window)resourcePtr->id, CurrentTime);
	event.xreparent.event = (Window)resourcePtr->id;
	event.xreparent.window = (Window)resourcePtr->id;
	event.xreparent.parent = newParent;
	event.xreparent.x = x;
	event.xreparent.y = y;
	event.xreparent.override_redirect =
		resourcePtr->atts.override_redirect;
	queued += BrowserQueueEvent(&event);
    }
    oldParentPtr = BrowserWindowResource(oldParent);
    if (BrowserResourceWantsEvent(oldParentPtr, SubstructureNotifyMask)) {
	BrowserSetCommonEventFields(&event, ReparentNotify, oldParent,
		CurrentTime);
	event.xreparent.event = oldParent;
	event.xreparent.window = (Window)resourcePtr->id;
	event.xreparent.parent = newParent;
	event.xreparent.x = x;
	event.xreparent.y = y;
	event.xreparent.override_redirect =
		resourcePtr->atts.override_redirect;
	queued += BrowserQueueEvent(&event);
    }
    newParentPtr = BrowserWindowResource(newParent);
    if ((newParent != oldParent)
	    && BrowserResourceWantsEvent(newParentPtr, SubstructureNotifyMask)) {
	BrowserSetCommonEventFields(&event, ReparentNotify, newParent,
		CurrentTime);
	event.xreparent.event = newParent;
	event.xreparent.window = (Window)resourcePtr->id;
	event.xreparent.parent = newParent;
	event.xreparent.x = x;
	event.xreparent.y = y;
	event.xreparent.override_redirect =
		resourcePtr->atts.override_redirect;
	queued += BrowserQueueEvent(&event);
    }
    return queued;
}

int
BrowserQueueDestroyNotify(
    X11WasmResource *resourcePtr)
{
    X11WasmResource *parentPtr;
    XEvent event;
    int queued = 0;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)) {
	return 0;
    }
    if (BrowserResourceWantsEvent(resourcePtr, StructureNotifyMask)) {
	BrowserSetCommonEventFields(&event, DestroyNotify,
		(Window)resourcePtr->id, CurrentTime);
	event.xdestroywindow.event = (Window)resourcePtr->id;
	event.xdestroywindow.window = (Window)resourcePtr->id;
	queued += BrowserQueueEvent(&event);
    }
    parentPtr = BrowserWindowResource(resourcePtr->parent);
    if (BrowserResourceWantsEvent(parentPtr, SubstructureNotifyMask)) {
	BrowserSetCommonEventFields(&event, DestroyNotify,
		(Window)parentPtr->id, CurrentTime);
	event.xdestroywindow.event = (Window)parentPtr->id;
	event.xdestroywindow.window = (Window)resourcePtr->id;
	queued += BrowserQueueEvent(&event);
    }
    return queued;
}

int
BrowserQueueConfigureNotify(
    X11WasmResource *resourcePtr,
    Window above)
{
    X11WasmResource *parentPtr;
    XEvent event;
    int queued = 0;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)) {
	return 0;
    }
    if (BrowserResourceWantsEvent(resourcePtr, StructureNotifyMask)) {
	BrowserSetCommonEventFields(&event, ConfigureNotify,
		(Window)resourcePtr->id, CurrentTime);
	event.xconfigure.event = (Window)resourcePtr->id;
	event.xconfigure.window = (Window)resourcePtr->id;
	event.xconfigure.x = resourcePtr->x;
	event.xconfigure.y = resourcePtr->y;
	event.xconfigure.width = (int)resourcePtr->width;
	event.xconfigure.height = (int)resourcePtr->height;
	event.xconfigure.border_width = (int)resourcePtr->borderWidth;
	event.xconfigure.above = above;
	event.xconfigure.override_redirect = resourcePtr->atts.override_redirect;
	queued += BrowserQueueEvent(&event);
    }
    parentPtr = BrowserWindowResource(resourcePtr->parent);
    if (BrowserResourceWantsEvent(parentPtr, SubstructureNotifyMask)) {
	BrowserSetCommonEventFields(&event, ConfigureNotify,
		(Window)parentPtr->id, CurrentTime);
	event.xconfigure.event = (Window)parentPtr->id;
	event.xconfigure.window = (Window)resourcePtr->id;
	event.xconfigure.x = resourcePtr->x;
	event.xconfigure.y = resourcePtr->y;
	event.xconfigure.width = (int)resourcePtr->width;
	event.xconfigure.height = (int)resourcePtr->height;
	event.xconfigure.border_width = (int)resourcePtr->borderWidth;
	event.xconfigure.above = above;
	event.xconfigure.override_redirect = resourcePtr->atts.override_redirect;
	queued += BrowserQueueEvent(&event);
    }
    return queued;
}

int
BrowserQueueConfigureRequest(
    X11WasmResource *resourcePtr,
    unsigned int valueMask,
    XWindowChanges *changes)
{
    X11WasmResource *parentPtr;
    XEvent event;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)) {
	return 0;
    }
    parentPtr = BrowserWindowResource(resourcePtr->parent);
    if (!BrowserResourceWantsEvent(parentPtr, SubstructureRedirectMask)) {
	return 0;
    }
    BrowserSetCommonEventFields(&event, ConfigureRequest,
	    (Window)parentPtr->id, CurrentTime);
    event.xconfigurerequest.parent = (Window)parentPtr->id;
    event.xconfigurerequest.window = (Window)resourcePtr->id;
    event.xconfigurerequest.x = (valueMask & CWX)
	    ? changes->x : resourcePtr->x;
    event.xconfigurerequest.y = (valueMask & CWY)
	    ? changes->y : resourcePtr->y;
    event.xconfigurerequest.width = (valueMask & CWWidth)
	    ? changes->width : (int)resourcePtr->width;
    event.xconfigurerequest.height = (valueMask & CWHeight)
	    ? changes->height : (int)resourcePtr->height;
    event.xconfigurerequest.border_width = (valueMask & CWBorderWidth)
	    ? changes->border_width : (int)resourcePtr->borderWidth;
    event.xconfigurerequest.above = (valueMask & CWSibling)
	    ? changes->sibling : None;
    event.xconfigurerequest.detail = (valueMask & CWStackMode)
	    ? changes->stack_mode : Above;
    event.xconfigurerequest.value_mask = valueMask;
    return BrowserQueueEvent(&event);
}

int
BrowserQueueResizeRequest(
    X11WasmResource *resourcePtr,
    unsigned int valueMask,
    XWindowChanges *changes)
{
    XEvent event;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)
	    || (changes == NULL)
	    || !BrowserResourceWantsEvent(resourcePtr, ResizeRedirectMask)) {
	return 0;
    }
    BrowserSetCommonEventFields(&event, ResizeRequest,
	    (Window)resourcePtr->id, CurrentTime);
    event.xresizerequest.window = (Window)resourcePtr->id;
    event.xresizerequest.width = (valueMask & CWWidth)
	    ? changes->width : (int)resourcePtr->width;
    event.xresizerequest.height = (valueMask & CWHeight)
	    ? changes->height : (int)resourcePtr->height;
    return BrowserQueueEvent(&event);
}

int
BrowserQueueCirculateNotify(
    X11WasmResource *resourcePtr,
    int place)
{
    X11WasmResource *parentPtr;
    XEvent event;
    int queued = 0;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)) {
	return 0;
    }
    if (BrowserResourceWantsEvent(resourcePtr, StructureNotifyMask)) {
	BrowserSetCommonEventFields(&event, CirculateNotify,
		(Window)resourcePtr->id, CurrentTime);
	event.xcirculate.event = (Window)resourcePtr->id;
	event.xcirculate.window = (Window)resourcePtr->id;
	event.xcirculate.place = place;
	queued += BrowserQueueEvent(&event);
    }
    parentPtr = BrowserWindowResource(resourcePtr->parent);
    if (BrowserResourceWantsEvent(parentPtr, SubstructureNotifyMask)) {
	BrowserSetCommonEventFields(&event, CirculateNotify,
		(Window)parentPtr->id, CurrentTime);
	event.xcirculate.event = (Window)parentPtr->id;
	event.xcirculate.window = (Window)resourcePtr->id;
	event.xcirculate.place = place;
	queued += BrowserQueueEvent(&event);
    }
    return queued;
}

int
BrowserQueueCirculateRequest(
    X11WasmResource *resourcePtr,
    int place)
{
    X11WasmResource *parentPtr;
    XEvent event;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)) {
	return 0;
    }
    parentPtr = BrowserWindowResource(resourcePtr->parent);
    if (!BrowserResourceWantsEvent(parentPtr, SubstructureRedirectMask)) {
	return 0;
    }
    BrowserSetCommonEventFields(&event, CirculateRequest,
	    (Window)parentPtr->id, CurrentTime);
    event.xcirculaterequest.parent = (Window)parentPtr->id;
    event.xcirculaterequest.window = (Window)resourcePtr->id;
    event.xcirculaterequest.place = place;
    return BrowserQueueEvent(&event);
}

int
BrowserQueueGravityNotify(
    X11WasmResource *resourcePtr)
{
    XEvent event;
    int queued = 0;

    if (resourcePtr == NULL || resourcePtr->type != X11_WASM_RESOURCE_WINDOW) {
        return 0;
    }
    BrowserSetCommonEventFields(&event, GravityNotify, resourcePtr->id, CurrentTime);
    event.xgravity.window = resourcePtr->id;
    event.xgravity.x = resourcePtr->x;
    event.xgravity.y = resourcePtr->y;
    if (BrowserResourceWantsEvent(resourcePtr, StructureNotifyMask)) {
        event.xgravity.event = resourcePtr->id;
        queued += BrowserQueueEvent(&event);
    }
    X11WasmResource *parent = BrowserWindowParentResource(resourcePtr);
    if (BrowserResourceWantsEvent(parent, SubstructureNotifyMask)) {
        event.xgravity.event = parent->id;
        queued += BrowserQueueEvent(&event);
    }
    return queued;
}

int
BrowserQueueColormapNotify(
    X11WasmResource *resourcePtr,
    Colormap colormap,
    Bool isNew,
    int state)
{
    XEvent event;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)
	    || !BrowserResourceWantsEvent(resourcePtr, ColormapChangeMask)) {
	return 0;
    }
    BrowserSetCommonEventFields(&event, ColormapNotify,
	    (Window)resourcePtr->id, CurrentTime);
    event.xcolormap.window = (Window)resourcePtr->id;
    event.xcolormap.colormap = colormap;
    event.xcolormap.new = isNew;
    event.xcolormap.state = state;
    return BrowserQueueEvent(&event);
}

void
BrowserNotifyWindowColormap(
    X11WasmResource *resourcePtr,
    Colormap oldColormap)
{
    Colormap colormap;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)) {
	return;
    }
    colormap = resourcePtr->atts.colormap;
    if (colormap == oldColormap) {
	return;
    }
    (void)BrowserQueueColormapNotify(resourcePtr, colormap, True,
	    colormap == *BrowserScreenInstalledColormap(resourcePtr->screen) ? ColormapInstalled : ColormapUninstalled);
}
