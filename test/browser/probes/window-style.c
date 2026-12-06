#include "XlibInt.h"

EMSCRIPTEN_KEEPALIVE unsigned int
X11WasmTestInheritedWindowStyleSync(int usePixmap)
{
    Display *display;
    Window parent = None;
    Window child = None;
    Pixmap backgroundPixmap = None;
    Pixmap borderPixmap = None;
    Cursor cursor = None;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 12, 12, 32,
	    24, 0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    child = XCreateWindow(display, parent, 4, 4, 16, 12, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen), 0,
	    NULL);
    if ((parent == None) || (child == None)
	    || (XMapWindow(display, parent) != Success)
	    || (XMapWindow(display, child) != Success)
	    || (XSetWindowBackgroundPixmap(display, child,
		    (Pixmap)ParentRelative) != Success)
	    || (XSetWindowBorderPixmap(display, child,
		    (Pixmap)CopyFromParent) != Success)) {
	goto error;
    }
    cursor = XCreateFontCursor(display, XC_xterm);
    if ((cursor == None)
	    || (XDefineCursor(display, parent, cursor) != Success)
	    || (XFreeCursor(display, cursor) != Success)) {
	goto error;
    }
    cursor = None;

    if (usePixmap) {
	backgroundPixmap = XCreatePixmap(display, x11wasm_browserDisplay.rootWindow, 2,
		2, (unsigned int)DefaultDepth(display, screen));
	borderPixmap = XCreatePixmap(display, x11wasm_browserDisplay.rootWindow, 2, 2,
		(unsigned int)DefaultDepth(display, screen));
	if ((backgroundPixmap == None) || (borderPixmap == None)
		|| (XSetWindowBackgroundPixmap(display, parent,
			backgroundPixmap) != Success)
		|| (XSetWindowBorderPixmap(display, parent, borderPixmap)
			!= Success)) {
	    goto error;
	}
    } else if ((XSetWindowBackground(display, parent, 0x112233UL)
	    != Success)
	    || (XSetWindowBorder(display, parent, 0x445566UL) != Success)) {
	goto error;
    }

    return BrowserJsXId(child);

error:
    if (cursor != None) {
	(void)XFreeCursor(display, cursor);
    }
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
    }
    if (backgroundPixmap != None) {
	(void)XFreePixmap(display, backgroundPixmap);
    }
    if (borderPixmap != None) {
	(void)XFreePixmap(display, borderPixmap);
    }
    return 0;
}

EMSCRIPTEN_KEEPALIVE unsigned int
X11WasmTestReparentInheritedWindowStyleSync(void)
{
    Display *display;
    Window oldParent = None;
    Window newParent = None;
    Window child = None;
    Cursor cursor = None;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    oldParent = XCreateSimpleWindow(display, x11wasm_browserDisplay.rootWindow, 4, 4,
	    32, 24, 0, 0x445566UL, 0x112233UL);
    newParent = XCreateSimpleWindow(display, x11wasm_browserDisplay.rootWindow, 40, 4,
	    32, 24, 0, 0xaabbccUL, 0x778899UL);
    child = XCreateWindow(display, oldParent, 2, 2, 16, 12, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen), 0,
	    NULL);
    if ((oldParent == None) || (newParent == None) || (child == None)
	    || (XSetWindowBackgroundPixmap(display, child,
		    (Pixmap)ParentRelative) != Success)
	    || (XSetWindowBorderPixmap(display, child,
		    (Pixmap)CopyFromParent) != Success)) {
	goto error;
    }
    cursor = XCreateFontCursor(display, XC_xterm);
    if ((cursor == None)
	    || (XDefineCursor(display, newParent, cursor) != Success)
	    || (XFreeCursor(display, cursor) != Success)) {
	goto error;
    }
    cursor = None;
    if (XReparentWindow(display, child, newParent, 6, 8) != Success) {
	goto error;
    }
    return BrowserJsXId(child);

error:
    if (cursor != None) {
	(void)XFreeCursor(display, cursor);
    }
    if (oldParent != None) {
	(void)XDestroyWindow(display, oldParent);
    }
    if (newParent != None) {
	(void)XDestroyWindow(display, newParent);
    }
    return 0;
}

EMSCRIPTEN_KEEPALIVE unsigned int
X11WasmTestRecolorCursorWindowStyle(void)
{
    Window window = None;
    Cursor cursor = None;
    XColor foreground;
    XColor background;

    window = XCreateSimpleWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 8, 8, 24, 24, 0, 0, 0);
    cursor = XCreateFontCursor(&x11wasm_browserDisplay.display, XC_watch);
    if ((window == None) || (cursor == None)
	    || (XDefineCursor(&x11wasm_browserDisplay.display, window, cursor)
		    != Success)) {
	goto error;
    }

    foreground.red = 0xffff;
    foreground.green = 0;
    foreground.blue = 0;
    background.red = 0;
    background.green = 0;
    background.blue = 0xffff;
    if (XRecolorCursor(&x11wasm_browserDisplay.display, cursor, &foreground,
	    &background) != Success) {
	goto error;
    }
    return BrowserJsXId(window);

error:
    if (cursor != None) {
	(void)XFreeCursor(&x11wasm_browserDisplay.display, cursor);
    }
    if (window != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, window);
    }
    return 0;
}
