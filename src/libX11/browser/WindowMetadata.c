#include "XlibInt.h"

static X11WasmResource *
BrowserWindowToplevel(
    Window window)
{
    X11WasmResource *resourcePtr = BrowserWindowResource(window);
    X11WasmResource *topLevelPtr = resourcePtr;

    while ((resourcePtr != NULL) && (resourcePtr->parentPtr != NULL)
	    && !BrowserIsRoot(resourcePtr->parentPtr)) {
	resourcePtr = resourcePtr->parentPtr;
	if (resourcePtr->type == X11_WASM_RESOURCE_WINDOW) {
	    topLevelPtr = resourcePtr;
	}
    }
    return topLevelPtr;
}

int
BrowserWindowIsRootToplevel(
    Window window)
{
    X11WasmResource *resourcePtr = BrowserWindowResource(window);
    X11WasmResource *targetPtr;
    Window target;

    if (resourcePtr == NULL) {
	return 0;
    }
    if (resourcePtr->metadataRootToplevelSet) {
	return resourcePtr->metadataIsRootToplevel ? 1 : 0;
    }

    target = BrowserWindowMetadataTarget(window);
    targetPtr = (target != window) ? BrowserWindowResource(target) : NULL;
    if ((targetPtr != NULL) && targetPtr->metadataRootToplevelSet) {
	return targetPtr->metadataIsRootToplevel ? 1 : 0;
    }
    return BrowserIsRoot(resourcePtr->parentPtr);
}

Window
BrowserWindowMetadataTarget(
    Window window)
{
    X11WasmResource *resourcePtr = BrowserWindowResource(window);
    X11WasmResource *topLevelPtr = BrowserWindowToplevel(window);

    if ((resourcePtr != NULL) && (resourcePtr->metadataTarget != None)) {
	return resourcePtr->metadataTarget;
    }
    return ((topLevelPtr != NULL) && ((Window)topLevelPtr->id != None))
	    ? (Window)topLevelPtr->id : window;
}

Window
BrowserWindowStateSource(
    Window window)
{
    X11WasmResource *resourcePtr = BrowserWindowResource(window);
    X11WasmResource *candidatePtr;
    Atom netWmStateAtom;
    Window fallback = window;

    if (resourcePtr == NULL) {
	return window;
    }
    netWmStateAtom = BrowserNetWmStateAtom();
    if (BrowserFindProperty(resourcePtr, netWmStateAtom) != NULL) {
	return window;
    }
    for (candidatePtr = x11wasm_browserDisplay.resourceList; candidatePtr != NULL;
	    candidatePtr = candidatePtr->nextPtr) {
	Window candidate;

	if ((candidatePtr->type != X11_WASM_RESOURCE_WINDOW)
		|| (candidatePtr == resourcePtr)) {
	    continue;
	}
	candidate = (Window)candidatePtr->id;
	if (BrowserWindowMetadataTarget(candidate) != window) {
	    continue;
	}
	if (candidatePtr->metadataTarget == window) {
	    fallback = candidate;
	}
	if (BrowserFindProperty(candidatePtr, netWmStateAtom) != NULL) {
	    return candidate;
	}
    }
    return fallback;
}

static int
BrowserManagerWindowTypeIsEligible(X11WasmResource *framePtr, Window metadata)
{
    static const char *types[] = {
	"NORMAL", "DIALOG", "UTILITY", "DESKTOP", "DOCK", "TOOLBAR", "MENU",
	"SPLASH", "DROPDOWN_MENU", "POPUP_MENU", "TOOLTIP", "NOTIFICATION",
	"COMBO", "DND"
    };
    Atom property = XInternAtom(framePtr->display, "_NET_WM_WINDOW_TYPE", False);
    X11WasmProperty *propertyPtr = BrowserFindProperty(framePtr, property);
    unsigned long i;
    unsigned int type;

    if (propertyPtr == NULL) {
	propertyPtr = BrowserFindProperty(BrowserWindowResource(metadata), property);
    }
    if ((propertyPtr == NULL) || (propertyPtr->type != XA_ATOM)
	    || (propertyPtr->format != 32)) return 1;
    for (i = 0; i < propertyPtr->nitems; i++) {
	for (type = 0; type < sizeof(types) / sizeof(types[0]); type++) {
	    char name[80];
	    snprintf(name, sizeof(name), "_NET_WM_WINDOW_TYPE_%s", types[type]);
	    if (BrowserPropertyAtomAt(propertyPtr->data, i)
		    == XInternAtom(framePtr->display, name, True)) return type < 3;
	}
    }
    return 1;
}

