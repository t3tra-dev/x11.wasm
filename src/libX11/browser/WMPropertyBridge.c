#include "XlibInt.h"

void
BrowserSetWindowTitle(
    Window window,
    const char *title,
    int updatesDocument)
{
    Window titleWindow = BrowserWindowMetadataTarget(window);

    (void)X11WasmJsSetWindowTitle(BrowserJsXId(titleWindow),
	    (title != NULL) ? title : "", (title != NULL) ? (int)strlen(title) : 0,
	    updatesDocument);
}

void
BrowserSetWindowIconName(
    Window window,
    const char *iconName)
{
    Window iconWindow = BrowserWindowMetadataTarget(window);

    (void)X11WasmJsSetWindowIconName(BrowserJsXId(iconWindow),
	    (iconName != NULL) ? iconName : "",
	    (iconName != NULL) ? (int)strlen(iconName) : 0);
}

void
BrowserSetWindowTransientFor(
    Window window,
    Window transientFor)
{
    Window targetWindow = BrowserWindowMetadataTarget(window);
    Window transientWindow = (transientFor != None)
	    ? BrowserWindowMetadataTarget(transientFor) : None;

    (void)X11WasmJsSetWindowTransientFor(BrowserJsXId(targetWindow),
	    BrowserJsXId(transientWindow));
    BrowserSyncTransientStacking();
}

void
BrowserSetWindowCommand(
    Window window,
    char **argv,
    int argc)
{
    X11WasmDString command;
    Window commandWindow = BrowserWindowMetadataTarget(window);
    int i;

    X11WasmDStringInit(&command);
    for (i = 0; i < argc; i++) {
	X11WasmDStringAppendElement(&command, (argv[i] != NULL) ? argv[i] : "");
    }
    (void)X11WasmJsSetWindowCommand(BrowserJsXId(commandWindow),
	    X11WasmDStringValue(&command), X11WasmDStringLength(&command));
    X11WasmDStringFree(&command);
}

void
BrowserSetWindowClientMachine(
    Window window,
    const char *clientMachine,
    int clientMachineLength)
{
    Window clientWindow = BrowserWindowMetadataTarget(window);

    (void)X11WasmJsSetWindowClientMachine(BrowserJsXId(clientWindow),
	    (clientMachine != NULL) ? clientMachine : "",
	    (clientMachine != NULL) ? clientMachineLength : 0);
}

void
BrowserSetWindowClassHint(
    Window window,
    const char *resName,
    const char *resClass)
{
    Window classWindow = BrowserWindowMetadataTarget(window);

    (void)X11WasmJsSetWindowClassHint(BrowserJsXId(classWindow),
	    (resName != NULL) ? resName : "",
	    (resName != NULL) ? (int)strlen(resName) : 0,
	    (resClass != NULL) ? resClass : "",
	    (resClass != NULL) ? (int)strlen(resClass) : 0);
}

void
BrowserSetWindowAlpha(
    Window window,
    double alpha)
{
    Window alphaWindow = BrowserWindowMetadataTarget(window);

    if (alpha < 0.0) {
	alpha = 0.0;
    } else if (alpha > 1.0) {
	alpha = 1.0;
    }
    (void)X11WasmJsSetWindowAlpha(BrowserJsXId(alphaWindow), alpha);
}

void
BrowserApplyWindowOpacityProperty(
    Window window,
    Atom property,
    Atom type,
    int format,
    _Xconst unsigned char *data,
    int nelements)
{
    Atom opacityAtom = BrowserWindowOpacityAtom();
    unsigned int opacity = 0xffffffffU;

    if ((opacityAtom == None) || (property != opacityAtom)) {
	return;
    }
    if ((type != XA_CARDINAL) || (format != 32) || (nelements <= 0)
	    || (data == NULL)) {
	BrowserSetWindowAlpha(window, 1.0);
	return;
    }
    memcpy(&opacity, data, sizeof(opacity));
    BrowserSetWindowAlpha(window, (double)opacity / 4294967295.0);
}

