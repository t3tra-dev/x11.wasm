#include "XlibInt.h"

EMSCRIPTEN_KEEPALIVE int
X11WasmTestCompositionEventPayload(void)
{
    const char *payload = "compose \xe3\x81\x82";
    const int payloadLength = (int)strlen(payload);
    Display *display;
    XEvent event;
    char *text = NULL;
    int textLength = -1;
    int result = 0;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    BrowserClearEventQueue();
    if (!X11WasmQueueCompositionEvent(X11_WASM_COMPOSITION_UPDATE,
	    (unsigned int)x11wasm_browserDisplay.rootWindow, payload, payloadLength)) {
	result = 10;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)) {
	result = 11;
	goto cleanup;
    }
    if ((event.type != ClientMessage)
	    || (event.xclient.message_type != XInternAtom(display,
		    "X11WasmCompositionUpdate", False))
	    || (event.xclient.format != 32)
	    || (event.xclient.data.l[0] != X11_WASM_COMPOSITION_UPDATE)
	    || (event.xclient.data.l[1] != payloadLength)
	    || (event.xclient.data.l[2] == 0)) {
	result = 12;
	goto cleanup;
    }
    text = X11WasmTakeCompositionText(&event, &textLength);
    if ((text == NULL) || (textLength != payloadLength)
	    || (memcmp(text, payload, (size_t)payloadLength) != 0)
	    || (text[payloadLength] != '\0')
	    || (event.xclient.data.l[2] != 0)) {
	result = 13;
	goto cleanup;
    }
    XFree(text);
    text = X11WasmTakeCompositionText(&event, &textLength);
    if ((text != NULL) || (textLength != 0)) {
	result = 14;
	goto cleanup;
    }
    if (X11WasmQueueCompositionEvent(X11_WASM_COMPOSITION_START,
	    (unsigned int)x11wasm_browserDisplay.rootWindow, "", 0) != 1) {
	result = 15;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)
	    || (event.xclient.data.l[0] != X11_WASM_COMPOSITION_START)
	    || (event.xclient.data.l[1] != 0)
	    || (event.xclient.data.l[2] != 0)) {
	result = 16;
	goto cleanup;
    }
    textLength = -1;
    text = X11WasmTakeCompositionText(&event, &textLength);
    if ((text != NULL) || (textLength != 0)) {
	result = 17;
	goto cleanup;
    }
    result = 1;

