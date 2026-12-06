#include "XlibInt.h"

EMSCRIPTEN_KEEPALIVE int
X11WasmTestTextEventLevels(void)
{
    static const unsigned int characters[] = {'A', '!', 'a', '1', ' ',
	0x3042, '@', '#'};
    Display *display = X11WasmGetDisplay(NULL);
    Window window = XCreateSimpleWindow(display, DefaultRootWindow(display),
	    0, 0, 40, 30, 0, 0, 0);
    KeySym mapping[] = {XK_at, XK_numbersign};
    KeySym savedMapping[X11_WASM_KEYSYMS_PER_KEYCODE];
    int savedExplicit = x11wasm_browserDisplay.keycodeMapExplicit[200];
    XEvent event;
    int direct, type, shifted, i;
    int result = 0;

    memcpy(savedMapping, x11wasm_browserDisplay.keycodeMap[200], sizeof(savedMapping));
    XSelectInput(display, window, KeyPressMask | KeyReleaseMask);
    XMapWindow(display, window);
    XSetInputFocus(display, window, RevertToParent, CurrentTime);
    XChangeKeyboardMapping(display, 200, 2, mapping, 1);
    for (direct = 0; direct < 2; direct++) {
	for (type = KeyPress; type <= KeyRelease; type++) {
	    for (shifted = 0; shifted < 2; shifted++) {
		for (i = 0; i < (int)(sizeof(characters) / sizeof(characters[0])); i++) {
		    unsigned int state = Mod1Mask | LockMask
			    | (shifted ? ShiftMask : 0);
		    KeySym expected = BrowserKeySymFromCodepoint(characters[i]);
		    KeySym actual = NoSymbol;
		    char bytes[8], expectedBytes[8];
		    int expectedLength = BrowserUtf8FromCodepoint(characters[i],
			    expectedBytes, sizeof(expectedBytes));
		    int queued;

		    BrowserClearEventQueue();
		    queued = direct
			    ? X11WasmQueueTextEventFieldsAtWindow(type, window,
				    characters[i], state, 1)
			    : X11WasmQueueTextEventFields(type, window,
				    characters[i], state, 1);
		    if (!queued || !XCheckWindowEvent(display, window,
			    KeyPressMask | KeyReleaseMask, &event)
			    || (event.type != type)
			    || ((event.xkey.state & ~(ShiftMask
				    | X11_WASM_PINNED_KEY_EVENT_STATE))
				    != (state & ~ShiftMask))
			    || (XLookupString(&event.xkey, bytes, sizeof(bytes),
				    &actual, NULL) != expectedLength)
			    || (actual != expected)
			    || memcmp(bytes, expectedBytes, (size_t)expectedLength)) {
			goto cleanup;
		    }
		    if ((i >= 6) && (event.xkey.keycode != 200)) {
			goto cleanup;
		    }
		}
	    }
	}
    }
    BrowserClearEventQueue();
    if (!BrowserQueueKeyEventFields(KeyPress, window,
	    BrowserKeycodeFromKeySym(XK_A), XK_A, ControlMask, 0, 0, 1, 0)
	    || !XCheckWindowEvent(display, window, KeyPressMask, &event)
	    || (event.xkey.state != ControlMask)
	    || (XLookupKeysym(&event.xkey, 0) != XK_a)) {
	goto cleanup;
    }
    result = 1;
cleanup:
    memcpy(x11wasm_browserDisplay.keycodeMap[200], savedMapping, sizeof(savedMapping));
    x11wasm_browserDisplay.keycodeMapExplicit[200] = savedExplicit;
    XDestroyWindow(display, window);
    BrowserClearEventQueue();
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestKeyboardAsciiMapping(void)
{
    Display *display;
    KeyCode keycode;
    KeySym lookupSym = NoSymbol;
    KeySym *mapping = NULL;
    XKeyEvent event;
    XIM inputMethod = NULL;
    XIC inputContext = NULL;
    XIC grabInputContext = NULL;
    Window focusWindow = None;
    Window grabWindow = None;
    char buffer[8];
    wchar_t wideBuffer[8];
    int keysymsPerKeycode = 0;
    int lookupLength;
    int keyboardGrabbed = 0;
    int result = 0;
    int screen;
    Status lookupStatus;
    KeySym rebindModifiers[1];

    /*
     * This broad compatibility hook returns section codes on failure so the
     * browser test can identify which cluster regressed.
     */
    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    keycode = XKeysymToKeycode(display, XK_a);
    if (keycode != 65) {
	goto cleanup;
    }
    mapping = XGetKeyboardMapping(display, keycode, 1, &keysymsPerKeycode);
    if ((mapping == NULL) || (keysymsPerKeycode < 2)
	    || (mapping[0] != XK_a) || (mapping[1] != XK_A)) {
	goto cleanup;
    }
    memset(&event, 0, sizeof(event));
    event.type = KeyPress;
    event.display = display;
    event.window = x11wasm_browserDisplay.rootWindow;
    event.keycode = keycode;
    lookupLength = XLookupString(&event, buffer, (int)sizeof(buffer),
	    &lookupSym, NULL);
    if ((XKeycodeToKeysym(display, keycode, 0) != XK_a)
	    || (XKeycodeToKeysym(display, keycode, 1) != XK_A)
	    || (lookupLength != 1) || (buffer[0] != 'a')
	    || (lookupSym != XK_a)) {
	goto cleanup;
    }
    event.state = ControlMask;
    lookupSym = NoSymbol;
    lookupLength = XLookupString(&event, buffer, (int)sizeof(buffer),
	    &lookupSym, NULL);
    if ((lookupLength != 1) || (buffer[0] != 1) || (lookupSym != XK_a)) {
	goto cleanup;
    }
    memset(buffer, 0, sizeof(buffer));
    lookupSym = NoSymbol;
    lookupStatus = XLookupNone;
    lookupLength = Xutf8LookupString(NULL, &event, buffer,
	    (int)sizeof(buffer), &lookupSym, &lookupStatus);
    if ((lookupLength != 1) || (buffer[0] != 1) || (lookupSym != XK_a)
	    || (lookupStatus != XLookupBoth)) {
	goto cleanup;
    }
    memset(wideBuffer, 0, sizeof(wideBuffer));
    lookupSym = NoSymbol;
    lookupStatus = XLookupNone;
    lookupLength = XwcLookupString(NULL, &event, wideBuffer,
	    (int)(sizeof(wideBuffer) / sizeof(wideBuffer[0])), &lookupSym,
	    &lookupStatus);
    if ((lookupLength != 1) || (wideBuffer[0] != 1)
	    || (lookupSym != XK_a) || (lookupStatus != XLookupBoth)) {
	goto cleanup;
    }
    event.state = 0;
    if (XRebindKeysym(display, XK_a, NULL, 0,
	    (const unsigned char *)"alpha", 5) != Success) {
	goto cleanup;
    }
    lookupSym = NoSymbol;
    lookupLength = XLookupString(&event, buffer, (int)sizeof(buffer),
	    &lookupSym, NULL);
    if ((lookupLength != 5) || (memcmp(buffer, "alpha", 5) != 0)
	    || (lookupSym != XK_a)) {
	goto cleanup;
    }
    lookupSym = NoSymbol;
    lookupLength = XLookupString(&event, buffer, 2, &lookupSym, NULL);
    if ((lookupLength != 2) || (memcmp(buffer, "al", 2) != 0)
	    || (lookupSym != XK_a)) {
	goto cleanup;
    }
    memset(buffer, 0, sizeof(buffer));
    lookupSym = NoSymbol;
    lookupStatus = XLookupNone;
    lookupLength = Xutf8LookupString(NULL, &event, buffer,
	    (int)sizeof(buffer), &lookupSym, &lookupStatus);
    if ((lookupLength != 5) || (memcmp(buffer, "alpha", 5) != 0)
	    || (lookupSym != XK_a) || (lookupStatus != XLookupBoth)) {
	goto cleanup;
    }
    memset(buffer, 0, sizeof(buffer));
    lookupSym = NoSymbol;
    lookupStatus = XLookupNone;
    lookupLength = Xutf8LookupString(NULL, &event, buffer, 2, &lookupSym,
	    &lookupStatus);
    if ((lookupLength != 5) || (lookupSym != XK_a)
	    || (lookupStatus != XBufferOverflow)) {
	goto cleanup;
    }
    memset(wideBuffer, 0, sizeof(wideBuffer));
    lookupSym = NoSymbol;
    lookupStatus = XLookupNone;
    lookupLength = XwcLookupString(NULL, &event, wideBuffer,
	    (int)(sizeof(wideBuffer) / sizeof(wideBuffer[0])), &lookupSym,
	    &lookupStatus);
    if ((lookupLength != 5) || (wcsncmp(wideBuffer, L"alpha", 5) != 0)
	    || (lookupSym != XK_a) || (lookupStatus != XLookupBoth)) {
	goto cleanup;
    }
    memset(wideBuffer, 0, sizeof(wideBuffer));
    lookupSym = NoSymbol;
    lookupStatus = XLookupNone;
    lookupLength = XwcLookupString(NULL, &event, wideBuffer, 2, &lookupSym,
	    &lookupStatus);
    if ((lookupLength != 5) || (lookupSym != XK_a)
	    || (lookupStatus != XBufferOverflow)) {
	goto cleanup;
    }
    rebindModifiers[0] = XK_Shift_L;
    if (XRebindKeysym(display, XK_A, rebindModifiers, 1,
	    (const unsigned char *)"SHIFT", 5) != Success) {
	goto cleanup;
    }
    event.state = ShiftMask;
    lookupSym = NoSymbol;
    lookupLength = XLookupString(&event, buffer, (int)sizeof(buffer),
	    &lookupSym, NULL);
    if ((lookupLength != 5) || (memcmp(buffer, "SHIFT", 5) != 0)
	    || (lookupSym != XK_A)) {
	goto cleanup;
    }
    event.state = 0;
    focusWindow = XCreateWindow(display, x11wasm_browserDisplay.rootWindow,
	    0, 0, 10, 10, 0, CopyFromParent, InputOutput,
	    DefaultVisual(display, screen), 0, NULL);
    grabWindow = XCreateWindow(display, x11wasm_browserDisplay.rootWindow,
	    12, 0, 10, 10, 0, CopyFromParent, InputOutput,
	    DefaultVisual(display, screen), 0, NULL);
    if ((focusWindow == None) || (grabWindow == None)
	    || (XMapWindow(display, focusWindow) != Success)
	    || (XMapWindow(display, grabWindow) != Success)) {
	goto cleanup;
    }
    inputMethod = XOpenIM(display, NULL, NULL, NULL);
    if (inputMethod == NULL) {
	goto cleanup;
    }
    inputContext = XCreateIC(inputMethod,
	    XNInputStyle, XIMPreeditNothing | XIMStatusNothing,
	    XNClientWindow, focusWindow,
	    XNFocusWindow, focusWindow,
	    NULL);
    if (inputContext == NULL) {
	goto cleanup;
    }
    grabInputContext = XCreateIC(inputMethod,
	    XNInputStyle, XIMPreeditNothing | XIMStatusNothing,
	    XNClientWindow, grabWindow,
	    XNFocusWindow, grabWindow,
	    NULL);
    if (grabInputContext == NULL) {
	goto cleanup;
    }
    XSetICFocus(inputContext);
    if (XGrabKeyboard(display, grabWindow, False, GrabModeAsync,
	    GrabModeAsync, CurrentTime) != GrabSuccess) {
	goto cleanup;
    }
    keyboardGrabbed = 1;
    memset(&event, 0, sizeof(event));
    event.type = KeyPress;
    event.display = display;
    event.window = grabWindow;
    event.root = x11wasm_browserDisplay.rootWindow;
    event.keycode = keycode;
    event.state = ControlMask;
    memset(buffer, 0, sizeof(buffer));
    lookupSym = NoSymbol;
    lookupStatus = XLookupNone;
    lookupLength = Xutf8LookupString(inputContext, &event, buffer,
	    (int)sizeof(buffer), &lookupSym, &lookupStatus);
    if ((lookupLength != 1) || (buffer[0] != 1) || (lookupSym != XK_a)
	    || (lookupStatus != XLookupBoth)) {
	goto cleanup;
    }
    memset(wideBuffer, 0, sizeof(wideBuffer));
    lookupSym = NoSymbol;
    lookupStatus = XLookupNone;
    lookupLength = XwcLookupString(inputContext, &event, wideBuffer,
	    (int)(sizeof(wideBuffer) / sizeof(wideBuffer[0])), &lookupSym,
	    &lookupStatus);
    if ((lookupLength != 1) || (wideBuffer[0] != 1)
	    || (lookupSym != XK_a) || (lookupStatus != XLookupBoth)) {
	goto cleanup;
    }
    event.state = 0;
    memset(buffer, 0, sizeof(buffer));
    lookupSym = NoSymbol;
    lookupStatus = XLookupNone;
    lookupLength = Xutf8LookupString(inputContext, &event, buffer,
	    (int)sizeof(buffer), &lookupSym, &lookupStatus);
    if ((lookupLength != 5) || (memcmp(buffer, "alpha", 5) != 0)
	    || (lookupSym != XK_a) || (lookupStatus != XLookupBoth)) {
	goto cleanup;
    }
    lookupSym = NoSymbol;
    lookupStatus = XLookupNone;
    lookupLength = Xutf8LookupString(grabInputContext, &event, buffer,
	    (int)sizeof(buffer), &lookupSym, &lookupStatus);
    if ((lookupLength != 5) || (memcmp(buffer, "alpha", 5) != 0)
	    || (lookupSym != XK_a) || (lookupStatus != XLookupBoth)) {
	goto cleanup;
    }
    memset(wideBuffer, 0, sizeof(wideBuffer));
    lookupSym = NoSymbol;
    lookupStatus = XLookupNone;
    lookupLength = XwcLookupString(inputContext, &event, wideBuffer,
	    (int)(sizeof(wideBuffer) / sizeof(wideBuffer[0])), &lookupSym,
	    &lookupStatus);
    if ((lookupLength != 5) || (wcsncmp(wideBuffer, L"alpha", 5) != 0)
	    || (lookupSym != XK_a) || (lookupStatus != XLookupBoth)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    if (keyboardGrabbed) {
	(void)XUngrabKeyboard(display, CurrentTime);
    }
    if (inputContext != NULL) {
	XDestroyIC(inputContext);
    }
    if (grabInputContext != NULL) {
	XDestroyIC(grabInputContext);
    }
    if (inputMethod != NULL) {
	(void)XCloseIM(inputMethod);
    }
    if (grabWindow != None) {
	(void)XDestroyWindow(display, grabWindow);
    }
    if (focusWindow != None) {
	(void)XDestroyWindow(display, focusWindow);
    }
    if (mapping != NULL) {
	XFree(mapping);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestBellKeyboardControlApis(void)
{
    Display *display;
    XKeyboardControl keyboardControl;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;

    memset(&keyboardControl, 0, sizeof(keyboardControl));
    keyboardControl.bell_percent = 25;
    keyboardControl.bell_pitch = 880;
    keyboardControl.bell_duration = 120;
    if (XChangeKeyboardControl(display,
	    KBBellPercent | KBBellPitch | KBBellDuration,
	    &keyboardControl) != Success) {
	return 10;
    }
    if (XBell(display, 50) != Success) {
	return 11;
    }

    memset(&keyboardControl, 0, sizeof(keyboardControl));
    keyboardControl.bell_percent = 80;
    keyboardControl.bell_pitch = 660;
    keyboardControl.bell_duration = 40;
    if (XChangeKeyboardControl(display,
	    KBBellPercent | KBBellPitch | KBBellDuration,
	    &keyboardControl) != Success) {
	return 12;
    }
    if (XBell(display, -50) != Success) {
	return 13;
    }

    memset(&keyboardControl, 0, sizeof(keyboardControl));
    keyboardControl.bell_percent = 50;
    keyboardControl.bell_pitch = 400;
    keyboardControl.bell_duration = 100;
    if (XChangeKeyboardControl(display,
	    KBBellPercent | KBBellPitch | KBBellDuration,
	    &keyboardControl) != Success) {
	return 14;
    }

    return 1;
}
