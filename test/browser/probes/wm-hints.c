#include "browser/WMSizeHints.h"

EMSCRIPTEN_KEEPALIVE int
X11WasmTestGetWindowWMHintsDeletes(
    unsigned int window,
    unsigned int iconWindow,
    unsigned int groupWindow)
{
    Display *display;
    Window xid = (Window)window;
    XWMHints hints;
    XWMHints fetchedHints;
    XWMHints *remainingHints = NULL;
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *data = NULL;
    int result = 0;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    if ((BrowserWindowResource(xid) == NULL)
	    || (BrowserWindowResource((Window)iconWindow) == NULL)
	    || (BrowserWindowResource((Window)groupWindow) == NULL)) {
	return 0;
    }

    memset(&hints, 0, sizeof(hints));
    hints.flags = InputHint | StateHint | IconWindowHint | IconPositionHint
	    | WindowGroupHint;
    hints.input = False;
    hints.initial_state = IconicState;
    hints.icon_window = (Window)iconWindow;
    hints.icon_x = 23;
    hints.icon_y = 31;
    hints.window_group = (Window)groupWindow;

    if ((XSetWMHints(display, xid, &hints) != Success)
	    || (XGetWindowProperty(display, xid, XA_WM_HINTS, 0,
		    (long)(LONG_MAX / 4L), True, XA_WM_HINTS, &actualType,
		    &actualFormat, &nitems, &bytesAfter, &data) != Success)
	    || (actualType != XA_WM_HINTS)
	    || (actualFormat != 32)
	    || (nitems != (sizeof(XWMHints) / 4U))
	    || (bytesAfter != 0)
	    || (data == NULL)) {
	goto cleanup;
    }
    memset(&fetchedHints, 0, sizeof(fetchedHints));
    memcpy(&fetchedHints, data, sizeof(fetchedHints));
    if ((fetchedHints.flags != hints.flags)
	    || (fetchedHints.input != hints.input)
	    || (fetchedHints.initial_state != hints.initial_state)
	    || (fetchedHints.icon_window != hints.icon_window)
	    || (fetchedHints.icon_x != hints.icon_x)
	    || (fetchedHints.icon_y != hints.icon_y)
	    || (fetchedHints.window_group != hints.window_group)) {
	goto cleanup;
    }
    remainingHints = XGetWMHints(display, xid);
    if (remainingHints != NULL) {
	goto cleanup;
    }
    result = 1;

cleanup:
    if (data != NULL) {
	XFree(data);
    }
    if (remainingHints != NULL) {
	XFree(remainingHints);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestGetWindowNormalHintsDeletes(unsigned int window)
{
    Display *display;
    Window xid = (Window)window;
    XSizeHints hints;
    XSizeHints fetchedHints;
    XSizeHints remainingHints;
    long supplied = 0;
    long remainingSupplied = -1;
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *data = NULL;
    int result = 0;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    if (BrowserWindowResource(xid) == NULL) {
	return 0;
    }

    memset(&hints, 0, sizeof(hints));
    hints.flags = PPosition | PSize | PMinSize | PMaxSize | PResizeInc
	    | PAspect | PBaseSize | PWinGravity;
    hints.x = 19;
    hints.y = 23;
    hints.width = 180;
    hints.height = 120;
    hints.min_width = 90;
    hints.min_height = 60;
    hints.max_width = 360;
    hints.max_height = 240;
    hints.width_inc = 6;
    hints.height_inc = 4;
    hints.min_aspect.x = 3;
    hints.min_aspect.y = 2;
    hints.max_aspect.x = 3;
    hints.max_aspect.y = 2;
    hints.base_width = 30;
    hints.base_height = 20;
    hints.win_gravity = SouthEastGravity;

    XSetWMNormalHints(display, xid, &hints);
    if ((XGetWindowProperty(display, xid, XA_WM_NORMAL_HINTS, 0,
		    (long)(LONG_MAX / 4L), True, XA_WM_SIZE_HINTS,
		    &actualType, &actualFormat, &nitems, &bytesAfter,
		    &data) != Success)
	    || (actualType != XA_WM_SIZE_HINTS)
	    || (actualFormat != 32)
	    || (nitems != X11_WASM_SIZE_HINTS_ELEMENTS)
	    || (bytesAfter != 0)
	    || !BrowserDecodeSizeHintsProperty(data, nitems, &fetchedHints,
		    &supplied)) {
	goto cleanup;
    }
    if ((supplied != X11_WASM_SIZE_HINTS_SUPPLIED)
	    || (fetchedHints.flags != hints.flags)
	    || (fetchedHints.x != hints.x)
	    || (fetchedHints.y != hints.y)
	    || (fetchedHints.width != hints.width)
	    || (fetchedHints.height != hints.height)
	    || (fetchedHints.min_width != hints.min_width)
	    || (fetchedHints.min_height != hints.min_height)
	    || (fetchedHints.max_width != hints.max_width)
	    || (fetchedHints.max_height != hints.max_height)
	    || (fetchedHints.width_inc != hints.width_inc)
	    || (fetchedHints.height_inc != hints.height_inc)
	    || (fetchedHints.min_aspect.x != hints.min_aspect.x)
	    || (fetchedHints.min_aspect.y != hints.min_aspect.y)
	    || (fetchedHints.max_aspect.x != hints.max_aspect.x)
	    || (fetchedHints.max_aspect.y != hints.max_aspect.y)
	    || (fetchedHints.base_width != hints.base_width)
	    || (fetchedHints.base_height != hints.base_height)
	    || (fetchedHints.win_gravity != hints.win_gravity)) {
	goto cleanup;
    }

    memset(&remainingHints, 0xff, sizeof(remainingHints));
    if (XGetWMNormalHints(display, xid, &remainingHints, &remainingSupplied)
	    || (remainingSupplied != 0)
	    || (remainingHints.flags != 0)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    if (data != NULL) {
	XFree(data);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestGetWindowCollectionPropertiesDeletes(
    unsigned int window,
    unsigned int colormapWindow)
{
    Display *display;
    Window xid = (Window)window;
    Window colorXid = (Window)colormapWindow;
    Atom protocols[2];
    Atom standardColormapProperty;
    XIconSize iconSizes[2];
    XIconSize *remainingIconSizes = NULL;
    int remainingIconSizeCount = -1;
    Window colormapWindows[2];
    Window *remainingColormapWindows = NULL;
    int remainingColormapWindowCount = -1;
    Atom *remainingProtocols = NULL;
    int remainingProtocolCount = -1;
    XStandardColormap colormaps[2];
    XStandardColormap *remainingColormaps = NULL;
    int remainingColormapCount = -1;
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *iconSizeData = NULL;
    unsigned char *protocolData = NULL;
    unsigned char *colormapWindowData = NULL;
    unsigned char *standardColormapData = NULL;
    int result = 0;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    if ((BrowserWindowResource(xid) == NULL)
	    || (BrowserWindowResource(colorXid) == NULL)) {
	return 0;
    }

    memset(iconSizes, 0, sizeof(iconSizes));
    iconSizes[0].min_width = 12;
    iconSizes[0].min_height = 16;
    iconSizes[0].max_width = 48;
    iconSizes[0].max_height = 64;
    iconSizes[0].width_inc = 6;
    iconSizes[0].height_inc = 8;
    iconSizes[1].min_width = 24;
    iconSizes[1].min_height = 24;
    iconSizes[1].max_width = 96;
    iconSizes[1].max_height = 96;
    iconSizes[1].width_inc = 12;
    iconSizes[1].height_inc = 12;

    protocols[0] = XInternAtom(display, "WM_DELETE_WINDOW", False);
    protocols[1] = XInternAtom(display, "WM_TAKE_FOCUS", False);
    standardColormapProperty = XInternAtom(display,
	    "_X11_WASM_TEST_RGB_MAP_DELETE", False);
    colormapWindows[0] = xid;
    colormapWindows[1] = colorXid;

    memset(colormaps, 0, sizeof(colormaps));
    colormaps[0].colormap = x11wasm_browserDisplay.defaultColormap;
    colormaps[0].red_max = 255;
    colormaps[0].red_mult = 65536;
    colormaps[0].green_max = 255;
    colormaps[0].green_mult = 256;
    colormaps[0].blue_max = 255;
    colormaps[0].blue_mult = 1;
    colormaps[0].base_pixel = 0;
    colormaps[0].visualid = x11wasm_browserDisplay.visual.visualid;
    colormaps[0].killid = ReleaseByFreeingColormap;
    colormaps[1] = colormaps[0];
    colormaps[1].base_pixel = 32;
    colormaps[1].red_max = 31;
    colormaps[1].green_max = 63;
    colormaps[1].blue_max = 31;

    if ((protocols[0] == None) || (protocols[1] == None)
	    || (standardColormapProperty == None)
	    || (XSetIconSizes(display, xid, iconSizes, 2) != Success)
	    || !XSetWMProtocols(display, xid, protocols, 2)
	    || !XSetWMColormapWindows(display, xid, colormapWindows, 2)) {
	goto cleanup;
    }
    XSetRGBColormaps(display, xid, colormaps, 2, standardColormapProperty);

    if ((XGetWindowProperty(display, xid, XA_WM_ICON_SIZE, 0,
		    (long)(LONG_MAX / 4L), True, XA_WM_ICON_SIZE,
		    &actualType, &actualFormat, &nitems, &bytesAfter,
		    &iconSizeData) != Success)
	    || (actualType != XA_WM_ICON_SIZE)
	    || (actualFormat != 32)
	    || (nitems != (sizeof(iconSizes) / 4UL))
	    || (bytesAfter != 0)
	    || (iconSizeData == NULL)
	    || (memcmp(iconSizeData, iconSizes, sizeof(iconSizes)) != 0)) {
	goto cleanup;
    }

    actualType = None;
    actualFormat = 0;
    nitems = 0;
    bytesAfter = 0;
    if ((XGetWindowProperty(display, xid, BrowserWmProtocolsAtom(), 0,
		    (long)(LONG_MAX / 4L), True, XA_ATOM, &actualType,
		    &actualFormat, &nitems, &bytesAfter,
		    &protocolData) != Success)
	    || (actualType != XA_ATOM)
	    || (actualFormat != 32)
	    || (nitems != 2)
	    || (bytesAfter != 0)
	    || (protocolData == NULL)
	    || (BrowserPropertyAtomAt(protocolData, 0) != protocols[0])
	    || (BrowserPropertyAtomAt(protocolData, 1) != protocols[1])) {
	goto cleanup;
    }

    actualType = None;
    actualFormat = 0;
    nitems = 0;
    bytesAfter = 0;
    if ((XGetWindowProperty(display, xid, BrowserWmColormapWindowsAtom(), 0,
		    (long)(LONG_MAX / 4L), True, XA_WINDOW, &actualType,
		    &actualFormat, &nitems, &bytesAfter,
		    &colormapWindowData) != Success)
	    || (actualType != XA_WINDOW)
	    || (actualFormat != 32)
	    || (nitems != 2)
	    || (bytesAfter != 0)
	    || (colormapWindowData == NULL)
	    || ((Window)BrowserPropertyAtomAt(colormapWindowData, 0) != xid)
	    || ((Window)BrowserPropertyAtomAt(colormapWindowData, 1)
		    != colorXid)) {
	goto cleanup;
    }

    actualType = None;
    actualFormat = 0;
    nitems = 0;
    bytesAfter = 0;
    if ((XGetWindowProperty(display, xid, standardColormapProperty, 0,
		    (long)(LONG_MAX / 4L), True, XA_RGB_COLOR_MAP,
		    &actualType, &actualFormat, &nitems, &bytesAfter,
		    &standardColormapData) != Success)
	    || (actualType != XA_RGB_COLOR_MAP)
	    || (actualFormat != 32)
	    || (nitems != (sizeof(colormaps) / 4UL))
	    || (bytesAfter != 0)
	    || (standardColormapData == NULL)
	    || (memcmp(standardColormapData, colormaps, sizeof(colormaps))
		    != 0)) {
	goto cleanup;
    }

    if (XGetIconSizes(display, xid, &remainingIconSizes,
		    &remainingIconSizeCount)
	    || (remainingIconSizes != NULL)
	    || (remainingIconSizeCount != 0)
	    || XGetWMProtocols(display, xid, &remainingProtocols,
		    &remainingProtocolCount)
	    || (remainingProtocols != NULL)
	    || (remainingProtocolCount != -1)
	    || XGetWMColormapWindows(display, xid, &remainingColormapWindows,
		    &remainingColormapWindowCount)
	    || (remainingColormapWindows != NULL)
	    || (remainingColormapWindowCount != -1)
	    || XGetRGBColormaps(display, xid, &remainingColormaps,
		    &remainingColormapCount, standardColormapProperty)
	    || (remainingColormaps != NULL)
	    || (remainingColormapCount != -1)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    if (iconSizeData != NULL) {
	XFree(iconSizeData);
    }
    if (protocolData != NULL) {
	XFree(protocolData);
    }
    if (colormapWindowData != NULL) {
	XFree(colormapWindowData);
    }
    if (standardColormapData != NULL) {
	XFree(standardColormapData);
    }
    if (remainingIconSizes != NULL) {
	XFree(remainingIconSizes);
    }
    if (remainingProtocols != NULL) {
	XFree(remainingProtocols);
    }
    if (remainingColormapWindows != NULL) {
	XFree(remainingColormapWindows);
    }
    if (remainingColormaps != NULL) {
	XFree(remainingColormaps);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestSetZoomHints(unsigned int window, int enabled)
{
    XSizeHints hints;

    BrowserInitDisplay();
    if (!enabled) {
	return XSetZoomHints(&x11wasm_browserDisplay.display, (Window)window, NULL);
    }

    memset(&hints, 0, sizeof(hints));
    hints.flags = PPosition | PSize | PMinSize | PMaxSize | PResizeInc
	    | PAspect | PBaseSize | PWinGravity;
    hints.x = 11;
    hints.y = 13;
    hints.width = 320;
    hints.height = 180;
    hints.min_width = 160;
    hints.min_height = 90;
    hints.max_width = 640;
    hints.max_height = 360;
    hints.width_inc = 8;
    hints.height_inc = 6;
    hints.min_aspect.x = 16;
    hints.min_aspect.y = 9;
    hints.max_aspect.x = 4;
    hints.max_aspect.y = 3;
    hints.base_width = 80;
    hints.base_height = 45;
    hints.win_gravity = SouthEastGravity;
    return XSetZoomHints(&x11wasm_browserDisplay.display, (Window)window, &hints);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestSetWindowIconSizes(
    unsigned int window,
    int enabled)
{
    XIconSize iconSizes[2];

    BrowserInitDisplay();
    if (!enabled) {
	return XSetIconSizes(&x11wasm_browserDisplay.display, (Window)window, NULL, 0);
    }
    iconSizes[0].min_width = 16;
    iconSizes[0].min_height = 16;
    iconSizes[0].max_width = 64;
    iconSizes[0].max_height = 64;
    iconSizes[0].width_inc = 8;
    iconSizes[0].height_inc = 8;
    iconSizes[1].min_width = 32;
    iconSizes[1].min_height = 32;
    iconSizes[1].max_width = 128;
    iconSizes[1].max_height = 128;
    iconSizes[1].width_inc = 16;
    iconSizes[1].height_inc = 16;
    return XSetIconSizes(&x11wasm_browserDisplay.display, (Window)window,
	    iconSizes, 2);
}

EMSCRIPTEN_KEEPALIVE unsigned int
X11WasmTestSetRootIconSizeAndWindowIcon(void)
{
    Atom iconAtom;
    Window window;
    XIconSize iconSize;
    unsigned int *data;
    int count = 2 + (16 * 16) + 2 + (32 * 32);
    int index = 0;
    int i;

    BrowserInitDisplay();
    iconAtom = XInternAtom(&x11wasm_browserDisplay.display, "_NET_WM_ICON", False);
    window = XCreateWindow(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    7, 11, 48, 36, 0, CopyFromParent, InputOutput, NULL, 0, NULL);
    if ((iconAtom == None) || (window == None)) {
	return 0;
    }

    memset(&iconSize, 0, sizeof(iconSize));
    iconSize.min_width = 16;
    iconSize.min_height = 16;
    iconSize.max_width = 16;
    iconSize.max_height = 16;
    iconSize.width_inc = 1;
    iconSize.height_inc = 1;
    if (XSetIconSizes(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    &iconSize, 1) != Success) {
	return 0;
    }

    data = (unsigned int *)ckalloc((size_t)count * sizeof(unsigned int));
    data[index++] = 16;
    data[index++] = 16;
    for (i = 0; i < 16 * 16; i++) {
	data[index++] = 0xffff0000U;
    }
    data[index++] = 32;
    data[index++] = 32;
    for (i = 0; i < 32 * 32; i++) {
	data[index++] = 0xff00ff00U;
    }
    (void)XChangeProperty(&x11wasm_browserDisplay.display, window, iconAtom,
	    XA_CARDINAL, 32, PropModeReplace, (const unsigned char *)data,
	    count);
    ckfree(data);
    return (unsigned int)BrowserJsXId(window);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestSetStandardColormaps(unsigned int window, int enabled)
{
    Atom property;
    XStandardColormap colormaps[2];

    BrowserInitDisplay();
    property = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_TEST_RGB_MAP", False);
    if (!enabled) {
	XSetRGBColormaps(&x11wasm_browserDisplay.display, (Window)window, NULL, 0,
		property);
	return Success;
    }
    memset(colormaps, 0, sizeof(colormaps));
    colormaps[0].colormap = x11wasm_browserDisplay.defaultColormap;
    colormaps[0].red_max = 255;
    colormaps[0].red_mult = 65536;
    colormaps[0].green_max = 255;
    colormaps[0].green_mult = 256;
    colormaps[0].blue_max = 255;
    colormaps[0].blue_mult = 1;
    colormaps[0].base_pixel = 0;
    colormaps[0].visualid = x11wasm_browserDisplay.visual.visualid;
    colormaps[0].killid = ReleaseByFreeingColormap;
    colormaps[1] = colormaps[0];
    colormaps[1].base_pixel = 16;
    colormaps[1].red_max = 31;
    colormaps[1].green_max = 63;
    colormaps[1].blue_max = 31;
    XSetRGBColormaps(&x11wasm_browserDisplay.display, (Window)window, colormaps, 2,
	    property);
    return Success;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestSetWMColormapWindows(
    unsigned int window,
    unsigned int colormapWindow,
    int enabled)
{
    Window windows[2];

    BrowserInitDisplay();
    if (!enabled) {
	return XSetWMColormapWindows(&x11wasm_browserDisplay.display, (Window)window,
		NULL, 0);
    }
    windows[0] = (Window)window;
    windows[1] = (Window)colormapWindow;
    return XSetWMColormapWindows(&x11wasm_browserDisplay.display, (Window)window,
	    windows, 2);
}