void
BrowserSetWindowSizeHints(
    Window window,
    XSizeHints *hints)
{
    Window hintsWindow = BrowserWindowMetadataTarget(window);

    if (hints == NULL) {
	(void)X11WasmJsSetWindowSizeHints(BrowserJsXId(hintsWindow),
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
	return;
    }
    (void)X11WasmJsSetWindowSizeHints(BrowserJsXId(hintsWindow),
	    (int)hints->flags, hints->x, hints->y, hints->width, hints->height,
	    hints->min_width, hints->min_height, hints->max_width,
	    hints->max_height, hints->width_inc, hints->height_inc,
	    hints->min_aspect.x, hints->min_aspect.y, hints->max_aspect.x,
	    hints->max_aspect.y, hints->base_width, hints->base_height,
	    hints->win_gravity);
}

void
BrowserSetWindowZoomHints(
    Window window,
    XSizeHints *hints)
{
    Window hintsWindow = BrowserWindowMetadataTarget(window);

    if (hints == NULL) {
	(void)X11WasmJsSetWindowZoomHints(BrowserJsXId(hintsWindow),
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
	return;
    }
    (void)X11WasmJsSetWindowZoomHints(BrowserJsXId(hintsWindow),
	    (int)hints->flags, hints->x, hints->y, hints->width, hints->height,
	    hints->min_width, hints->min_height, hints->max_width,
	    hints->max_height, hints->width_inc, hints->height_inc,
	    hints->min_aspect.x, hints->min_aspect.y, hints->max_aspect.x,
	    hints->max_aspect.y, hints->base_width, hints->base_height,
	    hints->win_gravity);
}

void
BrowserSetWindowWMHints(
    Window window,
    XWMHints *hints)
{
    Window hintsWindow = BrowserWindowMetadataTarget(window);
    Window iconWindow = None;
    Window windowGroup = None;

    if (hints == NULL) {
	(void)X11WasmJsSetWindowWMHints(BrowserJsXId(hintsWindow),
		0, 0, 0, 0, 0, 0, 0, 0, 0);
	return;
    }
    if (hints->icon_window != None) {
	iconWindow = BrowserWindowMetadataTarget(hints->icon_window);
    }
    if (hints->window_group != None) {
	windowGroup = BrowserWindowMetadataTarget(hints->window_group);
    }
    (void)X11WasmJsSetWindowWMHints(BrowserJsXId(hintsWindow),
	    (int)hints->flags, hints->input, hints->initial_state,
	    BrowserJsXId(hints->icon_pixmap), BrowserJsXId(iconWindow),
	    hints->icon_x, hints->icon_y, BrowserJsXId(hints->icon_mask),
	    BrowserJsXId(windowGroup));
}

void
BrowserSetWindowIconSizes(
    Window window,
    const XIconSize *sizeList,
    int count)
{
    X11WasmDString sizes;
    Window sizesWindow = BrowserWindowMetadataTarget(window);
    int i;

    if ((sizeList == NULL) || (count <= 0)) {
	(void)X11WasmJsSetWindowIconSizes(BrowserJsXId(sizesWindow),
		NULL, 0, 0);
	return;
    }
    X11WasmDStringInit(&sizes);
    for (i = 0; i < count; i++) {
	char buffer[128];

	snprintf(buffer, sizeof(buffer), "%dx%d-%dx%d+%d+%d",
		sizeList[i].min_width, sizeList[i].min_height,
		sizeList[i].max_width, sizeList[i].max_height,
		sizeList[i].width_inc, sizeList[i].height_inc);
	X11WasmDStringAppendElement(&sizes, buffer);
    }
    (void)X11WasmJsSetWindowIconSizes(BrowserJsXId(sizesWindow),
	    X11WasmDStringValue(&sizes), X11WasmDStringLength(&sizes), count);
    X11WasmDStringFree(&sizes);
}

void
BrowserSetWindowProtocols(
    Window window,
    const unsigned char *data,
    unsigned long atomCount)
{
    X11WasmDString protocols;
    Display *display = X11WasmGetDisplay(NULL);
    Window protocolsWindow = BrowserWindowMetadataTarget(window);
    unsigned long i;

    X11WasmDStringInit(&protocols);
    for (i = 0; (data != NULL) && (i < atomCount); i++) {
	Atom protocol = BrowserPropertyAtomAt(data, i);
	char *name;

	if (!BrowserAtomIsValid(protocol)) {
	    continue;
	}
	name = XGetAtomName(display, protocol);
	if ((name != NULL) && (name[0] != '\0')) {
	    X11WasmDStringAppendElement(&protocols, name);
	}
	if (name != NULL) {
	    XFree(name);
	}
    }
    (void)X11WasmJsSetWindowProtocols(BrowserJsXId(protocolsWindow),
	    X11WasmDStringValue(&protocols), X11WasmDStringLength(&protocols));
    X11WasmDStringFree(&protocols);
}

void
BrowserApplyWindowProtocolsProperty(
    Window window,
    X11WasmProperty *propertyPtr)
{
    if ((propertyPtr == NULL) || (propertyPtr->type != XA_ATOM)
	    || (propertyPtr->format != 32)) {
	BrowserSetWindowProtocols(window, NULL, 0);
	return;
    }
    BrowserSetWindowProtocols(window, propertyPtr->data,
	    propertyPtr->nitems);
}

int
BrowserResourceSupportsProtocol(
    X11WasmResource *resourcePtr,
    Atom protocolAtom)
{
    X11WasmProperty *propertyPtr;
    unsigned long i;

    if ((resourcePtr == NULL) || (protocolAtom == None)) {
	return 0;
    }
    propertyPtr = BrowserFindProperty(resourcePtr, BrowserWmProtocolsAtom());
    if ((propertyPtr == NULL) || (propertyPtr->type != XA_ATOM)
	    || (propertyPtr->format != 32)) {
	return 0;
    }
    for (i = 0; i < propertyPtr->nitems; i++) {
	if (BrowserPropertyAtomAt(propertyPtr->data, i) == protocolAtom) {
	    return 1;
	}
    }
    return 0;
}

Window
BrowserWindowProtocolTarget(
    X11WasmResource *resourcePtr,
    Atom protocolAtom)
{
    X11WasmResource *candidatePtr;
    Window targetWindow;

    if ((resourcePtr == NULL) || (protocolAtom == None)) {
	return None;
    }
    if (BrowserResourceSupportsProtocol(resourcePtr, protocolAtom)) {
	return (Window)resourcePtr->id;
    }

    targetWindow = BrowserWindowMetadataTarget((Window)resourcePtr->id);
    if (targetWindow != (Window)resourcePtr->id) {
	candidatePtr = BrowserFindServerResource(targetWindow);
	if (BrowserResourceSupportsProtocol(candidatePtr, protocolAtom)) {
	    return (Window)candidatePtr->id;
	}
    }
    for (candidatePtr = x11wasm_browserDisplay.resourceList; candidatePtr != NULL;
	    candidatePtr = candidatePtr->nextPtr) {
	if ((candidatePtr == resourcePtr)
		|| (candidatePtr->type != X11_WASM_RESOURCE_WINDOW)
		|| (BrowserWindowMetadataTarget((Window)candidatePtr->id)
		    != targetWindow)) {
	    continue;
	}
	if (BrowserResourceSupportsProtocol(candidatePtr, protocolAtom)) {
	    return (Window)candidatePtr->id;
	}
    }
    return None;
}

int
BrowserWindowSupportsProtocol(
    X11WasmResource *resourcePtr,
    Atom protocolAtom)
{
    return BrowserWindowProtocolTarget(resourcePtr, protocolAtom) != None;
}

void
BrowserSetWindowCommandData(
    Window window,
    const unsigned char *data,
    int length)
{
    X11WasmDString command;
    Window commandWindow = BrowserWindowMetadataTarget(window);
    int offset = 0;

    X11WasmDStringInit(&command);
    while ((data != NULL) && (offset < length)) {
	const char *arg = (const char *)data + offset;
	int argLength = 0;

	while ((offset + argLength < length) && (data[offset + argLength] != '\0')) {
	    argLength++;
	}
	X11WasmDStringAppendElement(&command, arg);
	offset += argLength + 1;
    }
    (void)X11WasmJsSetWindowCommand(BrowserJsXId(commandWindow),
	    X11WasmDStringValue(&command), X11WasmDStringLength(&command));
    X11WasmDStringFree(&command);
}

void
BrowserSetWindowClassData(
    Window window,
    const unsigned char *data,
    int length)
{
    const char *resName = "";
    const char *resClass = "";
    int nameLength = 0;

    if ((data != NULL) && (length > 0)) {
	resName = (const char *)data;
	while ((nameLength < length) && (data[nameLength] != '\0')) {
	    nameLength++;
	}
	if (nameLength + 1 < length) {
	    resClass = (const char *)data + nameLength + 1;
	}
    }
    BrowserSetWindowClassHint(window, resName, resClass);
}
