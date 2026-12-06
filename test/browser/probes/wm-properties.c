#include "XlibInt.h"
#include "wm-properties.h"

EMSCRIPTEN_KEEPALIVE int
X11WasmTestSetWindowMetadataProperties(unsigned int window, int enabled)
{
    static char *commandArgv[] = {
	(char *)"x11wasm-test", (char *)"--metadata", NULL
    };
    XClassHint classHint;
    XSizeHints sizeHints;
    XTextProperty clientMachine;
    XWMHints wmHints;
    Window xid = (Window)window;

    BrowserInitDisplay();
    if (!enabled) {
	(void)XDeleteProperty(&x11wasm_browserDisplay.display, xid, XA_WM_NAME);
	(void)XDeleteProperty(&x11wasm_browserDisplay.display, xid, XA_WM_ICON_NAME);
	(void)XDeleteProperty(&x11wasm_browserDisplay.display, xid, XA_WM_COMMAND);
	(void)XDeleteProperty(&x11wasm_browserDisplay.display, xid, XA_WM_CLASS);
	(void)XDeleteProperty(&x11wasm_browserDisplay.display, xid,
		XA_WM_CLIENT_MACHINE);
	(void)XDeleteProperty(&x11wasm_browserDisplay.display, xid,
		XA_WM_TRANSIENT_FOR);
	(void)XDeleteProperty(&x11wasm_browserDisplay.display, xid, XA_WM_HINTS);
	(void)XDeleteProperty(&x11wasm_browserDisplay.display, xid,
		XA_WM_NORMAL_HINTS);
	return 1;
    }

    classHint.res_name = (char *)"metadata";
    classHint.res_class = (char *)"X11WasmMetadata";
    memset(&sizeHints, 0, sizeof(sizeHints));
    sizeHints.flags = PPosition | PSize | PMinSize | PMaxSize | PResizeInc
	    | PAspect | PBaseSize | PWinGravity;
    sizeHints.x = 11;
    sizeHints.y = 13;
    sizeHints.width = 120;
    sizeHints.height = 80;
    sizeHints.min_width = 40;
    sizeHints.min_height = 30;
    sizeHints.max_width = 240;
    sizeHints.max_height = 160;
    sizeHints.width_inc = 7;
    sizeHints.height_inc = 5;
    sizeHints.min_aspect.x = 2;
    sizeHints.min_aspect.y = 3;
    sizeHints.max_aspect.x = 4;
    sizeHints.max_aspect.y = 5;
    sizeHints.base_width = 20;
    sizeHints.base_height = 10;
    sizeHints.win_gravity = SouthEastGravity;

    memset(&wmHints, 0, sizeof(wmHints));
    wmHints.flags = InputHint | StateHint | IconPositionHint;
    wmHints.input = False;
    wmHints.initial_state = IconicState;
    wmHints.icon_x = 17;
    wmHints.icon_y = 29;

    memset(&clientMachine, 0, sizeof(clientMachine));
    clientMachine.value = (unsigned char *)"x11wasm-client";
    clientMachine.encoding = XA_STRING;
    clientMachine.format = 8;
    clientMachine.nitems = strlen((const char *)clientMachine.value);

    if ((XStoreName(&x11wasm_browserDisplay.display, xid, "X11Wasm Metadata Title")
	    != Success)
	    || (XSetIconName(&x11wasm_browserDisplay.display, xid,
		    "X11Wasm Metadata Icon") != Success)
	    || (XSetClassHint(&x11wasm_browserDisplay.display, xid, &classHint)
		    != Success)
	    || (XSetCommand(&x11wasm_browserDisplay.display, xid, commandArgv, 2)
		    != Success)
	    || (XSetTransientForHint(&x11wasm_browserDisplay.display, xid,
		    x11wasm_browserDisplay.rootWindow) != Success)
	    || (XSetWMHints(&x11wasm_browserDisplay.display, xid, &wmHints)
		    != Success)) {
	return 0;
    }
    XSetWMNormalHints(&x11wasm_browserDisplay.display, xid, &sizeHints);
    XSetWMClientMachine(&x11wasm_browserDisplay.display, xid, &clientMachine);
    return 1;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestRotateWindowNameProperties(unsigned int window)
{
    Display *display;
    Window xid = (Window)window;
    Atom properties[2];
    XTextProperty title;
    XTextProperty iconName;
    int result = 0;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    memset(&title, 0, sizeof(title));
    memset(&iconName, 0, sizeof(iconName));
    if (BrowserWindowResource(xid) == NULL) {
	return 0;
    }
    properties[0] = XA_WM_NAME;
    properties[1] = XA_WM_ICON_NAME;

    if ((XStoreName(display, xid, "Rotated Title") != Success)
	    || (XSetIconName(display, xid, "Rotated Icon") != Success)
	    || (XRotateWindowProperties(display, xid, properties, 2, 1)
		    != Success)
	    || !XGetWMName(display, xid, &title)
	    || !XGetWMIconName(display, xid, &iconName)
	    || (title.value == NULL)
	    || (iconName.value == NULL)
	    || (strcmp((const char *)title.value, "Rotated Icon") != 0)
	    || (strcmp((const char *)iconName.value, "Rotated Title") != 0)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    if (title.value != NULL) {
	XFree(title.value);
    }
    if (iconName.value != NULL) {
	XFree(iconName.value);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestGetWindowNamePropertiesDeletes(unsigned int window)
{
    static const char titleValue[] = "Deleted Title";
    static const char iconNameValue[] = "Deleted Icon";
    Display *display;
    Window xid = (Window)window;
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *titleData = NULL;
    unsigned char *iconNameData = NULL;
    char *fetchedTitle = NULL;
    char *fetchedIconName = NULL;
    int result = 0;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    if (BrowserWindowResource(xid) == NULL) {
	return 0;
    }

    if ((XStoreName(display, xid, titleValue) != Success)
	    || (XSetIconName(display, xid, iconNameValue) != Success)) {
	goto cleanup;
    }
    if ((XGetWindowProperty(display, xid, XA_WM_NAME, 0,
		    (long)(LONG_MAX / 4L), True, AnyPropertyType, &actualType,
		    &actualFormat, &nitems, &bytesAfter, &titleData) != Success)
	    || (actualType != XA_STRING)
	    || (actualFormat != 8)
	    || (nitems != strlen(titleValue))
	    || (bytesAfter != 0)
	    || (titleData == NULL)
	    || (memcmp(titleData, titleValue, strlen(titleValue)) != 0)
	    || (titleData[nitems] != '\0')) {
	goto cleanup;
    }
    actualType = None;
    actualFormat = 0;
    nitems = 0;
    bytesAfter = 0;
    if ((XGetWindowProperty(display, xid, XA_WM_ICON_NAME, 0,
		    (long)(LONG_MAX / 4L), True, AnyPropertyType, &actualType,
		    &actualFormat, &nitems, &bytesAfter, &iconNameData) != Success)
	    || (actualType != XA_STRING)
	    || (actualFormat != 8)
	    || (nitems != strlen(iconNameValue))
	    || (bytesAfter != 0)
	    || (iconNameData == NULL)
	    || (memcmp(iconNameData, iconNameValue, strlen(iconNameValue)) != 0)
	    || (iconNameData[nitems] != '\0')) {
	goto cleanup;
    }
    if (XFetchName(display, xid, &fetchedTitle)
	    || (fetchedTitle != NULL)
	    || XGetIconName(display, xid, &fetchedIconName)
	    || (fetchedIconName != NULL)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    if (titleData != NULL) {
	XFree(titleData);
    }
    if (iconNameData != NULL) {
	XFree(iconNameData);
    }
    if (fetchedTitle != NULL) {
	XFree(fetchedTitle);
    }
    if (fetchedIconName != NULL) {
	XFree(fetchedIconName);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestGetWindowMetadataPropertiesDeletes(unsigned int window)
{
    static char *commandArgv[] = {
	(char *)"x11wasm-test", (char *)"--delete", NULL
    };
    static const unsigned char expectedCommand[] =
	    "x11wasm-test\0--delete";
    static const unsigned char expectedClass[] =
	    "delete-class\0X11WasmDeleteClass";
    static const char clientMachineValue[] = "delete-client";
    Display *display;
    Window xid = (Window)window;
    XClassHint classHint;
    XClassHint fetchedClassHint;
    XTextProperty clientMachine;
    XTextProperty fetchedClientMachine;
    Window fetchedTransientFor = None;
    char **fetchedCommandArgv = NULL;
    int fetchedCommandArgc = -1;
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *commandData = NULL;
    unsigned char *classData = NULL;
    unsigned char *clientMachineData = NULL;
    unsigned char *transientForData = NULL;
    int result = 0;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    if (BrowserWindowResource(xid) == NULL) {
	return 0;
    }

    classHint.res_name = (char *)"delete-class";
    classHint.res_class = (char *)"X11WasmDeleteClass";
    memset(&fetchedClassHint, 0, sizeof(fetchedClassHint));
    memset(&clientMachine, 0, sizeof(clientMachine));
    memset(&fetchedClientMachine, 0, sizeof(fetchedClientMachine));
    clientMachine.value = (unsigned char *)clientMachineValue;
    clientMachine.encoding = XA_STRING;
    clientMachine.format = 8;
    clientMachine.nitems = strlen(clientMachineValue);

    if ((XSetCommand(display, xid, commandArgv, 2) != Success)
	    || (XSetClassHint(display, xid, &classHint) != Success)
	    || (XSetTransientForHint(display, xid, x11wasm_browserDisplay.rootWindow)
		    != Success)) {
	goto cleanup;
    }
    XSetWMClientMachine(display, xid, &clientMachine);

    if ((XGetWindowProperty(display, xid, XA_WM_COMMAND, 0,
		    (long)(LONG_MAX / 4L), True, XA_STRING, &actualType,
		    &actualFormat, &nitems, &bytesAfter,
		    &commandData) != Success)
	    || (actualType != XA_STRING)
	    || (actualFormat != 8)
	    || (nitems != sizeof(expectedCommand))
	    || (bytesAfter != 0)
	    || (commandData == NULL)
	    || (memcmp(commandData, expectedCommand,
		    sizeof(expectedCommand)) != 0)) {
	goto cleanup;
    }

    actualType = None;
    actualFormat = 0;
    nitems = 0;
    bytesAfter = 0;
    if ((XGetWindowProperty(display, xid, XA_WM_CLASS, 0,
		    (long)(LONG_MAX / 4L), True, XA_STRING, &actualType,
		    &actualFormat, &nitems, &bytesAfter, &classData)
		    != Success)
	    || (actualType != XA_STRING)
	    || (actualFormat != 8)
	    || (nitems != sizeof(expectedClass))
	    || (bytesAfter != 0)
	    || (classData == NULL)
	    || (memcmp(classData, expectedClass, sizeof(expectedClass))
		    != 0)) {
	goto cleanup;
    }

    actualType = None;
    actualFormat = 0;
    nitems = 0;
    bytesAfter = 0;
    if ((XGetWindowProperty(display, xid, XA_WM_CLIENT_MACHINE, 0,
		    (long)(LONG_MAX / 4L), True, XA_STRING, &actualType,
		    &actualFormat, &nitems, &bytesAfter,
		    &clientMachineData) != Success)
	    || (actualType != XA_STRING)
	    || (actualFormat != 8)
	    || (nitems != strlen(clientMachineValue))
	    || (bytesAfter != 0)
	    || (clientMachineData == NULL)
	    || (memcmp(clientMachineData, clientMachineValue,
		    strlen(clientMachineValue)) != 0)) {
	goto cleanup;
    }

    actualType = None;
    actualFormat = 0;
    nitems = 0;
    bytesAfter = 0;
    if ((XGetWindowProperty(display, xid, XA_WM_TRANSIENT_FOR, 0, 1, True,
		    XA_WINDOW, &actualType, &actualFormat, &nitems,
		    &bytesAfter, &transientForData) != Success)
	    || (actualType != XA_WINDOW)
	    || (actualFormat != 32)
	    || (nitems != 1)
	    || (bytesAfter != 0)
	    || (transientForData == NULL)
	    || ((Window)BrowserPropertyAtomAt(transientForData, 0)
		    != x11wasm_browserDisplay.rootWindow)) {
	goto cleanup;
    }

    if (XGetCommand(display, xid, &fetchedCommandArgv, &fetchedCommandArgc)
	    || (fetchedCommandArgv != NULL)
	    || (fetchedCommandArgc != 0)
	    || XGetClassHint(display, xid, &fetchedClassHint)
	    || (fetchedClassHint.res_name != NULL)
	    || (fetchedClassHint.res_class != NULL)
	    || XGetWMClientMachine(display, xid, &fetchedClientMachine)
	    || (fetchedClientMachine.value != NULL)
	    || XGetTransientForHint(display, xid, &fetchedTransientFor)
	    || (fetchedTransientFor != None)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    if (commandData != NULL) {
	XFree(commandData);
    }
    if (classData != NULL) {
	XFree(classData);
    }
    if (clientMachineData != NULL) {
	XFree(clientMachineData);
    }
    if (transientForData != NULL) {
	XFree(transientForData);
    }
    if (fetchedCommandArgv != NULL) {
	XFreeStringList(fetchedCommandArgv);
    }
    if (fetchedClassHint.res_name != NULL) {
	XFree(fetchedClassHint.res_name);
    }
    if (fetchedClassHint.res_class != NULL) {
	XFree(fetchedClassHint.res_class);
    }
    if (fetchedClientMachine.value != NULL) {
	XFree(fetchedClientMachine.value);
    }
    return result;
}
