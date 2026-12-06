#include "XlibInt.h"
#include "callbacks.h"

EMSCRIPTEN_KEEPALIVE int
X11WasmTestDisplayModelLimits(void)
{
    Display *display;
    int screen;
    Visual *defaultVisual;
    Visual mismatchedVisual;
    XVisualInfo visualTemplate;
    XVisualInfo visualInfo;
    XVisualInfo *visualList = NULL;
    XPixmapFormatValues *pixmapFormats = NULL;
    int *depthList = NULL;
    int visualCount = -1;
    int pixmapFormatCount = -1;
    int depthCount = -1;
    XErrorHandler oldHandler = NULL;
    int errorHandlerInstalled = 0;
    Window invalidDepthWindow = None;
    Window invalidVisualWindow = None;
    Colormap colormap = None;
    Colormap invalidVisualColormap = None;
    int result = 0;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    defaultVisual = DefaultVisual(display, screen);
    if ((display == NULL) || (screen != 0) || (ScreenCount(display) != 1)
	    || (XScreenCount(display) != 1) || (DefaultScreen(display) != 0)
	    || (RootWindow(display, 0) != x11wasm_browserDisplay.rootWindow)
	    || (DefaultRootWindow(display) != x11wasm_browserDisplay.rootWindow)
	    || (DefaultDepth(display, 0) != 24)
	    || (XDefaultDepth(display, 1) != 0) || (defaultVisual == NULL)) {
	return 10;
    }

    if ((defaultVisual->visualid != 1) || (defaultVisual->c_class != TrueColor)
	    || (defaultVisual->red_mask != 0xff0000UL)
	    || (defaultVisual->green_mask != 0x00ff00UL)
	    || (defaultVisual->blue_mask != 0x0000ffUL)
	    || (defaultVisual->bits_per_rgb != 8)
	    || (defaultVisual->map_entries != 256)) {
	return 11;
    }

    pixmapFormats = XListPixmapFormats(display, &pixmapFormatCount);
    if ((pixmapFormats == NULL) || (pixmapFormatCount != 3)
	    || (pixmapFormats[0].depth != 1)
	    || (pixmapFormats[0].bits_per_pixel != 1)
	    || (pixmapFormats[0].scanline_pad != 32)
	    || (pixmapFormats[1].depth != 24)
	    || (pixmapFormats[1].bits_per_pixel != 32)
	    || (pixmapFormats[1].scanline_pad != 32)) {
	result = 20;
	goto cleanup;
    }

    depthList = XListDepths(display, screen, &depthCount);
    if ((depthList == NULL) || (depthCount != 3) || (depthList[0] != 24)
            || (depthList[1] != 1) || (depthList[2] != 8)) {
	result = 30;
	goto cleanup;
    }
    XFree(depthList);
    depthCount = -1;
    depthList = XListDepths(display, screen + 1, &depthCount);
    if ((depthList != NULL) || (depthCount != -1)) {
	result = 31;
	goto cleanup;
    }

    visualList = XGetVisualInfo(display, VisualNoMask, NULL, &visualCount);
    if ((visualList == NULL) || (visualCount != 4)
	    || (visualList[0].visual != defaultVisual)
	    || (visualList[0].visualid != defaultVisual->visualid)
	    || (visualList[0].screen != 0) || (visualList[0].depth != 24)
	    || (visualList[0].c_class != TrueColor)
	    || (visualList[0].red_mask != 0xff0000UL)
	    || (visualList[0].green_mask != 0x00ff00UL)
	    || (visualList[0].blue_mask != 0x0000ffUL)) {
	result = 40;
	goto cleanup;
    }
    XFree(visualList);
    visualList = NULL;
    memset(&visualTemplate, 0, sizeof(visualTemplate));
    visualTemplate.screen = 0;
    visualTemplate.depth = 24;
    visualTemplate.c_class = TrueColor;
    if (!XMatchVisualInfo(display, 0, 24, TrueColor, &visualInfo)
	    || (visualInfo.visual != defaultVisual)
	    || XMatchVisualInfo(display, 0, 1, TrueColor, &visualInfo)
	    || XMatchVisualInfo(display, 0, 32, TrueColor, &visualInfo)
	    || XMatchVisualInfo(display, 0, 24, PseudoColor, &visualInfo)
	    || XMatchVisualInfo(display, 1, 24, TrueColor, &visualInfo)
	    || XMatchVisualInfo(display, 0, 24, TrueColor, NULL)) {
	result = 41;
	goto cleanup;
    }

    visualList = XGetVisualInfo(
	    display, VisualScreenMask, &visualTemplate, &visualCount);
    if ((visualList == NULL) || (visualCount != 4)) {
	result = 42;
	goto cleanup;
    }
    XFree(visualList);
    visualList = NULL;
    visualTemplate.screen = 1;
    visualList = XGetVisualInfo(
	    display, VisualScreenMask, &visualTemplate, &visualCount);
    if ((visualList != NULL) || (visualCount != 0)) {
	result = 43;
	goto cleanup;
    }
    visualTemplate.screen = 0;
    visualTemplate.depth = 32;
    visualList = XGetVisualInfo(display,
	    VisualScreenMask | VisualDepthMask, &visualTemplate, &visualCount);
    if ((visualList != NULL) || (visualCount != 0)) {
	result = 44;
	goto cleanup;
    }
    visualTemplate.depth = 24;
    visualTemplate.c_class = PseudoColor;
    visualList = XGetVisualInfo(display,
	    VisualScreenMask | VisualDepthMask | VisualClassMask,
	    &visualTemplate, &visualCount);
    if ((visualList != NULL) || (visualCount != 0)) {
	result = 45;
	goto cleanup;
    }

    mismatchedVisual = *defaultVisual;
    mismatchedVisual.visualid++;
    oldHandler = XSetErrorHandler(BrowserTestXErrorHandler);
    errorHandlerInstalled = 1;
    x11wasm_browserTestXErrorCount = 0;
    x11wasm_browserTestLastErrorCode = Success;
    invalidDepthWindow = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0,
	    1, 1, 0, 32, InputOutput, defaultVisual, 0, NULL);
    if ((invalidDepthWindow != None) || (x11wasm_browserTestXErrorCount != 1)
	    || (x11wasm_browserTestLastErrorCode != BadMatch)
	    || (x11wasm_browserTestLastRequestCode != X11_WASM_XREQ_CREATE_WINDOW)) {
	result = 50;
	goto cleanup;
    }
    x11wasm_browserTestXErrorCount = 0;
    x11wasm_browserTestLastErrorCode = Success;
    invalidVisualWindow = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0,
	    1, 1, 0, CopyFromParent, InputOutput, &mismatchedVisual, 0, NULL);
    if ((invalidVisualWindow != None) || (x11wasm_browserTestXErrorCount != 1)
	    || (x11wasm_browserTestLastErrorCode != BadMatch)
	    || (x11wasm_browserTestLastRequestCode != X11_WASM_XREQ_CREATE_WINDOW)) {
	result = 51;
	goto cleanup;
    }
    colormap = XCreateColormap(
	    display, x11wasm_browserDisplay.rootWindow, defaultVisual, AllocNone);
    if (colormap == None) {
	result = 52;
	goto cleanup;
    }
    x11wasm_browserTestXErrorCount = 0;
    x11wasm_browserTestLastErrorCode = Success;
    invalidVisualColormap = XCreateColormap(
	    display, x11wasm_browserDisplay.rootWindow, &mismatchedVisual, AllocNone);
    if ((invalidVisualColormap != None) || (x11wasm_browserTestXErrorCount != 1)
	    || (x11wasm_browserTestLastErrorCode != BadMatch)
	    || (x11wasm_browserTestLastRequestCode != X11_WASM_XREQ_CREATE_COLORMAP)) {
	result = 53;
	goto cleanup;
    }
    result = 1;