X11WasmResource *
BrowserManagerWindowResource(
    Window window,
    Window *metadataReturn)
{
    X11WasmResource *framePtr = BrowserWindowToplevel(window);
    X11WasmResource *candidatePtr;
    Window metadata;

    if (metadataReturn != NULL) {
	*metadataReturn = None;
    }
    if ((framePtr == NULL)
	    || !BrowserIsRoot(framePtr->parentPtr)
	    || (framePtr->c_class != InputOutput)
	    || framePtr->atts.override_redirect) {
	return NULL;
    }
    metadata = BrowserWindowMetadataTarget((Window)framePtr->id);
    if (metadata == (Window)framePtr->id) {
	/* Tk wrappers need not have their own metadata alias. */
	for (candidatePtr = x11wasm_browserDisplay.resourceList;
		candidatePtr != NULL; candidatePtr = candidatePtr->nextPtr) {
	    if ((candidatePtr->type == X11_WASM_RESOURCE_WINDOW)
		    && (candidatePtr != framePtr)
		    && (candidatePtr->metadataTarget == (Window)candidatePtr->id)
		    && (BrowserWindowToplevel((Window)candidatePtr->id) == framePtr)) {
		metadata = (Window)candidatePtr->id;
		break;
	    }
	}
    }
    if ((BrowserWindowResource(metadata) == NULL)
	    || (BrowserWindowToplevel(metadata) != framePtr)
	    || !BrowserManagerWindowTypeIsEligible(framePtr, metadata)
	    || ((window != (Window)framePtr->id) && (window != metadata))) {
	return NULL;
    }
    if (metadataReturn != NULL) {
	*metadataReturn = metadata;
    }
    return framePtr;
}

static Atom
BrowserWindowMetadataTargetAtom(void)
{
    return XInternAtom(X11WasmGetDisplay(NULL), "_X11_WASM_METADATA_TARGET",
	    False);
}

static Atom
BrowserWindowMetadataRootToplevelAtom(void)
{
    return XInternAtom(X11WasmGetDisplay(NULL),
	    "_X11_WASM_METADATA_ROOT_TOPLEVEL", False);
}

static void
BrowserReapplyWindowMetadataProperties(
    Window window,
    X11WasmResource *resourcePtr)
{
    X11WasmProperty *propertyPtr;
    Atom targetAtom = BrowserWindowMetadataTargetAtom();
    Atom rootToplevelAtom = BrowserWindowMetadataRootToplevelAtom();

    if (resourcePtr == NULL) {
	return;
    }
    for (propertyPtr = resourcePtr->propertyList; propertyPtr != NULL;
	    propertyPtr = propertyPtr->nextPtr) {
	if ((propertyPtr->atom == targetAtom)
		|| (propertyPtr->atom == rootToplevelAtom)) {
	    continue;
	}
	BrowserApplyWindowMetadataProperty(window, propertyPtr->atom,
		propertyPtr);
    }
}

static void
BrowserClearWindowMetadataTarget(
    Window target,
    int updatesDocument)
{
    if ((target == None) || (BrowserWindowResource(target) == NULL)) {
	return;
    }
    (void)X11WasmJsClearWindowMetadata(BrowserJsXId(target),
	    updatesDocument);
}

static void
BrowserRebuildWindowMetadataTarget(
    Window target,
    int updatesDocument)
{
    X11WasmResource *candidatePtr;

    if ((target == None) || (BrowserWindowResource(target) == NULL)) {
	return;
    }
    BrowserClearWindowMetadataTarget(target, updatesDocument);
    for (candidatePtr = x11wasm_browserDisplay.resourceList; candidatePtr != NULL;
	    candidatePtr = candidatePtr->nextPtr) {
	if ((candidatePtr->type != X11_WASM_RESOURCE_WINDOW)
		|| (BrowserWindowMetadataTarget((Window)candidatePtr->id)
		    != target)) {
	    continue;
	}
	BrowserReapplyWindowMetadataProperties((Window)candidatePtr->id,
		candidatePtr);
    }
}

void
BrowserForgetWindowMetadataSource(
    Window window)
{
    X11WasmResource *resourcePtr = BrowserWindowResource(window);
    Window target;
    int updatesDocument;

    if (resourcePtr == NULL) {
	return;
    }
    target = BrowserWindowMetadataTarget(window);
    if ((target == None) || (target == window)
	    || (BrowserWindowResource(target) == NULL)) {
	return;
    }
    updatesDocument = BrowserWindowIsRootToplevel(window);
    resourcePtr->metadataTarget = window;
    resourcePtr->metadataRootToplevelSet = 1;
    resourcePtr->metadataIsRootToplevel = 0;
    BrowserRebuildWindowMetadataTarget(target, updatesDocument);
}

