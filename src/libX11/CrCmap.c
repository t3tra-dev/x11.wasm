#include "XlibInt.h"

Colormap
XCreateColormap(
    Display *display,
    Window window,
    Visual *visual,
    int alloc)
{
    X11WasmResource *parent = BrowserWindowResourceOrError(&display, window,
            X11_WASM_XREQ_CREATE_COLORMAP);
    if (!parent) return None;
    if (alloc != AllocNone && alloc != AllocAll) {
        BrowserReportXError(display, BadValue, alloc, X11_WASM_XREQ_CREATE_COLORMAP, 0);
        return None;
    }
    Screen *screen = ScreenOfDisplay(display, parent->screen);
    int depth;
    visual = visual ? BrowserFindVisual(screen, visual->visualid, &depth) :
            BrowserFindVisual(screen, screen->root_visual->visualid, &depth);
    if (!visual || (alloc == AllocAll && !(visual->class & 1))) {
        BrowserReportXError(display, BadMatch, window, X11_WASM_XREQ_CREATE_COLORMAP, 0);
        return None;
    }
    X11WasmResource *map = X11WasmCreateResource(display, X11_WASM_RESOURCE_COLORMAP);
    map->screen = parent->screen;
    map->visual = visual;
    map->depth = depth;
    if (alloc == AllocAll) BrowserInitColormapCells(map, map->clientSerial);
    return map->id;
}
