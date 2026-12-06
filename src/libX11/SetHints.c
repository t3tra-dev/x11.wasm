#include "browser/WMPropertyList.h"

int
XSetClassHint(
    Display *display,
    Window window,
    XClassHint *hints)
{
    const char *resName = ((hints != NULL) && (hints->res_name != NULL))
	    ? hints->res_name : "";
    const char *resClass = ((hints != NULL) && (hints->res_class != NULL))
	    ? hints->res_class : "";
    size_t nameLength = strlen(resName);
    size_t classLength = strlen(resClass);
    size_t byteLength = nameLength + classLength + 2U;
    unsigned char *data = (unsigned char *)ckalloc(byteLength);
    int result;

    memcpy(data, resName, nameLength + 1U);
    memcpy(data + nameLength + 1U, resClass, classLength + 1U);
    result = XChangeProperty(display, window, XA_WM_CLASS, XA_STRING, 8,
	    PropModeReplace, data, (int)byteLength);
    ckfree(data);
    return result;
}

int
XSetCommand(
    Display *display,
    Window window,
    char **argv,
    int argc)
{
    unsigned char *data;
    size_t byteLength = 0;
    size_t offset = 0;
    int i, result;

    if ((argv == NULL) || (argc <= 0)) {
	result = XChangeProperty(display, window, XA_WM_COMMAND, XA_STRING, 8,
		PropModeReplace, (const unsigned char *)"", 0);
	return result;
    }
    for (i = 0; i < argc; i++) {
	if (argv[i] != NULL) {
	    byteLength += strlen(argv[i]);
	}
	byteLength++;
    }
    data = (unsigned char *)ckalloc(byteLength);
    for (i = 0; i < argc; i++) {
	size_t length = (argv[i] != NULL) ? strlen(argv[i]) : 0U;

	if (length > 0) {
	    memcpy(data + offset, argv[i], length);
	}
	offset += length;
	data[offset++] = '\0';
    }
    result = XChangeProperty(display, window, XA_WM_COMMAND, XA_STRING, 8,
	    PropModeReplace, data, (int)byteLength);
    ckfree(data);
    return result;
}

int
XSetTransientForHint(
    Display *display,
    Window window,
    Window propWindow)
{
    int result = XChangeProperty(display, window, XA_WM_TRANSIENT_FOR,
	    XA_WINDOW, 32, PropModeReplace,
	    (const unsigned char *)&propWindow, 1);

    return result;
}

int
XSetWMHints(
    Display *display,
    Window window,
    XWMHints *hints)
{
    int result;

    if (hints == NULL) {
	result = XDeleteProperty(display, window, XA_WM_HINTS);
	return result;
    }
    result = XChangeProperty(display, window, XA_WM_HINTS, XA_WM_HINTS, 32,
	    PropModeReplace, (const unsigned char *)hints,
	    (int)(sizeof(XWMHints) / 4U));
    return result;
}

int
XSetSizeHints(
    Display *display,
    Window window,
    XSizeHints *hints,
    Atom property)
{
    XSetWMSizeHints(display, window, hints, property);
    return Success;
}

int
XSetNormalHints(
    Display *display,
    Window window,
    XSizeHints *hints)
{
    return XSetSizeHints(display, window, hints, XA_WM_NORMAL_HINTS);
}

int
XSetZoomHints(
    Display *display,
    Window window,
    XSizeHints *hints)
{
    return XSetSizeHints(display, window, hints, XA_WM_ZOOM_HINTS);
}

EMSCRIPTEN_KEEPALIVE int
XSetIconSizes(
    Display *display,
    Window window,
    XIconSize *sizeList,
    int count)
{
    int nelements;

    if (!BrowserValidatePropertyList(&display, sizeList, count,
	    X11_WASM_XREQ_CHANGE_PROPERTY)) {
	return Success;
    }
    if (count == 0) {
	(void)XDeleteProperty(display, window, XA_WM_ICON_SIZE);
	return Success;
    }
    if (!BrowserPropertyListElementCountOrError(&display, count,
	    sizeof(XIconSize), X11_WASM_XREQ_CHANGE_PROPERTY, &nelements)) {
	return Success;
    }
    return XChangeProperty(display, window, XA_WM_ICON_SIZE, XA_WM_ICON_SIZE,
	    32, PropModeReplace, (const unsigned char *)sizeList,
	    nelements);
}

int
XSetStandardProperties(
    Display *display,
    Window window,
    _Xconst char *windowName,
    _Xconst char *iconName,
    Pixmap iconPixmap,
    char **argv,
    int argc,
    XSizeHints *hints)
{
    XWMHints wmHints;
    XWMHints *wmHintsPtr = NULL;

    memset(&wmHints, 0, sizeof(wmHints));
    if (iconPixmap != None) {
	wmHints.flags = IconPixmapHint;
	wmHints.icon_pixmap = iconPixmap;
	wmHintsPtr = &wmHints;
    }
    BrowserSetWMPropertiesFromStrings(display, window, windowName, iconName,
	    argv, argc, hints, wmHintsPtr, NULL, XStringStyle);
    return Success;
}