static int
BrowserApplyWindowMetadataRoutingProperty(
    Window window,
    Atom property,
    X11WasmProperty *propertyPtr)
{
    X11WasmResource *resourcePtr;
    Atom targetAtom = BrowserWindowMetadataTargetAtom();
    Atom rootToplevelAtom = BrowserWindowMetadataRootToplevelAtom();
    Window oldTarget;
    Window newTarget;
    int oldUpdatesDocument;
    int newUpdatesDocument;

    if ((property != targetAtom) && (property != rootToplevelAtom)) {
	return 0;
    }
    resourcePtr = BrowserWindowResource(window);
    if (resourcePtr == NULL) {
	return 1;
    }
    oldTarget = BrowserWindowMetadataTarget(window);
    oldUpdatesDocument = BrowserWindowIsRootToplevel(window);
    if (property == targetAtom) {
	Window target = None;

	if ((propertyPtr != NULL) && (propertyPtr->format == 32)
		&& (propertyPtr->nitems > 0) && (propertyPtr->data != NULL)
		&& ((propertyPtr->type == XA_WINDOW)
			|| (propertyPtr->type == targetAtom))) {
	    target = (Window)BrowserPropertyAtomAt(propertyPtr->data, 0);
	    if ((target != None) && (BrowserWindowResource(target) == NULL)) {
		target = None;
	    }
	}
	resourcePtr->metadataTarget = target;
    } else {
	int isRootToplevel = 0;
	int rootToplevelSet = 0;

	if ((propertyPtr != NULL) && (propertyPtr->type == XA_CARDINAL)
		&& (propertyPtr->format == 32) && (propertyPtr->nitems > 0)
		&& (propertyPtr->data != NULL)) {
	    isRootToplevel = BrowserPropertyAtomAt(propertyPtr->data, 0)
		    ? 1 : 0;
	    rootToplevelSet = 1;
	}
	resourcePtr->metadataRootToplevelSet = rootToplevelSet;
	resourcePtr->metadataIsRootToplevel = isRootToplevel;
    }
    newTarget = BrowserWindowMetadataTarget(window);
    newUpdatesDocument = BrowserWindowIsRootToplevel(window);
    if ((oldTarget != None) && ((oldTarget != newTarget)
	    || (oldUpdatesDocument != newUpdatesDocument))) {
	BrowserRebuildWindowMetadataTarget(oldTarget, oldUpdatesDocument);
	if (newTarget != oldTarget) {
	    BrowserReapplyWindowMetadataProperties(window, resourcePtr);
	}
    } else {
	BrowserReapplyWindowMetadataProperties(window, resourcePtr);
    }
    return 1;
}

int
X11WasmSetWindowMetadataTarget(
    Display *display,
    Window window,
    Window target,
    int isRootToplevel)
{
    X11WasmResource *resourcePtr;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    resourcePtr = BrowserWindowResourceOrError(&display, window,
	    X11_WASM_XREQ_CHANGE_PROPERTY);
    if (resourcePtr == NULL) {
	return 0;
    }
    if ((target != None) && (BrowserWindowResourceOrError(&display, target,
	    X11_WASM_XREQ_CHANGE_PROPERTY) == NULL)) {
	return 0;
    }
    resourcePtr->metadataTarget = target;
    resourcePtr->metadataRootToplevelSet = 1;
    resourcePtr->metadataIsRootToplevel = isRootToplevel ? 1 : 0;
    BrowserReapplyWindowMetadataProperties(window, resourcePtr);
    return 1;
}

static Atom
BrowserNetWmNameAtom(void)
{
    return XInternAtom(X11WasmGetDisplay(NULL), "_NET_WM_NAME", True);
}

static Atom
BrowserNetWmIconNameAtom(void)
{
    return XInternAtom(X11WasmGetDisplay(NULL), "_NET_WM_ICON_NAME", True);
}

static Atom
BrowserNetWmWindowTypeAtom(void)
{
    return XInternAtom(X11WasmGetDisplay(NULL), "_NET_WM_WINDOW_TYPE", True);
}