cleanup:
    if (text != NULL) {
	XFree(text);
    }
    BrowserClearEventQueue();
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestRetiredICInput(
    int action)
{
    Display *display = X11WasmGetDisplay(NULL);
    Window root = DefaultRootWindow(display);
    Window first = XCreateSimpleWindow(display, root, 10, 10, 60, 40, 0, 0, 0);
    Window second = XCreateSimpleWindow(display, root, 90, 10, 60, 40, 0, 0, 0);
    XIM inputMethod = XOpenIM(display, NULL, NULL, NULL);
    XIC inputContext = NULL, inactive = NULL;
    XEvent event;
    int firstEvents = 0, secondEvents = 0;
    int result = 10;

    (void)XMapWindow(display, first);
    (void)XMapWindow(display, second);
    inputContext = XCreateIC(inputMethod, XNInputStyle,
	    XIMPreeditNothing | XIMStatusNothing, XNClientWindow, first,
	    XNFocusWindow, first, NULL);
    inactive = XCreateIC(inputMethod, XNInputStyle,
	    XIMPreeditNothing | XIMStatusNothing, XNClientWindow, first,
	    XNFocusWindow, first, NULL);
    if ((inputContext == NULL) || (inactive == NULL)) {
	goto cleanup;
    }
    XSetICFocus(inputContext);
    (void)XSetInputFocus(display, first, RevertToParent, CurrentTime);
    BrowserClearEventQueue();
    EM_ASM({ Module.x11WasmBackend.startComposition("draft"); });
    (void)X11WasmQueueCompositionEvent(X11_WASM_COMPOSITION_UPDATE,
	    BrowserJsXId(second), "safe", 4);
    if (action == 0) {
	XDestroyIC(inputContext);
	inputContext = NULL;
    } else if (action == 1) {
	(void)XUnmapWindow(display, first);
    } else if (action == 2) {
	(void)XDestroyWindow(display, first);
	first = None;
    } else {
	XDestroyIC(inactive);
	inactive = NULL;
    }
    while (BrowserPopEvent(&event, NULL)) {
	if (event.type == ClientMessage) {
	    int length = 0;
	    char *text = X11WasmTakeCompositionText(&event, &length);

	    if (event.xclient.window == second) {
		secondEvents += (length == 4) && (text != NULL)
			&& (memcmp(text, "safe", 4) == 0);
	    } else {
		firstEvents++;
	    }
	    XFree(text);
	}
    }
    result = 20;
    if ((firstEvents != ((action == 3) ? 1 : 0))
	    || (secondEvents != 1) || (x11wasm_compositionPayloadList != NULL)) {
	goto cleanup;
    }
    result = 21;
    if (!EM_ASM_INT({
	const backend = Module.x11WasmBackend;
	return $0 === 3 ? backend.composing && backend.compositionWindow !== 0
	    && backend.inputContextWindow !== 0 : !backend.composing
	    && backend.compositionWindow === 0 && backend.inputContextWindow === 0
	    && backend.inputElement.value === "";
    }, action)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    if (inputContext != NULL) XDestroyIC(inputContext);
    if (inactive != NULL) XDestroyIC(inactive);
    if (inputMethod != NULL) (void)XCloseIM(inputMethod);
    (void)XSetInputFocus(display, root, RevertToNone, CurrentTime);
    if (first != None) (void)XDestroyWindow(display, first);
    (void)XDestroyWindow(display, second);
    BrowserClearEventQueue();
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestPinnedCompositionTargets(void)
{
    Display *display;
    int screen;
    Window first = None;
    Window second = None;
    XEvent event;
    int result = 0;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    first = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 10, 10, 60, 30,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen), 0,
	    NULL);
    second = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 90, 10, 60, 30,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen), 0,
	    NULL);
    if ((first == None) || (second == None)
	    || (XMapWindow(display, first) != Success)
	    || (XMapWindow(display, second) != Success)
	    || (XSelectInput(display, first, KeyPressMask) != Success)
	    || (XSelectInput(display, second, KeyPressMask) != Success)
	    || (XSetInputFocus(display, second, RevertToParent, CurrentTime)
		    != Success)) {
	result = 10;
	goto cleanup;
    }

    BrowserClearEventQueue();
    if (!X11WasmQueueCompositionEvent(X11_WASM_COMPOSITION_UPDATE,
	    (unsigned int)first, "x", 1)
	    || !BrowserPopEvent(&event, NULL)
	    || (event.type != ClientMessage)
	    || (event.xclient.window != first)) {
	result = 11;
	goto cleanup;
    }

    BrowserClearEventQueue();
    if (!BrowserQueueKeyEventFieldsAtWindow(KeyPress, first,
	    BrowserKeycodeFromKeySym(XK_a), XK_a, 0, 12, 13, CurrentTime, 0)
	    || !BrowserPopMatchingEvent(first, KeyPressMask, &event)
	    || (event.type != KeyPress)
	    || (event.xkey.window != first)
	    || ((event.xkey.state & X11_WASM_PINNED_KEY_EVENT_STATE) == 0)) {
	result = 12;
	goto cleanup;
    }

    result = 1;

cleanup:
    if (first != None) {
	(void)XDestroyWindow(display, first);
    }
    if (second != None) {
	(void)XDestroyWindow(display, second);
    }
    BrowserClearEventQueue();
    return result;
}
