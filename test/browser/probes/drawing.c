#include "XlibInt.h"
#include "callbacks.h"

static unsigned long
BrowserTestReadWindowPixel(Display *display, Drawable drawable, int x, int y)
{
    XImage *image = XGetImage(display, drawable, x, y, 1, 1, AllPlanes, ZPixmap);
    unsigned long pixel = image ? XGetPixel(image, 0, 0) : ~0UL;

    if (image) {
	XDestroyImage(image);
    }
    return pixel;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestWindowBackgroundReadback(void)
{
    Display *display = X11WasmGetDisplay(NULL);
    Window root = DefaultRootWindow(display);
    Window window = XCreateSimpleWindow(display, root, 0, 0, 6, 4, 0, 0, 0x123456);
    Window parent = None;
    Window tiled = None;
    Pixmap tile = None;
    GC gc = XCreateGC(display, window, 0, NULL);
    XSetWindowAttributes atts;
    int result = 10;

    atts.bit_gravity = NorthWestGravity;
    XChangeWindowAttributes(display, window, CWBitGravity, &atts);
    XMapWindow(display, window);
    XSetWindowBackground(display, window, 0x00ff00);
    if (BrowserTestReadWindowPixel(display, window, 0, 0) != 0x123456) {
	goto cleanup;
    }
    EM_ASM({
	const context = Module.x11WasmBackend.getContext($0);
	context.fillStyle = "rgba(0, 0, 0, 0.5)";
	context.fillRect(3, 2, 1, 1);
    }, window);
    if (BrowserTestReadWindowPixel(display, window, 3, 2) != 0x091a2b) {
	goto cleanup;
    }
    XSetForeground(display, gc, 0x0000ff);
    XFillRectangle(display, window, gc, 2, 1, 1, 1);
    XResizeWindow(display, window, 8, 5);
    result = 11;
    if ((BrowserTestReadWindowPixel(display, window, 7, 4) != 0x00ff00)
	    || (BrowserTestReadWindowPixel(display, window, 0, 0) != 0x123456)
	    || (BrowserTestReadWindowPixel(display, window, 2, 1) != 0x0000ff)) {
	goto cleanup;
    }
    XClearArea(display, window, 0, 0, 1, 1, False);
    result = 12;
    if ((BrowserTestReadWindowPixel(display, window, 0, 0) != 0x00ff00)
	    || (BrowserTestReadWindowPixel(display, window, 1, 0) != 0x123456)) {
	goto cleanup;
    }
    tile = XCreatePixmap(display, window, 2, 1, DefaultDepth(display, 0));
    XSetForeground(display, gc, 0xff0000);
    XFillRectangle(display, tile, gc, 0, 0, 1, 1);
    XSetForeground(display, gc, 0x0000ff);
    XFillRectangle(display, tile, gc, 1, 0, 1, 1);
    XSetWindowBackgroundPixmap(display, window, tile);
    XClearWindow(display, window);
    result = 13;
    if ((BrowserTestReadWindowPixel(display, window, 0, 0) != 0xff0000)
	    || (BrowserTestReadWindowPixel(display, window, 1, 0) != 0x0000ff)
	    || (BrowserTestReadWindowPixel(display, window, 2, 0) != 0xff0000)) {
	goto cleanup;
    }
    atts.background_pixmap = tile;
    tiled = XCreateWindow(display, root, 40, 20, 4, 4, 0,
	    CopyFromParent, InputOutput, CopyFromParent, CWBackPixmap, &atts);
    XMapWindow(display, tiled);
    if ((BrowserTestReadWindowPixel(display, tiled, 1, 1) != 0x0000ff)
	    || (BrowserTestReadWindowPixel(display, tiled, 2, 1) != 0xff0000)) {
	goto cleanup;
    }
    parent = XCreateSimpleWindow(display, root, 20, 20, 20, 20, 0, 0, 0xabcdef);
    atts.background_pixmap = ParentRelative;
    Window child = XCreateWindow(display, parent, 3, 4, 4, 4, 0,
	    CopyFromParent, InputOutput, CopyFromParent, CWBackPixmap, &atts);
    XMapWindow(display, parent);
    XMapWindow(display, child);
    result = 14;
    if (BrowserTestReadWindowPixel(display, child, 1, 1) != 0xabcdef) {
	goto cleanup;
    }
    XSetWindowBackgroundPixmap(display, child, None);
    XClearWindow(display, child);
    if (BrowserTestReadWindowPixel(display, child, 1, 1) != 0xabcdef) {
	goto cleanup;
    }
    result = 1;
cleanup:
    if (parent) XDestroyWindow(display, parent);
    if (tiled) XDestroyWindow(display, tiled);
    XDestroyWindow(display, window);
    if (tile) XFreePixmap(display, tile);
    XFreeGC(display, gc);
    BrowserClearEventQueue();
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestClearAreaApis(void)
{
    Display *display;
    XSetWindowAttributes attributes;
    XEvent event;
    Window window = None;
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    memset(&attributes, 0, sizeof(attributes));
    attributes.event_mask = ExposureMask;
    window = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 8, 6, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    CWEventMask, &attributes);
    if ((window == None) || (XMapWindow(display, window) != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    if (XClearArea(display, window, -2, -1, 4, 3, True) != Success) {
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != Expose)
	    || (event.xexpose.window != window)
	    || (event.xexpose.x != 0)
	    || (event.xexpose.y != 0)
	    || (event.xexpose.width != 2)
	    || (event.xexpose.height != 2)
	    || (event.xexpose.count != 0)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    if (XClearArea(display, window, 2, 1, 4, 3, False) != Success) {
	goto cleanup;
    }
    if (XEventsQueued(display, QueuedAlready) != 0) {
	goto cleanup;
    }
    if (XClearArea(display, window, 99, 0, 0, 0, True) != Success) {
	goto cleanup;
    }
    if (XEventsQueued(display, QueuedAlready) != 0) {
	goto cleanup;
    }
    if (XClearArea(display, window, 9, 0, 2, 1, True) != Success) {
	goto cleanup;
    }
    if (XEventsQueued(display, QueuedAlready) != 0) {
	goto cleanup;
    }
    result = 1;

cleanup:
    BrowserClearEventQueue();
    if (window != None) {
	(void)XDestroyWindow(display, window);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE unsigned int
X11WasmTestGCClipRendering(void)
{
    Display *display;
    GC gc = NULL;
    Region emptyRegion = NULL;
    Region clipRegion = NULL;
    Window window = None;
    XRectangle clips[2];
    XRectangle regionRect;
    unsigned int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    window = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 80,
	    40, 0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    gc = (window != None) ? XCreateGC(display, window, 0, NULL) : NULL;
    emptyRegion = XCreateRegion();
    clipRegion = XCreateRegion();
    if ((window == None) || (gc == NULL) || (emptyRegion == NULL)
	    || (clipRegion == NULL)
	    || (XMapWindow(display, window) != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    if ((XSetForeground(display, gc, 0x0000ffUL) != Success)
	    || (XFillRectangle(display, window, gc, 0, 0, 80, 40)
		    != Success)) {
	goto cleanup;
    }
    clips[0].x = 10;
    clips[0].y = 10;
    clips[0].width = 16;
    clips[0].height = 18;
    clips[1].x = 46;
    clips[1].y = 10;
    clips[1].width = 16;
    clips[1].height = 18;
    if ((XSetClipRectangles(display, gc, 0, 0, clips, 2, Unsorted)
		    != Success)
	    || (XSetForeground(display, gc, 0xff0000UL) != Success)
	    || (XFillRectangle(display, window, gc, 0, 0, 80, 40)
		    != Success)) {
	goto cleanup;
    }
    regionRect.x = 30;
    regionRect.y = 30;
    regionRect.width = 12;
    regionRect.height = 6;
    (void)XUnionRectWithRegion(&regionRect, clipRegion, clipRegion);
    if ((XSetRegion(display, gc, clipRegion) != Success)
	    || (XSetForeground(display, gc, 0x00ff00UL) != Success)
	    || (XFillRectangle(display, window, gc, 0, 0, 80, 40)
		    != Success)) {
	goto cleanup;
    }
    if ((XSetRegion(display, gc, emptyRegion) != Success)
	    || (XSetForeground(display, gc, 0xffff00UL) != Success)
	    || (XFillRectangle(display, window, gc, 0, 0, 80, 40)
		    != Success)) {
	goto cleanup;
    }
    result = (unsigned int)BrowserJsXId(window);
    window = None;

cleanup:
    BrowserClearEventQueue();
    if (emptyRegion != NULL) {
	XDestroyRegion(emptyRegion);
    }
    if (clipRegion != NULL) {
	XDestroyRegion(clipRegion);
    }
    if (gc != NULL) {
	(void)XFreeGC(display, gc);
    }
    if (window != None) {
	(void)XDestroyWindow(display, window);
    }
    BrowserClearEventQueue();
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestInferiorPointClipping(void)
{
    Display *d = X11WasmGetDisplay(NULL);
    Window parent = XCreateSimpleWindow(d, DefaultRootWindow(d), 0, 0, 32, 32, 0, 0, 0);
    Window lower = XCreateSimpleWindow(d, parent, 3, 3, 16, 16, 0, 0, 0x11);
    Window upper = XCreateSimpleWindow(d, parent, 4, 4, 12, 12, 1, 0, 0x22);
    Window nested = XCreateSimpleWindow(d, upper, 1, 1, 8, 8, 0, 0, 0x33);
    Window input = XCreateWindow(d, parent, 0, 0, 32, 32, 0, 0, InputOnly,
            CopyFromParent, 0, NULL);
    GC gc = XCreateGC(d, parent, 0, NULL);
    XRectangle clip = { 0, 0, 1, 1 };
    XPoint points[] = { { 8, 8 }, { 1, 0 } };
    XMapWindow(d, parent);
    XMapWindow(d, lower);
    XMapWindow(d, upper);
    XMapWindow(d, nested);
    XMapWindow(d, input);
    XSetFunction(d, gc, GXxor);
    XSetForeground(d, gc, 0xff);
    XSetSubwindowMode(d, gc, IncludeInferiors);
    XSetClipRectangles(d, gc, 8, 8, &clip, 1, Unsorted);
    XDrawPoints(d, parent, gc, points, 2, CoordModePrevious);
    int ok = BrowserTestReadWindowPixel(d, nested, 2, 2) == (0x33 ^ 0xff) &&
            BrowserTestReadWindowPixel(d, nested, 3, 2) == 0x33;
    XUnmapWindow(d, upper);
    ok = ok && BrowserTestReadWindowPixel(d, lower, 5, 5) == 0x11;
    XDrawPoint(d, parent, gc, 8, 8);
    ok = ok && BrowserTestReadWindowPixel(d, lower, 5, 5) == (0x11 ^ 0xff);
    XFreeGC(d, gc);
    XDestroyWindow(d, parent);
    return ok;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestInferiorImageCopy(void)
{
    Display *d = X11WasmGetDisplay(NULL);
    Window parent = XCreateSimpleWindow(d, DefaultRootWindow(d), 0, 0, 8, 4, 0, 0, 0);
    Window lower = XCreateSimpleWindow(d, parent, 2, 1, 4, 2, 0, 0, 0x11);
    Window upper = XCreateSimpleWindow(d, parent, 3, 1, 2, 2, 0, 0, 0x22);
    GC gc = XCreateGC(d, parent, 0, NULL);
    XMapWindow(d, parent);
    XMapWindow(d, lower);
    XMapWindow(d, upper);
    XSetSubwindowMode(d, gc, IncludeInferiors);
    for (int x = 0; x < 8; ++x) {
        XSetForeground(d, gc, x + 1);
        XDrawPoint(d, parent, gc, x, 2);
    }
    XRectangle clip = { 0, 0, 3, 1 };
    XSetClipRectangles(d, gc, 3, 2, &clip, 1, Unsorted);
    XCopyArea(d, parent, parent, gc, 0, 2, 7, 1, 1, 2);
    int ok = BrowserTestReadWindowPixel(d, lower, 0, 1) == 3 &&
            BrowserTestReadWindowPixel(d, upper, 0, 1) == 3 &&
            BrowserTestReadWindowPixel(d, upper, 1, 1) == 4 &&
            BrowserTestReadWindowPixel(d, lower, 3, 1) == 5 &&
            BrowserTestReadWindowPixel(d, parent, 6, 2) == 7;
    XUnmapWindow(d, upper);
    ok = ok && BrowserTestReadWindowPixel(d, lower, 1, 1) == 0x11;
    XFreeGC(d, gc);
    XDestroyWindow(d, parent);
    return ok;
}

EMSCRIPTEN_KEEPALIVE unsigned int
X11WasmTestSubwindowModeRendering(void)
{
    Display *display;
    GC gc = NULL;
    Window parent = None;
    Window child = None;
    unsigned int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 48,
	    32, 0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    child = (parent != None) ? XCreateWindow(display, parent, 18, 8, 12,
	    12, 0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL) : None;
    gc = (parent != None) ? XCreateGC(display, parent, 0, NULL) : NULL;
    if ((parent == None) || (child == None) || (gc == NULL)
	    || (XMapWindow(display, parent) != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    if ((XSetForeground(display, gc, 0x0000ffUL) != Success)
	    || (XFillRectangle(display, parent, gc, 0, 0, 48, 32)
		    != Success)
	    || (XMapWindow(display, child) != Success)
	    || (XFillRectangle(display, child, gc, 0, 0, 12, 12) != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    if ((XSetSubwindowMode(display, gc, ClipByChildren) != Success)
	    || (XSetForeground(display, gc, 0xff0000UL) != Success)
	    || (XFillRectangle(display, parent, gc, 0, 0, 24, 32)
		    != Success)
	    || (XSetSubwindowMode(display, gc, IncludeInferiors) != Success)
	    || (XSetForeground(display, gc, 0x00ff00UL) != Success)
	    || (XFillRectangle(display, parent, gc, 24, 0, 24, 32)
		    != Success)) {
	goto cleanup;
    }
    result = (unsigned int)BrowserJsXId(parent);
    parent = None;
    child = None;

cleanup:
    BrowserClearEventQueue();
    if (gc != NULL) {
	(void)XFreeGC(display, gc);
    }
    if (child != None) {
	(void)XDestroyWindow(display, child);
    }
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
    }
    BrowserClearEventQueue();
    return result;
}

EMSCRIPTEN_KEEPALIVE unsigned int
X11WasmTestCopyAreaSelfOverlapRendering(void)
{
    static const unsigned long colors[] = {
	0xff0000UL, 0x00ff00UL, 0x0000ffUL,
	0xffff00UL, 0x00ffffUL, 0xff00ffUL
    };
    Display *display;
    GC gc = NULL;
    Window window = None;
    unsigned int result = 0;
    unsigned int i;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    window = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 8, 6, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen), 0, NULL);
    gc = (window != None) ? XCreateGC(display, window, 0, NULL) : NULL;
    if ((window == None) || (gc == NULL)
	    || (XMapWindow(display, window) != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    if (XSetGraphicsExposures(display, gc, False) != Success) {
	goto cleanup;
    }
    for (i = 0; i < sizeof(colors) / sizeof(colors[0]); i++) {
	if ((XSetForeground(display, gc, colors[i]) != Success)
		|| (XFillRectangle(display, window, gc, (int)i, 0, 1, 6)
			!= Success)) {
	    goto cleanup;
	}
    }
    if ((XCopyArea(display, window, window, gc, 0, 0, 5, 3, 1, 0)
		    != Success)
	    || (XCopyArea(display, window, window, gc, 1, 3, 5, 3, 0, 3)
		    != Success)) {
	goto cleanup;
    }
    result = (unsigned int)BrowserJsXId(window);
    window = None;

cleanup:
    BrowserClearEventQueue();
    if (gc != NULL) {
	(void)XFreeGC(display, gc);
    }
    if (window != None) {
	(void)XDestroyWindow(display, window);
    }
    BrowserClearEventQueue();
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestPutImageClipBacking(void)
{
    Display *display;
    GC gc = NULL;
    Pixmap pixmap = None;
    XImage image;
    XImage *readback = NULL;
    XRectangle clipRect;
    unsigned char imageData[4 * 2 * 4];
    int result = 0;
    int x, y;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    memset(&image, 0, sizeof(image));
    memset(imageData, 0, sizeof(imageData));
    image.width = 4;
    image.height = 2;
    image.format = ZPixmap;
    image.data = (char *)imageData;
    image.byte_order = LSBFirst;
    image.bitmap_unit = 32;
    image.bitmap_bit_order = LSBFirst;
    image.bitmap_pad = 32;
    image.depth = DefaultDepth(display, DefaultScreen(display));
    if (XInitImage(&image) == 0) {
	goto cleanup;
    }
    pixmap = XCreatePixmap(display, (Drawable)x11wasm_browserDisplay.rootWindow,
	    4, 2, (unsigned int)image.depth);
    gc = (pixmap != None) ? XCreateGC(display, pixmap, 0, NULL) : NULL;
    if ((pixmap == None) || (gc == NULL)) {
	goto cleanup;
    }

    for (y = 0; y < 2; y++) {
	for (x = 0; x < 4; x++) {
	    (void)XPutPixel(&image, x, y, 0x0000ffUL);
	}
    }
    if (XPutImage(display, pixmap, gc, &image, 0, 0, 0, 0, 4, 2)
	    != Success) {
	goto cleanup;
    }

    for (y = 0; y < 2; y++) {
	for (x = 0; x < 4; x++) {
	    (void)XPutPixel(&image, x, y, 0xff0000UL);
	}
    }
    clipRect.x = 1;
    clipRect.y = 0;
    clipRect.width = 2;
    clipRect.height = 2;
    if ((XSetClipRectangles(display, gc, 0, 0, &clipRect, 1, Unsorted)
		    != Success)
	    || (XPutImage(display, pixmap, gc, &image, 0, 0, 0, 0, 4, 2)
		    != Success)) {
	goto cleanup;
    }

    readback = XGetImage(display, pixmap, 0, 0, 4, 2, AllPlanes, ZPixmap);
    if ((readback != NULL)
	    && (XGetPixel(readback, 0, 0) == 0x0000ffUL)
	    && (XGetPixel(readback, 1, 0) == 0xff0000UL)
	    && (XGetPixel(readback, 2, 1) == 0xff0000UL)
	    && (XGetPixel(readback, 3, 1) == 0x0000ffUL)) {
	result = 1;
    }

cleanup:
    if (readback != NULL) {
	(void)XDestroyImage(readback);
    }
    if (gc != NULL) {
	(void)XFreeGC(display, gc);
    }
    if (pixmap != None) {
	(void)XFreePixmap(display, pixmap);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestCopyRequestsComplete(void)
{
    Display *display;
    GC gc = NULL;
    Window source = None;
    Window target = None;
    unsigned long before;
    unsigned long afterArea;
    unsigned long afterPlane;
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    source = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 8, 6, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen), 0, NULL);
    target = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 10, 0, 8, 6, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen), 0, NULL);
    gc = (source != None) ? XCreateGC(display, source, 0, NULL) : NULL;
    if ((source == None) || (target == None) || (gc == NULL)
	    || (XMapWindow(display, source) != Success)
	    || (XMapWindow(display, target) != Success)
	    || (XSetGraphicsExposures(display, gc, False) != Success)
	    || (XSetForeground(display, gc, 0x00ff00UL) != Success)
	    || (XFillRectangle(display, source, gc, 0, 0, 8, 6)
		    != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    before = LastKnownRequestProcessed(display);
    if (XCopyArea(display, source, target, gc, 0, 0, 4, 3, 1, 1)
	    != Success) {
	goto cleanup;
    }
    afterArea = LastKnownRequestProcessed(display);
    if (XCopyPlane(display, source, target, gc, 0, 0, 4, 3, 1, 1, 1)
	    != Success) {
	goto cleanup;
    }
    afterPlane = LastKnownRequestProcessed(display);
    if ((afterArea != before + 1UL) || (afterPlane != before + 2UL)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    BrowserClearEventQueue();
    if (gc != NULL) {
	(void)XFreeGC(display, gc);
    }
    if (target != None) {
	(void)XDestroyWindow(display, target);
    }
    if (source != None) {
	(void)XDestroyWindow(display, source);
    }
    BrowserClearEventQueue();
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestDrawRequestsComplete(void)
{
    Display *display;
    Drawable drawable;
    XPoint points[4];
    XSegment segments[2];
    XRectangle rectangles[2];
    XArc arcs[2];
    unsigned long before;
    unsigned long expected;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    drawable = (Drawable)x11wasm_browserDisplay.rootWindow;
    memset(points, 0, sizeof(points));
    memset(segments, 0, sizeof(segments));
    memset(rectangles, 0, sizeof(rectangles));
    memset(arcs, 0, sizeof(arcs));
    points[1].x = 2;
    points[2].x = 4;
    points[2].y = 2;
    points[3].y = 4;
    segments[0].x2 = 4;
    segments[1].y1 = 1;
    segments[1].x2 = 4;
    segments[1].y2 = 1;
    rectangles[0].width = 2;
    rectangles[0].height = 3;
    rectangles[1].x = 3;
    rectangles[1].y = 1;
    rectangles[1].width = 4;
    rectangles[1].height = 2;
    arcs[0].width = 4;
    arcs[0].height = 4;
    arcs[0].angle2 = 90 * 64;
    arcs[1].x = 4;
    arcs[1].width = 4;
    arcs[1].height = 4;
    arcs[1].angle2 = 180 * 64;

    before = LastKnownRequestProcessed(display);
    expected = before;
#define CHECK_DRAW_REQUEST(call) do { \
	if ((call) != Success) { \
	    return 0; \
	} \
	expected++; \
	if (LastKnownRequestProcessed(display) != expected) { \
	    return 0; \
	} \
    } while (0)

    CHECK_DRAW_REQUEST(XDrawPoint(display, drawable, NULL, 0, 0));
    CHECK_DRAW_REQUEST(XDrawPoints(display, drawable, NULL, points, 4,
	    CoordModeOrigin));
    CHECK_DRAW_REQUEST(XDrawLine(display, drawable, NULL, 0, 0, 4, 4));
    CHECK_DRAW_REQUEST(XDrawLines(display, drawable, NULL, points, 4,
	    CoordModeOrigin));
    CHECK_DRAW_REQUEST(XDrawSegments(display, drawable, NULL, segments, 2));
    CHECK_DRAW_REQUEST(XDrawRectangle(display, drawable, NULL, 0, 0, 3, 2));
    CHECK_DRAW_REQUEST(XDrawRectangles(display, drawable, NULL, rectangles,
	    2));
    CHECK_DRAW_REQUEST(XDrawArc(display, drawable, NULL, 0, 0, 4, 4, 0,
	    90 * 64));
    CHECK_DRAW_REQUEST(XDrawArcs(display, drawable, NULL, arcs, 2));
    CHECK_DRAW_REQUEST(XFillPolygon(display, drawable, NULL, points, 4,
	    Convex, CoordModeOrigin));
    CHECK_DRAW_REQUEST(XFillRectangle(display, drawable, NULL, 0, 0, 3, 2));
    CHECK_DRAW_REQUEST(XFillRectangles(display, drawable, NULL, rectangles,
	    2));
    CHECK_DRAW_REQUEST(XFillArc(display, drawable, NULL, 0, 0, 4, 4, 0,
	    90 * 64));
    CHECK_DRAW_REQUEST(XFillArcs(display, drawable, NULL, arcs, 2));

#undef CHECK_DRAW_REQUEST
    return 1;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestGCRequestsComplete(void)
{
    Display *display;
    GC gc = NULL;
    GC destGC = NULL;
    Pixmap tile = None;
    Pixmap stipple = None;
    Font font = None;
    XGCValues values;
    XRectangle clipRect;
    char dashes[2];
    unsigned long before;
    unsigned long expected;
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    memset(&values, 0, sizeof(values));
    memset(&clipRect, 0, sizeof(clipRect));
    dashes[0] = 1;
    dashes[1] = 2;
    clipRect.width = 1;
    clipRect.height = 1;
    tile = XCreatePixmap(display, (Drawable)x11wasm_browserDisplay.rootWindow, 1, 1,
	    (unsigned int)DefaultDepth(display, screen));
    stipple = XCreatePixmap(display, (Drawable)x11wasm_browserDisplay.rootWindow, 1,
	    1, 1);
    font = XLoadFont(display, "fixed");
    if ((tile == None) || (stipple == None) || (font == None)) {
	goto cleanup;
    }

    before = LastKnownRequestProcessed(display);
    expected = before;
#define CHECK_GC_REQUEST(call) do { \
	if ((call) != Success) { \
	    goto cleanup; \
	} \
	expected++; \
	if (LastKnownRequestProcessed(display) != expected) { \
	    goto cleanup; \
	} \
    } while (0)
#define CHECK_GC_CREATE(target, call) do { \
	target = (call); \
	if ((target) == NULL) { \
	    goto cleanup; \
	} \
	expected++; \
	if (LastKnownRequestProcessed(display) != expected) { \
	    goto cleanup; \
	} \
    } while (0)

    CHECK_GC_CREATE(gc, XCreateGC(display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 0, NULL));
    CHECK_GC_CREATE(destGC, XCreateGC(display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 0, NULL));
    values.foreground = 0x010203UL;
    CHECK_GC_REQUEST(XChangeGC(display, gc, GCForeground, &values));
    CHECK_GC_REQUEST(XCopyGC(display, gc, GCForeground | GCBackground,
	    destGC));
    CHECK_GC_REQUEST(XSetForeground(display, gc, 0x112233UL));
    CHECK_GC_REQUEST(XSetBackground(display, gc, 0x445566UL));
    CHECK_GC_REQUEST(XSetPlaneMask(display, gc, AllPlanes));
    CHECK_GC_REQUEST(XSetState(display, gc, 0x010203UL, 0x040506UL, GXcopy,
	    AllPlanes));
    CHECK_GC_REQUEST(XSetFont(display, gc, font));
    CHECK_GC_REQUEST(XSetFunction(display, gc, GXxor));
    CHECK_GC_REQUEST(XSetGraphicsExposures(display, gc, False));
    CHECK_GC_REQUEST(XSetSubwindowMode(display, gc, IncludeInferiors));
    CHECK_GC_REQUEST(XSetFillStyle(display, gc, FillSolid));
    CHECK_GC_REQUEST(XSetFillRule(display, gc, WindingRule));
    CHECK_GC_REQUEST(XSetArcMode(display, gc, ArcChord));
    CHECK_GC_REQUEST(XSetTile(display, gc, tile));
    CHECK_GC_REQUEST(XSetStipple(display, gc, stipple));
    CHECK_GC_REQUEST(XSetClipMask(display, gc, None));
    CHECK_GC_REQUEST(XSetClipOrigin(display, gc, 1, 2));
    CHECK_GC_REQUEST(XSetTSOrigin(display, gc, 3, 4));
    CHECK_GC_REQUEST(XSetLineAttributes(display, gc, 1, LineSolid, CapButt,
	    JoinMiter));
    CHECK_GC_REQUEST(XSetDashes(display, gc, 1, dashes, 2));
    CHECK_GC_REQUEST(XSetClipRectangles(display, gc, 0, 0, &clipRect, 1,
	    Unsorted));
    CHECK_GC_REQUEST(XSetRegion(display, gc, NULL));
    CHECK_GC_REQUEST(XFreeGC(display, destGC));
    destGC = NULL;
    CHECK_GC_REQUEST(XFreeGC(display, gc));
    gc = NULL;
    result = 1;

#undef CHECK_GC_CREATE
#undef CHECK_GC_REQUEST

cleanup:
    if (destGC != NULL) {
	(void)XFreeGC(display, destGC);
    }
    if (gc != NULL) {
	(void)XFreeGC(display, gc);
    }
    if (stipple != None) {
	(void)XFreePixmap(display, stipple);
    }
    if (tile != None) {
	(void)XFreePixmap(display, tile);
    }
    if (font != None) {
	(void)XUnloadFont(display, font);
    }
    BrowserClearEventQueue();
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestUnicodeEscapeTextDrawing(void)
{
    Display *display = &x11wasm_browserDisplay.display;
    Pixmap pixmap = None;
    GC gc = NULL;
    Font font = None;
    XFontStruct *fontStruct = NULL;
    XChar2b unicodeText[2];
    XTextItem textItems[1];
    const char escapedText[] = "\\u65e5\\u672c";
    int escapedWidth;
    int unicodeWidth;
    int result = 0;

    BrowserInitDisplay();
    unicodeText[0].byte1 = 0x65;
    unicodeText[0].byte2 = 0xe5;
    unicodeText[1].byte1 = 0x67;
    unicodeText[1].byte2 = 0x2c;
    pixmap = XCreatePixmap(display,
	    RootWindow(display, DefaultScreen(display)), 160, 40,
	    (unsigned int)DefaultDepth(display, DefaultScreen(display)));
    gc = (pixmap != None) ? XCreateGC(display, (Drawable)pixmap, 0, NULL)
	    : NULL;
    font = XLoadFont(display, "Helvetica 16");
    fontStruct = (font != None) ? XQueryFont(display, font) : NULL;
    if ((pixmap == None) || (gc == NULL) || (font == None)
	    || (fontStruct == NULL)
	    || (XSetFont(display, gc, font) != Success)) {
	goto cleanup;
    }
    escapedWidth = XTextWidth(fontStruct, escapedText,
	    (int)strlen(escapedText));
    unicodeWidth = XTextWidth16(fontStruct, unicodeText, 2);
    if ((escapedWidth <= 0) || (escapedWidth != unicodeWidth)) {
	goto cleanup;
    }
    memset(textItems, 0, sizeof(textItems));
    textItems[0].chars = (char *)escapedText;
    textItems[0].nchars = (int)strlen(escapedText);
    if ((XDrawString(display, (Drawable)pixmap, gc, 2, 16, escapedText,
		    (int)strlen(escapedText)) != Success)
	    || (XDrawText(display, (Drawable)pixmap, gc, 2, 34, textItems, 1)
		    != Success)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    if (fontStruct != NULL) {
	XFreeFontInfo(NULL, fontStruct, 1);
    }
    if (font != None) {
	(void)XUnloadFont(display, font);
    }
    if (gc != NULL) {
	(void)XFreeGC(display, gc);
    }
    if (pixmap != None) {
	(void)XFreePixmap(display, pixmap);
    }
    return result;
}