static void
BrowserSetWindowTypes(
    Window window,
    const unsigned char *data,
    unsigned long atomCount)
{
    X11WasmDString types;
    Display *display = X11WasmGetDisplay(NULL);
    Window typesWindow = BrowserWindowMetadataTarget(window);
    unsigned long i;

    X11WasmDStringInit(&types);
    for (i = 0; (data != NULL) && (i < atomCount); i++) {
	Atom typeAtom = BrowserPropertyAtomAt(data, i);
	char *name;

	if (!BrowserAtomIsValid(typeAtom)) {
	    continue;
	}
	name = XGetAtomName(display, typeAtom);
	if ((name != NULL) && (name[0] != '\0')) {
	    X11WasmDStringAppendElement(&types, name);
	}
	if (name != NULL) {
	    XFree(name);
	}
    }
    (void)X11WasmJsSetWindowTypes(BrowserJsXId(typesWindow),
	    X11WasmDStringValue(&types), X11WasmDStringLength(&types));
    X11WasmDStringFree(&types);
}

static void
BrowserApplyWindowTypesProperty(
    Window window,
    X11WasmProperty *propertyPtr)
{
    if ((propertyPtr == NULL) || (propertyPtr->type != XA_ATOM)
	    || (propertyPtr->format != 32)) {
	BrowserSetWindowTypes(window, NULL, 0);
	return;
    }
    BrowserSetWindowTypes(window, propertyPtr->data, propertyPtr->nitems);
}

static Window
BrowserWindowStateMetadataTarget(Window window)
{
    Window metadata = BrowserWindowMetadataTarget(window);
    Window candidate;

    if ((metadata == window) && (BrowserManagerWindowResource(window, &candidate) != NULL)) {
	metadata = candidate;
    }
    return metadata;
}

void
BrowserSetWindowState(
    Window window,
    int topmost,
    int zoomed,
    int fullscreen)
{
    Window stateWindow = BrowserWindowStateMetadataTarget(window);

    (void)X11WasmJsSetWindowState(BrowserJsXId(stateWindow), topmost,
	    zoomed, fullscreen);
}

static const char *
BrowserWindowTextPropertyString(
    X11WasmProperty *propertyPtr,
    int requireUtf8)
{
    if ((propertyPtr == NULL) || (propertyPtr->format != 8)
	    || (propertyPtr->data == NULL)) {
	return NULL;
    }
    if (requireUtf8) {
	if (propertyPtr->type != BrowserUtf8StringAtom()) {
	    return NULL;
	}
    } else if (!BrowserPropertyIsTextEncoding(propertyPtr->type)) {
	return NULL;
    }
    return (const char *)propertyPtr->data;
}

static void
BrowserApplyWindowTitleMetadata(
    Window window)
{
    X11WasmResource *resourcePtr = BrowserWindowResource(window);
    const char *title = NULL;
    Atom netWmNameAtom = BrowserNetWmNameAtom();

    if (resourcePtr == NULL) {
	return;
    }
    if (netWmNameAtom != None) {
	title = BrowserWindowTextPropertyString(
		BrowserFindProperty(resourcePtr, netWmNameAtom), 1);
    }
    if (title == NULL) {
	title = BrowserWindowTextPropertyString(
		BrowserFindProperty(resourcePtr, XA_WM_NAME), 0);
    }
    BrowserSetWindowTitle(window, (title != NULL) ? title : "",
	    BrowserWindowIsRootToplevel(window));
}

static void
BrowserApplyWindowIconNameMetadata(
    Window window)
{
    X11WasmResource *resourcePtr = BrowserWindowResource(window);
    const char *iconName = NULL;
    Atom netWmIconNameAtom = BrowserNetWmIconNameAtom();

    if (resourcePtr == NULL) {
	return;
    }
    if (netWmIconNameAtom != None) {
	iconName = BrowserWindowTextPropertyString(
		BrowserFindProperty(resourcePtr, netWmIconNameAtom), 1);
    }
    if (iconName == NULL) {
	iconName = BrowserWindowTextPropertyString(
		BrowserFindProperty(resourcePtr, XA_WM_ICON_NAME), 0);
    }
    BrowserSetWindowIconName(window, (iconName != NULL) ? iconName : "");
}

