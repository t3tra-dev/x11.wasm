#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/shape.h>
#include <emscripten.h>
#include <X11Wasm/Browser.h>
#include <string.h>

EMSCRIPTEN_KEEPALIVE unsigned int
X11WasmTestGeometryWindow(void)
{
    Display *display = X11WasmGetDisplay(NULL);
    Window window = XCreateSimpleWindow(display, DefaultRootWindow(display),
	    19, 23, 137, 88, 0, 0, 0);

    XSelectInput(display, window, StructureNotifyMask);
    XMapWindow(display, window);
    return (unsigned int)window;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestGeometryValue(unsigned int window, int field)
{
    Display *display = X11WasmGetDisplay(NULL);
    Window root;
    int x, y;
    unsigned int width, height, border, depth;

    if (!XGetGeometry(display, window, &root, &x, &y, &width, &height,
	    &border, &depth)) {
	return -1;
    }
    switch (field) {
    case 0: return x;
    case 1: return y;
    case 2: return (int)width;
    case 3: return (int)height;
    default: return (int)border;
    }
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestGeometryConfigure(unsigned int window, unsigned int mask,
    int x, int y, int width, int height, int border)
{
    XWindowChanges changes;

    memset(&changes, 0, sizeof(changes));
    changes.x = x;
    changes.y = y;
    changes.width = width;
    changes.height = height;
    changes.border_width = border;
    return XConfigureWindow(X11WasmGetDisplay(NULL), window, mask, &changes);
}

EMSCRIPTEN_KEEPALIVE void
X11WasmTestGeometryHints(unsigned int window, int mode)
{
    XSizeHints hints;

    memset(&hints, 0, sizeof(hints));
    if (mode == 1) {
	hints.flags = PMinSize | PMaxSize | PResizeInc | PBaseSize;
	hints.min_width = 100;
	hints.min_height = 50;
	hints.max_width = 220;
	hints.max_height = 160;
	hints.width_inc = 16;
	hints.height_inc = 10;
	hints.base_width = 10;
	hints.base_height = 5;
    } else if (mode == 2) {
	hints.flags = PAspect;
	hints.min_aspect.x = 4;
	hints.min_aspect.y = 3;
	hints.max_aspect.x = 16;
	hints.max_aspect.y = 9;
    } else if (mode == 3) {
	hints.flags = PMinSize | PMaxSize;
	hints.min_width = 200;
	hints.min_height = 150;
	hints.max_width = 220;
	hints.max_height = 160;
    }
    XSetWMNormalHints(X11WasmGetDisplay(NULL), window, &hints);
}

EMSCRIPTEN_KEEPALIVE unsigned int
X11WasmTestGeometryHit(int x, int y)
{
    Display *display = X11WasmGetDisplay(NULL);
    Window root = DefaultRootWindow(display);
    Window child = None;
    int translatedX, translatedY;

    XTranslateCoordinates(display, root, root, x, y,
	    &translatedX, &translatedY, &child);
    return (unsigned int)child;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestGeometryWmState(unsigned int window, int action, int value)
{
    Display *display = X11WasmGetDisplay(NULL);
    Atom property = XInternAtom(display, "WM_STATE", False);
    Atom type;
    int format, result = -1;
    unsigned long count, after;
    unsigned char *data = NULL;
    XEvent event;

    switch (action) {
    case 1: return XIconifyWindow(display, window, value);
    case 2: return XWithdrawWindow(display, window, value);
    case 3: return XMapWindow(display, window);
    case 4: {
	XWMHints hints;
	memset(&hints, 0, sizeof(hints));
	hints.flags = StateHint;
	hints.initial_state = value;
	return XSetWMHints(display, window, &hints);
    }
    case 5: return XDeleteProperty(display, window, property);
    case 7: {
	int i, length;
	Atom *properties = XListProperties(display, window, &length);
	result = 0;
	for (i = 0; i < length; i++) {
	    if (properties[i] == property) result++;
	}
	XFree(properties);
	return result;
    }
    case 8:
	result = 0;
	while (XCheckTypedWindowEvent(display, window, PropertyNotify, &event)) {
	    if (event.xproperty.atom == property) result++;
	}
	return result;
    case 9: {
	long state[2] = {value, None};
	return XChangeProperty(display, window, property, property, 32,
		PropModeReplace, (unsigned char *)state, 2);
    }
    case 10: {
	XWindowAttributes attributes;
	return XGetWindowAttributes(display, window, &attributes)
		? attributes.map_state : -1;
    }
    case 11: return XUnmapWindow(display, window);
    case 12: XSelectInput(display, window, StructureNotifyMask | PropertyChangeMask);
	return 1;
    default: break;
    }
    if ((XGetWindowProperty(display, window, property, 0, 2,
	    action == 6, property, &type, &format, &count, &after, &data)
	    == Success) && (type == property) && (format == 32)
	    && (count == 2) && (after == 0) && (data != NULL)) {
	result = (int)((long *)data)[0];
    }
    XFree(data);
    return result;
}

EMSCRIPTEN_KEEPALIVE unsigned int
X11WasmTestIndexedWindow(void)
{
    Display *display = X11WasmGetDisplay(NULL);
    int screen = DefaultScreen(display);
    Window root = RootWindow(display, screen);
    XVisualInfo visual;
    if (!XMatchVisualInfo(display, screen, 8, PseudoColor, &visual)) return None;

    Colormap map = XCreateColormap(display, root, visual.visual, AllocAll);
    if (!map) return None;
    XColor colors[] = {
        { .pixel = 13, .red = 65535, .flags = DoRed | DoGreen | DoBlue },
        { .pixel = 14, .red = 65535, .flags = DoRed | DoGreen | DoBlue },
    };
    XStoreColors(display, map, colors, 2);
    XSetWindowAttributes attributes = { .colormap = map, .border_pixel = 0 };
    Window window = XCreateWindow(display, root, 0, 0, 2, 1, 0, visual.depth,
            InputOutput, visual.visual, CWColormap | CWBorderPixel, &attributes);
    if (!window) return None;
    XMapWindow(display, window);
    GC gc = XCreateGC(display, window, 0, NULL);
    for (int i = 0; i < 2; i++) {
        XSetForeground(display, gc, colors[i].pixel);
        XDrawPoint(display, window, gc, i, 0);
    }
    XFreeGC(display, gc);
    return window;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestRecolorIndexedWindow(Window window)
{
    Display *display = X11WasmGetDisplay(NULL);
    XWindowAttributes attributes;
    if (!XGetWindowAttributes(display, window, &attributes) ||
            attributes.depth != 8 || attributes.visual->class != PseudoColor) return 0;
    XColor color = { .pixel = 14, .green = 65535, .flags = DoRed | DoGreen | DoBlue };
    XStoreColor(display, attributes.colormap, &color);
    XImage *image = XGetImage(display, window, 0, 0, 2, 1, AllPlanes, ZPixmap);
    if (!image) return 0;
    int ok = image->depth == 8 && image->bits_per_pixel == 8 &&
            XGetPixel(image, 0, 0) == 13 && XGetPixel(image, 1, 0) == 14;
    XDestroyImage(image);
    return ok;
}

EMSCRIPTEN_KEEPALIVE unsigned int
X11WasmTestGrayWindow(unsigned short level)
{
    Display *display = X11WasmGetDisplay(NULL);
    int screen = DefaultScreen(display);
    Window root = RootWindow(display, screen);
    XVisualInfo vi;
    if (!XMatchVisualInfo(display, screen, 8, GrayScale, &vi)) return None;
    Colormap map = XCreateColormap(display, root, vi.visual, AllocAll);
    XColor color = { .pixel = 7, .red = level, .green = level, .blue = level,
            .flags = DoRed | DoGreen | DoBlue };
    XStoreColor(display, map, &color);
    XSetWindowAttributes attributes = { .colormap = map, .background_pixel = 7, .border_pixel = 7 };
    Window window = XCreateWindow(display, root, 0, 0, 16, 16, 1, vi.depth,
            InputOutput, vi.visual, CWColormap | CWBackPixel | CWBorderPixel, &attributes);
    if (!window) return None;
    XMapWindow(display, window);
    XClearWindow(display, window);
    return window;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestRedrawGrayWindow(Window window)
{
    Display *display = X11WasmGetDisplay(NULL);
    GC gc = XCreateGC(display, window, 0, NULL);
    XSetForeground(display, gc, 7);
    XFillRectangle(display, window, gc, 3, 5, 9, 7);
    XFreeGC(display, gc);
    XImage *image = XGetImage(display, window, 0, 0, 16, 16, AllPlanes, ZPixmap);
    if (!image) return 0;
    int ok = image->depth == 8;
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++)
            if (XGetPixel(image, x, y) != 7) ok = 0;
    XDestroyImage(image);
    return ok;
}

/* Check the precise exposed pixels while a canvas is hidden, resized or clipped. */
static int
ExposureMatches(Display *display, Window window, int x, int y, int width, int height)
{
    Region actual = XCreateRegion();
    Region expected = XCreateRegion();
    XRectangle wanted = {x, y, width, height};
    if (width && height) XUnionRectWithRegion(&wanted, expected, expected);
    XEvent event;
    unsigned long pixels = 0;
    while (XCheckTypedWindowEvent(display, window, Expose, &event)) {
        XRectangle part = {event.xexpose.x, event.xexpose.y, event.xexpose.width, event.xexpose.height};
        XUnionRectWithRegion(&part, actual, actual);
        pixels += (unsigned long)part.width * part.height;
    }
    int ok = XEqualRegion(actual, expected) && pixels == (unsigned long)width * height;
    XDestroyRegion(actual);
    XDestroyRegion(expected);
    return ok;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestBackingStore(void)
{
    Display *display = XOpenDisplay(NULL);
    Window root = DefaultRootWindow(display);
    Window parent = XCreateSimpleWindow(display, root, 0, 0, 16, 16, 0, 0, 0);
    XMapWindow(display, parent);
    XSetWindowAttributes attrs = {.backing_store = Always, .bit_gravity = NorthWestGravity,
            .background_pixel = 0, .event_mask = ExposureMask};
    Window window = XCreateWindow(display, parent, 12, 0, 8, 8, 0, CopyFromParent, InputOutput,
            CopyFromParent, CWBackingStore | CWBitGravity | CWBackPixel | CWEventMask, &attrs);
    GC gc = XCreateGC(display, window, 0, NULL);
    XSetForeground(display, gc, 0xd03627);
    XFillRectangle(display, window, gc, 0, 0, 8, 8);
    if (!ExposureMatches(display, window, 0, 0, 8, 8)) return __LINE__;

    /* The right half of the window falls outside its parent. Copy the backing
     * pixels while unmapped, and later move them inside for XGetImage. */
    Pixmap copy = XCreatePixmap(display, root, 8, 8, DefaultDepth(display, DefaultScreen(display)));
    XCopyArea(display, window, copy, gc, 0, 0, 8, 8, 0, 0);
    XImage *image = XGetImage(display, copy, 7, 7, 1, 1, AllPlanes, ZPixmap);
    if (!image || XGetPixel(image, 0, 0) != 0xd03627) return __LINE__;
    XDestroyImage(image);
    XMapWindow(display, window);
    XMoveWindow(display, window, 1, 1);
    if (!ExposureMatches(display, window, 0, 0, 0, 0)) return __LINE__;

    /* Client drawing is clipped by mapped children. Removing the child makes
     * only its old rectangle drawable again. */
    Window child = XCreateSimpleWindow(display, window, 2, 3, 2, 3, 0, 0, 0);
    XMapWindow(display, child);
    XFillRectangle(display, window, gc, 0, 0, 8, 8);
    XUnmapWindow(display, child);
    if (!ExposureMatches(display, window, 2, 3, 2, 3)) return __LINE__;

    XUnmapWindow(display, window);
    XResizeWindow(display, window, 10, 8);
    if (!ExposureMatches(display, window, 8, 0, 2, 8)) return __LINE__;
    XMapWindow(display, window);
    if (!ExposureMatches(display, window, 0, 0, 0, 0)) return __LINE__;
    image = XGetImage(display, window, 7, 7, 1, 1, AllPlanes, ZPixmap);
    if (!image || XGetPixel(image, 0, 0) != 0xd03627) return __LINE__;
    XDestroyImage(image);
    attrs.bit_gravity = ForgetGravity;
    XChangeWindowAttributes(display, window, CWBitGravity, &attrs);
    XResizeWindow(display, window, 6, 8);
    if (!ExposureMatches(display, window, 0, 0, 6, 8)) return __LINE__;

    XRectangle left = {0, 0, 4, 8};
    XShapeCombineRectangles(display, window, ShapeClip, 0, 0, &left, 1, ShapeSet, Unsorted);
    if (!ExposureMatches(display, window, 0, 0, 0, 0)) return __LINE__;
    XShapeCombineMask(display, window, ShapeClip, 0, 0, None, ShapeSet);
    if (!ExposureMatches(display, window, 4, 0, 2, 8)) return __LINE__;

    attrs.backing_store = WhenMapped;
    XChangeWindowAttributes(display, window, CWBackingStore, &attrs);
    XUnmapWindow(display, window);
    XFillRectangle(display, window, gc, 0, 0, 6, 8);
    XMapWindow(display, window);
    if (!ExposureMatches(display, window, 0, 0, 6, 8)) return __LINE__;
    image = XGetImage(display, window, 1, 1, 1, 1, AllPlanes, ZPixmap);
    if (!image || XGetPixel(image, 0, 0) != 0) return __LINE__;
    XDestroyImage(image);
    XFreeGC(display, gc);
    XFreePixmap(display, copy);
    XDestroyWindow(display, parent);
    XCloseDisplay(display);
    return 0;
}