cleanup:
    if (errorHandlerInstalled) {
	(void)XSetErrorHandler(oldHandler);
    }
    if (visualList != NULL) {
	XFree(visualList);
    }
    if (pixmapFormats != NULL) {
	XFree(pixmapFormats);
    }
    if (depthList != NULL) {
	XFree(depthList);
    }
    if (colormap != None) {
	(void)XFreeColormap(display, colormap);
    }
    if (invalidVisualColormap != None) {
	(void)XFreeColormap(display, invalidVisualColormap);
    }
    if (invalidDepthWindow != None) {
	(void)XDestroyWindow(display, invalidDepthWindow);
    }
    if (invalidVisualWindow != None) {
	(void)XDestroyWindow(display, invalidVisualWindow);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestColormapApis(void)
{
    Display *display;
    int screen;
    int result = 0;
    XSetWindowAttributes attributes;
    XWindowAttributes windowAttributes;
    Window window = None;
    Colormap colormap = None;
    Colormap *installedColormaps = NULL;
    int installedColormapCount = -1;
    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    memset(&attributes, 0, sizeof(attributes));
    memset(&windowAttributes, 0, sizeof(windowAttributes));
    colormap = XCreateColormap(display, x11wasm_browserDisplay.rootWindow,
	    DefaultVisual(display, screen), AllocNone);
    if (colormap == None) {
	goto cleanup;
    }
    attributes.colormap = colormap;
    window = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 1, 1, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    CWColormap, &attributes);
    if (window == None) {
	goto cleanup;
    }
    if (!XGetWindowAttributes(display, window, &windowAttributes)
	    || (windowAttributes.colormap != colormap)
	    || (windowAttributes.map_installed != False)) {
	goto cleanup;
    }

    if ((XInstallColormap(display, colormap) != Success)
	    || ((installedColormaps = XListInstalledColormaps(display, window,
		    &installedColormapCount)) == NULL)
	    || (installedColormapCount != 1)
	    || (installedColormaps[0] != colormap)
	    || !XGetWindowAttributes(display, window, &windowAttributes)
	    || (windowAttributes.map_installed != True)) {
	goto cleanup;
    }
    XFree(installedColormaps);
    installedColormaps = NULL;
    installedColormapCount = -1;

    if ((XUninstallColormap(display, colormap) != Success)
	    || ((installedColormaps = XListInstalledColormaps(display, window,
		    &installedColormapCount)) == NULL)
	    || (installedColormapCount != 1)
	    || (installedColormaps[0] != x11wasm_browserDisplay.defaultColormap)
	    || !XGetWindowAttributes(display, window, &windowAttributes)
	    || (windowAttributes.map_installed != False)) {
	goto cleanup;
    }

    result = 1;

cleanup:
    if (installedColormaps != NULL) {
	XFree(installedColormaps);
    }
    if (window != None) {
	(void)XDestroyWindow(display, window);
    }
    if (colormap != None) {
	(void)XFreeColormap(display, colormap);
    }
    BrowserClearEventQueue();
    return result;
}