void
BrowserApplyWindowMetadataProperty(
    Window window,
    Atom property,
    X11WasmProperty *propertyPtr)
{
    int type = (propertyPtr != NULL) ? propertyPtr->type : None;
    int format = (propertyPtr != NULL) ? propertyPtr->format : 0;
    int nitems = (propertyPtr != NULL) ? (int)propertyPtr->nitems : 0;
    const unsigned char *data = (propertyPtr != NULL) ? propertyPtr->data : NULL;

    if (BrowserApplyWindowMetadataRoutingProperty(window, property,
	    propertyPtr)) {
	return;
    }
    if ((property == XA_WM_NAME) || (property == BrowserNetWmNameAtom())) {
	BrowserApplyWindowTitleMetadata(window);
    } else if ((property == XA_WM_ICON_NAME)
	    || (property == BrowserNetWmIconNameAtom())) {
	BrowserApplyWindowIconNameMetadata(window);
    } else if (property == XA_WM_TRANSIENT_FOR) {
	Window transientFor = None;

	if ((format == 32) && (nitems > 0) && (data != NULL)) {
	    transientFor = (Window)BrowserPropertyAtomAt(data, 0);
	}
	BrowserSetWindowTransientFor(window, transientFor);
    } else if (property == XA_WM_COMMAND) {
	if ((type == XA_STRING) && (format == 8) && (data != NULL)) {
	    BrowserSetWindowCommandData(window, data, propertyPtr->dataLength);
	} else {
	    BrowserSetWindowCommandData(window, NULL, 0);
	}
    } else if (property == XA_WM_CLASS) {
	if ((type == XA_STRING) && (format == 8) && (data != NULL)) {
	    BrowserSetWindowClassData(window, data, propertyPtr->dataLength);
	} else {
	    BrowserSetWindowClassHint(window, "", "");
	}
    } else if (property == XA_WM_CLIENT_MACHINE) {
	if (BrowserPropertyIsTextEncoding((Atom)type) && (format == 8)
		&& (data != NULL)) {
	    BrowserSetWindowClientMachine(window, (const char *)data,
		    propertyPtr->dataLength);
	} else {
	    BrowserSetWindowClientMachine(window, NULL, 0);
	}
    } else if (property == XA_WM_NORMAL_HINTS) {
	XSizeHints hints;

	if ((type == XA_WM_SIZE_HINTS) && (format == 32)
		&& (propertyPtr != NULL)
		&& BrowserDecodeSizeHintsProperty(data, propertyPtr->nitems,
			&hints, NULL)) {
	    BrowserSetWindowSizeHints(window, &hints);
	} else {
	    BrowserSetWindowSizeHints(window, NULL);
	}
    } else if (property == XA_WM_ZOOM_HINTS) {
	XSizeHints hints;

	if ((type == XA_WM_SIZE_HINTS) && (format == 32)
		&& (propertyPtr != NULL)
		&& BrowserDecodeSizeHintsProperty(data, propertyPtr->nitems,
			&hints, NULL)) {
	    BrowserSetWindowZoomHints(window, &hints);
	} else {
	    BrowserSetWindowZoomHints(window, NULL);
	}
    } else if (property == XA_WM_HINTS) {
	XWMHints hints;

	if ((format == 32) && (propertyPtr != NULL)
		&& (propertyPtr->dataLength >= (int)sizeof(hints))) {
	    memcpy(&hints, data, sizeof(hints));
	    BrowserSetWindowWMHints(window, &hints);
	} else {
	    BrowserSetWindowWMHints(window, NULL);
	}
    } else if (property == XA_WM_ICON_SIZE) {
	if ((format == 32) && (propertyPtr != NULL)
		&& (propertyPtr->dataLength >= (int)sizeof(XIconSize))
		&& ((propertyPtr->dataLength % (int)sizeof(XIconSize)) == 0)) {
	    BrowserSetWindowIconSizes(window, (const XIconSize *)data,
		    propertyPtr->dataLength / (int)sizeof(XIconSize));
	} else {
	    BrowserSetWindowIconSizes(window, NULL, 0);
	}
    } else if (property == BrowserWmProtocolsAtom()) {
	BrowserApplyWindowProtocolsProperty(window, propertyPtr);
    } else if (property == BrowserNetWmWindowTypeAtom()) {
	BrowserApplyWindowTypesProperty(window, propertyPtr);
    } else if (property == BrowserWmColormapWindowsAtom()) {
	BrowserApplyWindowColormapWindowsProperty(window, propertyPtr);
    } else if (property == BrowserNetWmStateAtom()) {
	BrowserApplyWindowStateProperty(window, propertyPtr);
    } else if (property == XInternAtom(X11WasmGetDisplay(NULL), "WM_STATE", False)) {
	int state = WithdrawnState;

	if ((propertyPtr != NULL) && (type == (int)property) && (format == 32)
		&& (nitems == 2)) {
	    state = (int)BrowserPropertyAtomAt(data, 0);
	}
	(void)X11WasmJsSetWindowWmState(
		BrowserJsXId(BrowserWindowStateMetadataTarget(window)), state);
    } else if (property == BrowserWindowOpacityAtom()) {
	BrowserApplyWindowOpacityProperty(window, property, type, format, data,
		nitems);
    } else if (property == BrowserNetWmIconAtom()) {
	BrowserApplyWindowIconProperty(window, property, type, format, data,
		nitems);
    }
    BrowserApplyWindowStandardColormapProperty(window, property, propertyPtr);
}
