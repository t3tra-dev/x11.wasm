#include "XiInt.h"
#include "XIEvents.h"
#include <X11/extensions/XTest.h>

#include <sys/stat.h>

static Bool
BrowserTestClientMessageDataPredicate(
    Display *display,
    XEvent *eventPtr,
    XPointer arg)
{
    long value = *((long *)arg);

    (void)display;
    return ((eventPtr != NULL) && (eventPtr->type == ClientMessage)
	    && (eventPtr->xclient.data.l[0] == value)) ? True : False;
}

static int
BrowserTestMaskHasContiguousBits(
    unsigned long mask)
{
    if (mask == 0UL) {
	return 1;
    }
    while ((mask & 1UL) == 0UL) {
	mask >>= 1;
    }
    while ((mask & 1UL) != 0UL) {
	mask >>= 1;
    }
    return mask == 0UL;
}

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

static int browserTestAfterFunctionCount;

static int
BrowserTestAfterFunction(
    Display *display)
{
    if (display == &x11wasm_browserDisplay.display) {
	browserTestAfterFunctionCount++;
    }
    return Success;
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
X11WasmTestWheelEventConstants(void)
{
    Display *display;
    XSetWindowAttributes attributes;
    XWindowAttributes windowAttributes;
    XEvent event;
    Window window = None;
    long rootEventMask;
    int internal = 0;
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    rootEventMask = x11wasm_browserDisplay.rootResource.atts.event_mask;
    BrowserClearEventQueue();
    if ((X11_WASM_BROWSER_WHEEL_EVENT != (MappingNotify + 1))
	    || (X11_WASM_BROWSER_WHEEL_MASK != (1L << 28))) {
	result = 10;
	goto cleanup;
    }
#ifdef MouseWheelEvent
    result = 18;
    goto cleanup;
#endif
#ifdef MouseWheelMask
    result = 19;
    goto cleanup;
#endif
    if (XSelectInput(display, x11wasm_browserDisplay.rootWindow,
	    rootEventMask | X11_WASM_BROWSER_WHEEL_MASK) != Success) {
	result = 20;
	goto cleanup;
    }
    if (!X11WasmQueueWheelEvent((unsigned int)x11wasm_browserDisplay.rootWindow, 120,
	    0, 12, 14, CurrentTime)) {
	result = 11;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, &internal)) {
	result = 12;
	goto cleanup;
    }
    BrowserClearEventQueue();
    if ((event.type != X11_WASM_BROWSER_WHEEL_EVENT) || !internal
	    || (event.xbutton.window != x11wasm_browserDisplay.rootWindow)
	    || (event.xbutton.button != 120U)
	    || (event.xbutton.x_root != 12)
	    || (event.xbutton.y_root != 14)) {
	result = 13;
	goto cleanup;
    }
    memset(&attributes, 0, sizeof(attributes));
    attributes.event_mask = X11_WASM_BROWSER_WHEEL_MASK;
    window = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 8, 6, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    CWEventMask, &attributes);
    if (window == None) {
	result = 14;
	goto cleanup;
    }
    memset(&windowAttributes, 0, sizeof(windowAttributes));
    if ((XGetWindowAttributes(display, window, &windowAttributes) == 0)
	    || ((windowAttributes.your_event_mask
		    & X11_WASM_BROWSER_WHEEL_MASK) == 0)) {
	result = 15;
	goto cleanup;
    }
    if (XSelectInput(display, window,
	    ExposureMask | X11_WASM_BROWSER_WHEEL_MASK)
	    != Success) {
	result = 16;
	goto cleanup;
    }
    memset(&windowAttributes, 0, sizeof(windowAttributes));
    if ((XGetWindowAttributes(display, window, &windowAttributes) == 0)
	    || ((windowAttributes.your_event_mask
		    & (ExposureMask | X11_WASM_BROWSER_WHEEL_MASK))
		    != (ExposureMask | X11_WASM_BROWSER_WHEEL_MASK))) {
	result = 17;
	goto cleanup;
    }
    result = 1;

cleanup:
    (void)XSelectInput(display, x11wasm_browserDisplay.rootWindow, rootEventMask);
    BrowserClearEventQueue();
    if (window != None) {
	(void)XDestroyWindow(display, window);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestEventQueueAndKeycodeApis(void)
{
    Display *display;
    XEvent firstEvent;
    XEvent secondEvent;
    XEvent exposeEvent;
    XEvent mapEvent;
    XEvent readEvent;
    XKeyboardControl keyboardControl;
    XKeyboardState keyboardState;
    XTimeCoord *motionEvents;
    Window motionWindow = None;
    char keymap[32];
    unsigned char pointerMap[5];
    unsigned char remappedPointerMap[5] = {
	Button2, Button1, Button3, Button4, Button5
    };
    unsigned char duplicatePointerMap[5] = {
	Button1, Button1, Button3, Button4, Button5
    };
    long predicateValue = 0;
    KeyCode testKeycode;
    unsigned int keyMask;
    unsigned int i;
    int accelNumerator = -1;
    int accelDenominator = -1;
    int motionEventCount = -1;
    Time firstMotionTime = 1000;
    Time secondMotionTime = 1010;
    Time borderMotionTime = 1015;
    Time thirdMotionTime = 1020;
    int pointerThreshold = -1;
    int minKeycode = -1;
    int maxKeycode = -1;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    BrowserClearEventQueue();
    x11wasm_browserDisplay.motionHistoryStart = 0;
    x11wasm_browserDisplay.motionHistoryCount = 0;

    if (XDisplayKeycodes(display, &minKeycode, &maxKeycode) != Success) {
	return 10;
    }
    if ((minKeycode != display->min_keycode)
	    || (maxKeycode != display->max_keycode)
	    || (minKeycode != 8) || (maxKeycode != 255)) {
	return 11;
    }
    if (XDisplayKeycodes(display, NULL, NULL) != Success) {
	return 12;
    }
    testKeycode = XKeysymToKeycode(display, XK_a);
    keyMask = 1U << (testKeycode & 7U);
    if (testKeycode == 0) {
	return 13;
    }

    memset(&keyboardState, 0, sizeof(keyboardState));
    if (XGetKeyboardControl(display, &keyboardState) != Success) {
	return 14;
    }
    if ((keyboardState.key_click_percent != 0)
	    || (keyboardState.bell_percent != 50)
	    || (keyboardState.bell_pitch != 400)
	    || (keyboardState.bell_duration != 100)
	    || (keyboardState.led_mask != 0)
	    || (keyboardState.global_auto_repeat != AutoRepeatModeOn)
	    || (((unsigned char)keyboardState.auto_repeats[testKeycode >> 3]
		    & keyMask) == 0)) {
	return 15;
    }

    memset(&keyboardControl, 0, sizeof(keyboardControl));
    keyboardControl.key_click_percent = 7;
    keyboardControl.bell_percent = 25;
    keyboardControl.bell_pitch = 880;
    keyboardControl.bell_duration = 120;
    keyboardControl.led = 3;
    keyboardControl.led_mode = LedModeOn;
    keyboardControl.auto_repeat_mode = AutoRepeatModeOff;
    if (XChangeKeyboardControl(display, KBKeyClickPercent | KBBellPercent
	    | KBBellPitch | KBBellDuration | KBLed | KBLedMode
	    | KBAutoRepeatMode, &keyboardControl) != Success) {
	return 16;
    }
    memset(&keyboardState, 0, sizeof(keyboardState));
    if ((XGetKeyboardControl(display, &keyboardState) != Success)
	    || (keyboardState.key_click_percent != 7)
	    || (keyboardState.bell_percent != 25)
	    || (keyboardState.bell_pitch != 880)
	    || (keyboardState.bell_duration != 120)
	    || (keyboardState.led_mask != (1UL << 2))
	    || (keyboardState.global_auto_repeat != AutoRepeatModeOff)) {
	return 17;
    }

    keyboardControl.key = testKeycode;
    keyboardControl.auto_repeat_mode = AutoRepeatModeOff;
    if (XChangeKeyboardControl(display, KBKey | KBAutoRepeatMode,
	    &keyboardControl) != Success) {
	return 18;
    }
    memset(&keyboardState, 0, sizeof(keyboardState));
    if ((XGetKeyboardControl(display, &keyboardState) != Success)
	    || (((unsigned char)keyboardState.auto_repeats[testKeycode >> 3]
		    & keyMask) != 0)) {
	return 19;
    }
    keyboardControl.auto_repeat_mode = AutoRepeatModeOn;
    if ((XChangeKeyboardControl(display, KBKey | KBAutoRepeatMode,
		    &keyboardControl) != Success)
	    || (XAutoRepeatOn(display) != Success)) {
	return 20;
    }
    memset(&keyboardState, 0, sizeof(keyboardState));
    if ((XGetKeyboardControl(display, &keyboardState) != Success)
	    || (((unsigned char)keyboardState.auto_repeats[testKeycode >> 3]
		    & keyMask) == 0)
	    || (keyboardState.global_auto_repeat != AutoRepeatModeOn)) {
	return 21;
    }

    memset(keymap, 0x7f, sizeof(keymap));
    if (XQueryKeymap(display, keymap) != Success) {
	return 22;
    }
    for (i = 0; i < sizeof(keymap); i++) {
	if (keymap[i] != 0) {
	    return 23;
	}
    }
    if (!BrowserQueueKeyEventFields(KeyPress, x11wasm_browserDisplay.rootWindow,
	    testKeycode, XK_a, 0, 1, 2, CurrentTime, 0)) {
	return 24;
    }
    memset(keymap, 0, sizeof(keymap));
    if ((XQueryKeymap(display, keymap) != Success)
	    || (((unsigned char)keymap[testKeycode >> 3] & keyMask) == 0)) {
	return 25;
    }
    if (!BrowserQueueKeyEventFields(KeyRelease, x11wasm_browserDisplay.rootWindow,
	    testKeycode, XK_a, 0, 1, 2, CurrentTime, 0)) {
	return 26;
    }
    memset(keymap, 0, sizeof(keymap));
    if ((XQueryKeymap(display, keymap) != Success)
	    || (((unsigned char)keymap[testKeycode >> 3] & keyMask) != 0)) {
	return 27;
    }
    BrowserClearEventQueue();

    if (XAutoRepeatOff(display) != Success) {
	return 28;
    }
    memset(&keyboardState, 0, sizeof(keyboardState));
    if ((XGetKeyboardControl(display, &keyboardState) != Success)
	    || (keyboardState.global_auto_repeat != AutoRepeatModeOff)) {
	return 29;
    }
    if (XAutoRepeatOn(display) != Success) {
	return 30;
    }
    memset(&keyboardControl, 0, sizeof(keyboardControl));
    keyboardControl.key_click_percent = 0;
    keyboardControl.bell_percent = 50;
    keyboardControl.bell_pitch = 400;
    keyboardControl.bell_duration = 100;
    keyboardControl.led = 3;
    keyboardControl.led_mode = LedModeOff;
    keyboardControl.auto_repeat_mode = AutoRepeatModeOn;
    if (XChangeKeyboardControl(display, KBKeyClickPercent | KBBellPercent
	    | KBBellPitch | KBBellDuration | KBLed | KBLedMode
	    | KBAutoRepeatMode, &keyboardControl) != Success) {
	return 31;
    }
    if ((XGetPointerControl(display, &accelNumerator, &accelDenominator,
		    &pointerThreshold) != Success)
	    || (accelNumerator != 1) || (accelDenominator != 1)
	    || (pointerThreshold != 0)) {
	return 90;
    }
    if (XChangePointerControl(display, True, True, 3, 2, 7) != Success) {
	return 91;
    }
    accelNumerator = accelDenominator = pointerThreshold = -1;
    if ((XGetPointerControl(display, &accelNumerator, &accelDenominator,
		    &pointerThreshold) != Success)
	    || (accelNumerator != 3) || (accelDenominator != 2)
	    || (pointerThreshold != 7)) {
	return 92;
    }
    if (XChangePointerControl(display, True, True, -1, -1, -1) != Success) {
	return 93;
    }
    accelNumerator = accelDenominator = pointerThreshold = -1;
    if ((XGetPointerControl(display, &accelNumerator, &accelDenominator,
		    &pointerThreshold) != Success)
	    || (accelNumerator != 1) || (accelDenominator != 1)
	    || (pointerThreshold != 0)) {
	return 94;
    }
    memset(pointerMap, 0, sizeof(pointerMap));
    if ((XGetPointerMapping(display, pointerMap, (int)sizeof(pointerMap))
		    != 5)
	    || (pointerMap[0] != Button1) || (pointerMap[1] != Button2)
	    || (pointerMap[2] != Button3) || (pointerMap[3] != Button4)
	    || (pointerMap[4] != Button5)) {
	return 95;
    }
    if (XSetPointerMapping(display, remappedPointerMap, 5)
	    != MappingSuccess) {
	return 96;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XNextEvent(display, &readEvent) != Success)
	    || (readEvent.type != MappingNotify)
	    || (readEvent.xmapping.request != MappingPointer)
	    || (readEvent.xmapping.first_keycode != 0)
	    || (readEvent.xmapping.count != 0)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 105;
    }
    memset(pointerMap, 0, sizeof(pointerMap));
    if ((XGetPointerMapping(display, pointerMap, (int)sizeof(pointerMap))
		    != 5)
	    || (memcmp(pointerMap, remappedPointerMap,
		    sizeof(pointerMap)) != 0)) {
	return 97;
    }
    BrowserClearEventQueue();
    if (!X11WasmQueuePointerEvent(ButtonPress, x11wasm_browserDisplay.rootWindow,
	    Button1, 0, 41, 43, 100)
	    || !BrowserPopMatchingEvent(x11wasm_browserDisplay.rootWindow,
		    ButtonPressMask, &readEvent)
	    || (readEvent.type != ButtonPress)
	    || (readEvent.xbutton.button != Button2)
	    || (readEvent.xbutton.state != 0)
	    || (x11wasm_browserDisplay.pointerState != Button2Mask)) {
	return 108;
    }
    if (!X11WasmQueuePointerEvent(ButtonRelease, x11wasm_browserDisplay.rootWindow,
	    Button1, Button1Mask, 41, 43, 101)
	    || !BrowserPopMatchingEvent(x11wasm_browserDisplay.rootWindow,
		    ButtonReleaseMask, &readEvent)
	    || (readEvent.type != ButtonRelease)
	    || (readEvent.xbutton.button != Button2)
	    || (readEvent.xbutton.state != Button2Mask)
	    || (x11wasm_browserDisplay.pointerState != 0)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 109;
    }
    if ((XSetPointerMapping(display, duplicatePointerMap, 5)
		    != MappingSuccess)
	    || (XGetPointerMapping(display, pointerMap, (int)sizeof(pointerMap))
		    != 5)
	    || (memcmp(pointerMap, remappedPointerMap,
		    sizeof(pointerMap)) != 0)) {
	return 98;
    }
    if ((XSetPointerMapping(display, pointerMap, 4) != MappingSuccess)
	    || (XSetPointerMapping(display, duplicatePointerMap, 0)
		    != MappingSuccess)) {
	return 99;
    }
    pointerMap[0] = Button1;
    pointerMap[1] = Button2;
    pointerMap[2] = Button3;
    pointerMap[3] = Button4;
    pointerMap[4] = Button5;
    BrowserUpdatePointerState(x11wasm_browserDisplay.rootWindow, 5, 7, Button2Mask);
    if ((XSetPointerMapping(display, pointerMap, 5) != MappingBusy)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || (XGetPointerMapping(display, pointerMap, (int)sizeof(pointerMap))
		    != 5)
	    || (memcmp(pointerMap, remappedPointerMap,
		    sizeof(pointerMap)) != 0)) {
	return 107;
    }
    BrowserUpdatePointerState(x11wasm_browserDisplay.rootWindow, 5, 7, 0);
    pointerMap[0] = Button1;
    pointerMap[1] = Button2;
    pointerMap[2] = Button3;
    pointerMap[3] = Button4;
    pointerMap[4] = Button5;
    if (XSetPointerMapping(display, pointerMap, 5) != MappingSuccess) {
	return 100;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XNextEvent(display, &readEvent) != Success)
	    || (readEvent.type != MappingNotify)
	    || (readEvent.xmapping.request != MappingPointer)
	    || (readEvent.xmapping.first_keycode != 0)
	    || (readEvent.xmapping.count != 0)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 106;
    }
    motionEvents = XGetMotionEvents(display, x11wasm_browserDisplay.rootWindow,
	    CurrentTime, CurrentTime, &motionEventCount);
    if ((motionEvents != NULL) || (motionEventCount != 0)) {
	return 101;
    }
    motionWindow = XCreateSimpleWindow(display, x11wasm_browserDisplay.rootWindow,
	    10, 20, 50, 40, 2, 0, 0);
    if (motionWindow == None) {
	return 110;
    }
    if (!X11WasmQueuePointerEvent(MotionNotify, x11wasm_browserDisplay.rootWindow, 0,
	    0, 11, 13, firstMotionTime)
	    || !X11WasmQueuePointerEvent(MotionNotify, x11wasm_browserDisplay.rootWindow,
		    0, 0, 21, 23, secondMotionTime)
	    || !X11WasmQueuePointerEvent(MotionNotify, x11wasm_browserDisplay.rootWindow,
		    0, 0, 10, 25, borderMotionTime)
	    || !X11WasmQueuePointerEvent(MotionNotify, x11wasm_browserDisplay.rootWindow,
		    0, 0, 31, 33, thirdMotionTime)) {
	(void)XDestroyWindow(display, motionWindow);
	return 102;
    }
    motionEventCount = -1;
    motionEvents = XGetMotionEvents(display, x11wasm_browserDisplay.rootWindow,
	    secondMotionTime, thirdMotionTime, &motionEventCount);
    if ((motionEvents == NULL) || (motionEventCount != 3)
	    || (motionEvents[0].time != secondMotionTime)
	    || (motionEvents[0].x != 21) || (motionEvents[0].y != 23)
	    || (motionEvents[1].time != borderMotionTime)
	    || (motionEvents[1].x != 10) || (motionEvents[1].y != 25)
	    || (motionEvents[2].time != thirdMotionTime)
	    || (motionEvents[2].x != 31) || (motionEvents[2].y != 33)) {
	if (motionEvents != NULL) {
	    XFree(motionEvents);
	}
	(void)XDestroyWindow(display, motionWindow);
	return 103;
    }
    XFree(motionEvents);
    motionEvents = NULL;
    motionEventCount = -1;
    motionEvents = XGetMotionEvents(display, motionWindow, secondMotionTime,
	    CurrentTime, &motionEventCount);
    if ((motionEvents == NULL) || (motionEventCount != 3)
	    || (motionEvents[0].time != secondMotionTime)
	    || (motionEvents[0].x != 9) || (motionEvents[0].y != 1)
	    || (motionEvents[1].time != borderMotionTime)
	    || (motionEvents[1].x != -2) || (motionEvents[1].y != 3)
	    || (motionEvents[2].time != thirdMotionTime)
	    || (motionEvents[2].x != 19) || (motionEvents[2].y != 11)) {
	if (motionEvents != NULL) {
	    XFree(motionEvents);
	}
	(void)XDestroyWindow(display, motionWindow);
	return 111;
    }
    XFree(motionEvents);
    motionEvents = NULL;
    motionEventCount = -1;
    motionEvents = XGetMotionEvents(display, x11wasm_browserDisplay.rootWindow,
	    firstMotionTime + 1, secondMotionTime - 1, &motionEventCount);
    if ((motionEvents != NULL) || (motionEventCount != 0)) {
	if (motionEvents != NULL) {
	    XFree(motionEvents);
	}
	(void)XDestroyWindow(display, motionWindow);
	return 104;
    }
    if (XDestroyWindow(display, motionWindow) != Success) {
	return 112;
    }
    BrowserClearEventQueue();

    memset(&firstEvent, 0, sizeof(firstEvent));
    firstEvent.type = ClientMessage;
    firstEvent.xclient.display = display;
    firstEvent.xclient.window = x11wasm_browserDisplay.rootWindow;
    firstEvent.xclient.format = 32;
    firstEvent.xclient.data.l[0] = 1001;

    memset(&secondEvent, 0, sizeof(secondEvent));
    secondEvent.type = ClientMessage;
    secondEvent.xclient.display = display;
    secondEvent.xclient.window = x11wasm_browserDisplay.rootWindow;
    secondEvent.xclient.format = 32;
    secondEvent.xclient.data.l[0] = 1002;

    if (!BrowserEnqueue(&x11wasm_primaryClient, &firstEvent, 0, 0) || !BrowserEnqueue(&x11wasm_primaryClient, &secondEvent, 0, 0)) {
	return 20;
    }
    if ((XEventsQueued(display, QueuedAlready) != 2)
	    || (XPending(display) != 2)) {
	return 21;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XPeekEvent(display, &readEvent) != Success)
	    || (readEvent.type != ClientMessage)
	    || (readEvent.xclient.data.l[0] != 1001)
	    || (XEventsQueued(display, QueuedAlready) != 2)) {
	return 22;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XNextEvent(display, &readEvent) != Success)
	    || (readEvent.type != ClientMessage)
	    || (readEvent.xclient.data.l[0] != 1001)
	    || (XEventsQueued(display, QueuedAlready) != 1)) {
	return 23;
    }
    if ((XPutBackEvent(display, &readEvent) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 2)) {
	return 24;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XNextEvent(display, &readEvent) != Success)
	    || (readEvent.type != ClientMessage)
	    || (readEvent.xclient.data.l[0] != 1001)) {
	return 25;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XNextEvent(display, &readEvent) != Success)
	    || (readEvent.type != ClientMessage)
	    || (readEvent.xclient.data.l[0] != 1002)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 26;
    }
    if ((XPutBackEvent(display, NULL) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 27;
    }
    if (!BrowserEnqueue(&x11wasm_primaryClient, &firstEvent, 0, 0)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || (XSync(display, True) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 28;
    }
    if (!BrowserEnqueue(&x11wasm_primaryClient, &firstEvent, 0, 0)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || (XSync(display, False) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)) {
	return 29;
    }
    BrowserClearEventQueue();

    if (!BrowserEnqueue(&x11wasm_primaryClient, &firstEvent, 0, 0) || !BrowserEnqueue(&x11wasm_primaryClient, &secondEvent, 0, 0)) {
	return 30;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XCheckTypedEvent(display, ClientMessage, &readEvent) != True)
	    || (readEvent.xclient.data.l[0] != 1001)
	    || (XEventsQueued(display, QueuedAlready) != 1)) {
	return 31;
    }
    predicateValue = 1002;
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XCheckIfEvent(display, &readEvent,
		    BrowserTestClientMessageDataPredicate,
		    (XPointer)&predicateValue) != True)
	    || (readEvent.xclient.data.l[0] != 1002)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 32;
    }
    predicateValue = 9999;
    memset(&readEvent, 0x7f, sizeof(readEvent));
    if ((XCheckIfEvent(display, &readEvent,
		    BrowserTestClientMessageDataPredicate,
		    (XPointer)&predicateValue) != False)
	    || (readEvent.type != 0)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 33;
    }

    firstEvent.xclient.window = x11wasm_browserDisplay.rootWindow;
    secondEvent.xclient.window = x11wasm_browserDisplay.rootWindow + 100;
    if (!BrowserEnqueue(&x11wasm_primaryClient, &firstEvent, 0, 0) || !BrowserEnqueue(&x11wasm_primaryClient, &secondEvent, 0, 0)) {
	return 40;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XCheckTypedWindowEvent(display, x11wasm_browserDisplay.rootWindow + 100,
		    ClientMessage, &readEvent) != True)
	    || (readEvent.xclient.data.l[0] != 1002)
	    || (XEventsQueued(display, QueuedAlready) != 1)) {
	return 41;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XCheckTypedWindowEvent(display, x11wasm_browserDisplay.rootWindow + 100,
		    ClientMessage, &readEvent) != False)
	    || (readEvent.type != 0)
	    || (XNextEvent(display, &readEvent) != Success)
	    || (readEvent.xclient.data.l[0] != 1001)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 42;
    }

    firstEvent.xclient.window = x11wasm_browserDisplay.rootWindow;
    secondEvent.xclient.window = x11wasm_browserDisplay.rootWindow;
    if (!BrowserEnqueue(&x11wasm_primaryClient, &firstEvent, 0, 0) || !BrowserEnqueue(&x11wasm_primaryClient, &secondEvent, 0, 0)) {
	return 50;
    }
    predicateValue = 1002;
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XPeekIfEvent(display, &readEvent,
		    BrowserTestClientMessageDataPredicate,
		    (XPointer)&predicateValue) != Success)
	    || (readEvent.xclient.data.l[0] != 1002)
	    || (XEventsQueued(display, QueuedAlready) != 2)) {
	return 51;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XIfEvent(display, &readEvent,
		    BrowserTestClientMessageDataPredicate,
		    (XPointer)&predicateValue) != Success)
	    || (readEvent.xclient.data.l[0] != 1002)
	    || (XEventsQueued(display, QueuedAlready) != 1)) {
	return 52;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XNextEvent(display, &readEvent) != Success)
	    || (readEvent.xclient.data.l[0] != 1001)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 53;
    }

    memset(&exposeEvent, 0, sizeof(exposeEvent));
    BrowserSetCommonEventFields(&exposeEvent, Expose,
	    x11wasm_browserDisplay.rootWindow, CurrentTime);
    exposeEvent.xexpose.window = x11wasm_browserDisplay.rootWindow;
    exposeEvent.xexpose.width = 5;
    exposeEvent.xexpose.height = 7;
    memset(&mapEvent, 0, sizeof(mapEvent));
    BrowserSetCommonEventFields(&mapEvent, MapNotify,
	    x11wasm_browserDisplay.rootWindow, CurrentTime);
    mapEvent.xmap.event = x11wasm_browserDisplay.rootWindow;
    mapEvent.xmap.window = x11wasm_browserDisplay.rootWindow;
    if (!BrowserEnqueue(&x11wasm_primaryClient, &firstEvent, 0, 0) || !BrowserEnqueue(&x11wasm_primaryClient, &exposeEvent, 0, 0)
	    || !BrowserEnqueue(&x11wasm_primaryClient, &mapEvent, 0, 0)) {
	return 60;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XCheckMaskEvent(display, ExposureMask, &readEvent) != True)
	    || (readEvent.type != Expose)
	    || (readEvent.xexpose.width != 5)
	    || (XEventsQueued(display, QueuedAlready) != 2)) {
	return 61;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XCheckWindowEvent(display, x11wasm_browserDisplay.rootWindow,
		    StructureNotifyMask, &readEvent) != True)
	    || (readEvent.type != MapNotify)
	    || (XEventsQueued(display, QueuedAlready) != 1)) {
	return 62;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XCheckWindowEvent(display, x11wasm_browserDisplay.rootWindow,
		    StructureNotifyMask, &readEvent) != False)
	    || (readEvent.type != 0)
	    || (XEventsQueued(display, QueuedAlready) != 1)) {
	return 63;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XNextEvent(display, &readEvent) != Success)
	    || (readEvent.type != ClientMessage)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 64;
    }
    if (!BrowserEnqueue(&x11wasm_primaryClient, &exposeEvent, 0, 0)) {
	return 65;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XMaskEvent(display, ExposureMask, &readEvent) != Success)
	    || (readEvent.type != Expose)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 66;
    }
    BrowserClearEventQueue();
    return 1;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestGrowingEventQueue(void)
{
    Display *display;
    XEvent event;
    XEvent readEvent;
    long match = 2048;
    int internal;
    int i;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    BrowserClearEventQueue();
    BrowserSetCommonEventFields(&event, ClientMessage,
	    x11wasm_browserDisplay.rootWindow, CurrentTime);
    event.xclient.format = 32;

    for (i = 0; i < 256; i++) {
	event.xclient.data.l[0] = i;
	if (!BrowserEnqueue(&x11wasm_primaryClient, &event, i & 1, 0)) {
	    return 10;
	}
    }
    for (i = 0; i < 129; i++) {
	if (!BrowserPopEvent(&readEvent, &internal)
		|| (readEvent.xclient.data.l[0] != i)
		|| (internal != (i & 1))) {
	    return 11;
	}
    }
    for (i = 256; i < 8193; i++) {
	event.xclient.data.l[0] = i;
	if (!BrowserEnqueue(&x11wasm_primaryClient, &event, i & 1, 0)) {
	    return 12;
	}
    }
    if ((XEventsQueued(display, QueuedAlready) != 8064)
	    || (QLength(display) != 8064)
	    || (XPeekEvent(display, &readEvent) != Success)
	    || (readEvent.xclient.data.l[0] != 129)) {
	return 13;
    }
    if (!XCheckIfEvent(display, &readEvent,
	    BrowserTestClientMessageDataPredicate, (XPointer)&match)
	    || (readEvent.xclient.data.l[0] != match)) {
	return 14;
    }
    XSetSelectionOwner(display, XA_PRIMARY, x11wasm_browserDisplay.rootWindow, CurrentTime);
    if (!BrowserQueueSelectionRequest(&x11wasm_primaryClient, x11wasm_browserDisplay.rootWindow,
	    x11wasm_browserDisplay.rootWindow, XA_PRIMARY, XA_STRING, XA_CUT_BUFFER0,
	    CurrentTime)) {
	return 15;
    }
    BrowserFailQueuedSelectionRequestsForOwner(x11wasm_browserDisplay.rootWindow, XA_PRIMARY);
    BrowserDeleteSelectionOwner(XA_PRIMARY);
    if (!XCheckTypedEvent(display, SelectionNotify, &readEvent)
	    || (readEvent.xselection.property != None)
	    || (readEvent.xselection.requestor != x11wasm_browserDisplay.rootWindow)) {
	return 16;
    }
    BrowserSetCommonEventFields(&event, MapNotify,
	    x11wasm_browserDisplay.rootWindow, CurrentTime);
    event.xmap.event = x11wasm_browserDisplay.rootWindow;
    event.xmap.window = x11wasm_browserDisplay.rootWindow;
    if (!BrowserEnqueue(&x11wasm_primaryClient, &event, 0, 0)
	    || !XCheckWindowEvent(display, x11wasm_browserDisplay.rootWindow,
		    StructureNotifyMask, &readEvent)
	    || (readEvent.type != MapNotify)) {
	return 17;
    }
    for (i = 129; i < 8193; i++) {
	if (i == match) {
	    continue;
	}
	if (!BrowserPopEvent(&readEvent, &internal)
		|| (readEvent.type != ClientMessage)
		|| (readEvent.xclient.data.l[0] != i)
		|| (internal != (i & 1))) {
	    return 18;
	}
    }
    if ((XEventsQueued(display, QueuedAlready) != 0)
	    || (QLength(display) != 0)) {
	return 19;
    }
    return 1;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestPutBackEventQueueGrowth(void)
{
    Display *display;
    XEvent event;
    XEvent readEvent;
    int i;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    BrowserClearEventQueue();
    BrowserSetCommonEventFields(&event, ClientMessage,
	    x11wasm_browserDisplay.rootWindow, CurrentTime);
    event.xclient.format = 32;
    for (i = 0; i < 256; i++) {
	event.xclient.data.l[0] = i;
	if (!BrowserEnqueue(&x11wasm_primaryClient, &event, 0, 0)) {
	    return 10;
	}
    }
    for (i = 1; i <= 4097; i++) {
	event.xclient.data.l[0] = -i;
	if (XPutBackEvent(display, &event) != Success) {
	    return 11;
	}
    }
    if ((XEventsQueued(display, QueuedAlready) != 4353)
	    || (XPeekEvent(display, &readEvent) != Success)
	    || (readEvent.xclient.data.l[0] != -4097)) {
	return 12;
    }
    for (i = 4097; i > 0; i--) {
	if ((XNextEvent(display, &readEvent) != Success)
		|| (readEvent.xclient.data.l[0] != -i)) {
	    return 13;
	}
    }
    for (i = 0; i < 256; i++) {
	if ((XNextEvent(display, &readEvent) != Success)
		|| (readEvent.xclient.data.l[0] != i)) {
	    return 14;
	}
    }
    if (XEventsQueued(display, QueuedAlready) != 0) {
	return 15;
    }
    BrowserClearEventQueue();
    return 1;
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

EMSCRIPTEN_KEEPALIVE int
X11WasmTestDomInputSelectionMasks(void)
{
    Display *display;
    XSetWindowAttributes attributes;
    XEvent event;
    Window parent = None;
    Window child = None;
    Window grabWindow = None;
    Window ownerTarget = None;
    int grabRootX = 0;
    int grabRootY = 0;
    int ownerTargetRootX = 0;
    int ownerTargetRootY = 0;
    unsigned int keycode;
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    keycode = (unsigned int)XKeysymToKeycode(display, XK_a);
    if (keycode == 0) {
	return 2;
    }
    BrowserClearEventQueue();
    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 20, 20, 100,
	    80, 0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    child = XCreateWindow(display, parent, 5, 6, 30, 20, 0, CopyFromParent,
	    InputOutput, DefaultVisual(display, screen), 0, NULL);
    grabWindow = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 140, 20,
	    40, 40, 0, CopyFromParent, InputOutput,
	    DefaultVisual(display, screen), 0, NULL);
    ownerTarget = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 190, 20,
	    40, 40, 0, CopyFromParent, InputOutput,
	    DefaultVisual(display, screen), 0, NULL);
    if ((parent == None) || (child == None) || (grabWindow == None)
	    || (ownerTarget == None)
	    || (XMapWindow(display, parent) != Success)
	    || (XMapWindow(display, child) != Success)
	    || (XMapWindow(display, grabWindow) != Success)
	    || (XMapWindow(display, ownerTarget) != Success)) {
	result = 3;
	goto cleanup;
    }
    BrowserWindowRootOffset(grabWindow, &grabRootX, &grabRootY);
    BrowserWindowRootOffset(ownerTarget, &ownerTargetRootX,
	    &ownerTargetRootY);

    BrowserClearEventQueue();
    if ((XSelectInput(display, parent,
		    KeyPressMask | ButtonPressMask | PointerMotionMask)
		    != Success)
	    || (XSelectInput(display, child, NoEventMask) != Success)
	    || (XSetInputFocus(display, child, RevertToParent, CurrentTime)
		    != Success)) {
	result = 4;
	goto cleanup;
    }
    BrowserClearEventQueue();
    if (!BrowserQueueKeyEventFields(KeyPress, child, keycode, XK_a, 0,
	    26, 27, 1000, 0)
	    || !BrowserPopMatchingEvent(parent, KeyPressMask, &event)
	    || (event.type != KeyPress) || (event.xkey.window != parent)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	result = 5;
	goto cleanup;
    }
    if (!X11WasmQueuePointerEvent(ButtonPress, x11wasm_browserDisplay.rootWindow,
	    Button1, 0, 26, 27, 1001)
	    || !BrowserPopMatchingEvent(parent, ButtonPressMask, &event)
	    || (event.type != ButtonPress) || (event.xbutton.window != parent)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	result = 6;
	goto cleanup;
    }
    (void)X11WasmQueuePointerEvent(ButtonRelease, x11wasm_browserDisplay.rootWindow,
	    Button1, Button1Mask, 26, 27, 1002);
    BrowserClearEventQueue();
    if (!X11WasmQueuePointerEvent(MotionNotify, x11wasm_browserDisplay.rootWindow,
	    0, 0, 27, 28, 1003)
	    || !BrowserPopMatchingEvent(parent, PointerMotionMask, &event)
	    || (event.type != MotionNotify) || (event.xmotion.window != parent)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	result = 7;
	goto cleanup;
    }

    if ((XSelectInput(display, child,
		    KeyPressMask | ButtonPressMask | PointerMotionMask)
		    != Success)
	    || (XSetInputFocus(display, child, RevertToParent, CurrentTime)
		    != Success)) {
	result = 8;
	goto cleanup;
    }
    BrowserClearEventQueue();
    if (!BrowserQueueKeyEventFields(KeyPress, child, keycode, XK_a, 0,
	    26, 27, 1010, 0)
	    || !BrowserPopMatchingEvent(child, KeyPressMask, &event)
	    || (event.type != KeyPress) || (event.xkey.window != child)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	result = 9;
	goto cleanup;
    }
    if (!X11WasmQueuePointerEvent(ButtonPress, x11wasm_browserDisplay.rootWindow,
	    Button1, 0, 26, 27, 1011)
	    || !BrowserPopMatchingEvent(child, ButtonPressMask, &event)
	    || (event.type != ButtonPress) || (event.xbutton.window != child)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	result = 10;
	goto cleanup;
    }
    (void)X11WasmQueuePointerEvent(ButtonRelease, x11wasm_browserDisplay.rootWindow,
	    Button1, Button1Mask, 26, 27, 1012);
    BrowserClearEventQueue();
    if (!X11WasmQueuePointerEvent(MotionNotify, x11wasm_browserDisplay.rootWindow,
	    0, 0, 27, 28, 1013)
	    || !BrowserPopMatchingEvent(child, PointerMotionMask, &event)
	    || (event.type != MotionNotify) || (event.xmotion.window != child)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	result = 11;
	goto cleanup;
    }

    memset(&attributes, 0, sizeof(attributes));
    attributes.do_not_propagate_mask =
	    KeyPressMask | ButtonPressMask | PointerMotionMask;
    if ((XChangeWindowAttributes(display, child, CWDontPropagate,
		    &attributes) != Success)
	    || (XSelectInput(display, child, NoEventMask) != Success)
	    || (XSetInputFocus(display, child, RevertToParent, CurrentTime)
		    != Success)) {
	result = 12;
	goto cleanup;
    }
    BrowserClearEventQueue();
    if (BrowserQueueKeyEventFields(KeyPress, child, keycode, XK_a, 0,
	    26, 27, 1020, 0)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	result = 13;
	goto cleanup;
    }
    if (X11WasmQueuePointerEvent(ButtonPress, x11wasm_browserDisplay.rootWindow,
	    Button1, 0, 26, 27, 1021)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	result = 14;
	goto cleanup;
    }
    if (X11WasmQueuePointerEvent(MotionNotify, x11wasm_browserDisplay.rootWindow,
	    0, 0, 27, 28, 1022)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	result = 15;
	goto cleanup;
    }

    if ((XSelectInput(display, ownerTarget,
		    EnterWindowMask | ButtonReleaseMask | PointerMotionMask)
		    != Success)
	    || (XGrabPointer(display, grabWindow, True,
		    ButtonReleaseMask | PointerMotionMask, GrabModeAsync,
		    GrabModeAsync, None, None, CurrentTime) != GrabSuccess)) {
	result = 16;
	goto cleanup;
    }
    BrowserUpdatePointerState(grabWindow, grabRootX + 1, grabRootY + 1,
	    Button1Mask);
    x11wasm_browserDisplay.pointerCaptureWindow = grabWindow;
    BrowserSyncPointerState();
    BrowserClearEventQueue();
    if (!X11WasmQueuePointerEvent(MotionNotify, x11wasm_browserDisplay.rootWindow,
	    0, Button1Mask, ownerTargetRootX + 2, ownerTargetRootY + 3,
	    1030)
	    || !BrowserPopMatchingEvent(ownerTarget, EnterWindowMask, &event)
	    || (event.type != EnterNotify)
	    || (event.xcrossing.window != ownerTarget)
	    || (event.xcrossing.x != 2)
	    || (event.xcrossing.y != 3)
	    || XPending(display) != 0
	    || !X11WasmQueuePointerEvent(MotionNotify, x11wasm_browserDisplay.rootWindow,
		    0, Button1Mask, ownerTargetRootX + 3, ownerTargetRootY + 3, 1031)
	    || !BrowserPopMatchingEvent(ownerTarget, PointerMotionMask, &event)
	    || (event.type != MotionNotify)
	    || (event.xmotion.window != ownerTarget)
	    || (event.xmotion.x != 3)
	    || (event.xmotion.y != 3)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	result = 17;
	goto cleanup;
    }
    memset(&attributes, 0, sizeof(attributes));
    attributes.do_not_propagate_mask = ButtonReleaseMask;
    if ((XChangeWindowAttributes(display, ownerTarget, CWDontPropagate,
		    &attributes) != Success)
	    || (XSelectInput(display, ownerTarget, NoEventMask) != Success)) {
	result = 18;
	goto cleanup;
    }
    BrowserClearEventQueue();
    if (!X11WasmQueuePointerEvent(ButtonRelease, x11wasm_browserDisplay.rootWindow,
	    Button1, Button1Mask, ownerTargetRootX + 2, ownerTargetRootY + 3,
	    1031)
	    || !BrowserPopEvent(&event, NULL)
	    || (event.type != ButtonRelease)
	    || (event.xbutton.window != grabWindow)
	    || (event.xbutton.x_root != ownerTargetRootX + 2)
	    || (event.xbutton.y_root != ownerTargetRootY + 3)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	result = 19;
	goto cleanup;
    }
    if (XUngrabPointer(display, CurrentTime) != Success) {
	result = 20;
	goto cleanup;
    }
    result = 1;

cleanup:
    (void)XUngrabPointer(display, CurrentTime);
    BrowserClearEventQueue();
    x11wasm_browserDisplay.pointerCaptureWindow = None;
    BrowserSyncPointerState();
    if (ownerTarget != None) {
	(void)XDestroyWindow(display, ownerTarget);
    }
    if (grabWindow != None) {
	(void)XDestroyWindow(display, grabWindow);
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

EMSCRIPTEN_KEEPALIVE int
X11WasmTestConfigureDomPointerMapping(unsigned int window, int remapped)
{
    Display *display;
    Window xid = (Window)window;
    unsigned char pointerMap[5] = {
	Button1, Button2, Button3, Button4, Button5
    };

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    if (BrowserWindowResource(xid) == NULL) {
	return 0;
    }
    if (remapped) {
	pointerMap[0] = Button2;
	pointerMap[1] = Button1;
    }
    if ((XSetPointerMapping(display, pointerMap, 5) != MappingSuccess)
	    || (XSelectInput(display, xid, remapped
		    ? (ButtonPressMask | ButtonReleaseMask) : NoEventMask)
		    != Success)) {
	return 0;
    }
    BrowserClearEventQueue();
    return 1;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestReadDomPointerMappingEvents(unsigned int window)
{
    Display *display;
    Window xid = (Window)window;
    XEvent event;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    if (BrowserWindowResource(xid) == NULL) {
	return 0;
    }
    if (!BrowserPopMatchingEvent(xid, ButtonPressMask, &event)) {
	return 2;
    }
    if ((event.type != ButtonPress) || (event.xbutton.button != Button2)
	    || (event.xbutton.state != 0)) {
	return 3;
    }
    if (!BrowserPopMatchingEvent(xid, ButtonReleaseMask, &event)) {
	return 4;
    }
    if ((event.type != ButtonRelease) || (event.xbutton.button != Button2)
	    || (event.xbutton.state != Button2Mask)) {
	return 5;
    }
    if (XEventsQueued(display, QueuedAlready) != 0) {
	return 6;
    }
    return 1;
}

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
X11WasmTestPointerCancellation(
    int explicitGrab)
{
    Display *display = X11WasmGetDisplay(NULL);
    Window root = DefaultRootWindow(display);
    Window window = XCreateSimpleWindow(display, root, 10, 10, 80, 60,
	    0, 0, 0);
    unsigned int mask = ButtonPressMask | ButtonReleaseMask | PointerMotionMask;
    XEvent event;
    int result = 0;

    (void)XMapWindow(display, window);
    (void)XSelectInput(display, window, mask);
    if (explicitGrab) {
	(void)XGrabPointer(display, window, False, mask, GrabModeAsync,
		GrabModeAsync, None, None, CurrentTime);
    } else {
	(void)XGrabButton(display, Button1, ShiftMask, window, False, mask,
		GrabModeAsync, GrabModeAsync, None, None);
    }
    BrowserClearEventQueue();
    (void)X11WasmQueuePointerEvent(ButtonPress, BrowserJsXId(root),
	    Button1, ShiftMask, 15, 15, CurrentTime);
    if ((x11wasm_browserDisplay.pointerGrabWindow != window)
	    || (x11wasm_browserDisplay.pointerCaptureWindow != window)
	    || ((x11wasm_browserDisplay.pointerState & Button1Mask) == 0)) {
	result = 10;
	goto cleanup;
    }
    if (!XCheckWindowEvent(display, window, ButtonPressMask, &event)) {
	result = 12;
	goto cleanup;
    }
    (void)X11WasmCancelPointerInput();
    if ((x11wasm_browserDisplay.pointerCaptureWindow != None)
	    || (x11wasm_browserDisplay.pointerState != ShiftMask)
	    || (x11wasm_browserDisplay.pointerGrabWindow
		    != (explicitGrab ? window : None))) {
	result = 11;
	goto cleanup;
    }
    (void)X11WasmQueuePointerEvent(ButtonPress, BrowserJsXId(root),
	    Button1, ShiftMask, 15, 15, CurrentTime);
    (void)X11WasmQueuePointerEvent(ButtonRelease, BrowserJsXId(root),
	    Button1, ShiftMask | Button1Mask, 15, 15, CurrentTime);
    if (!XCheckWindowEvent(display, window, ButtonPressMask, &event)
	    || (event.xbutton.state != ShiftMask)
	    || !XCheckWindowEvent(display, window, ButtonReleaseMask, &event)
	    || (event.xbutton.state != (ShiftMask | Button1Mask))
	    || (x11wasm_browserDisplay.pointerCaptureWindow != None)) {
	result = 13;
	goto cleanup;
    }
    result = 1;

cleanup:
    (void)XUngrabPointer(display, CurrentTime);
    (void)XDestroyWindow(display, window);
    BrowserClearEventQueue();
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestUnviewableInputLifetime(
    int scenario)
{
    Display *display = X11WasmGetDisplay(NULL);
    Window root = DefaultRootWindow(display);
    Window parent = XCreateSimpleWindow(display, root, 10, 10, 160, 100,
	    0, 0, 0);
    Window child = XCreateSimpleWindow(display, parent, 0, 0, 60, 40,
	    0, 0, 0);
    Window confine = XCreateSimpleWindow(display, parent, 70, 0, 60, 40,
	    0, 0, 0);
    XIM inputMethod = XOpenIM(display, NULL, NULL, NULL);
    XIC inputContext = NULL;
    int result = 0;

    (void)XMapWindow(display, parent);
    (void)XMapWindow(display, child);
    (void)XMapWindow(display, confine);
    if (inputMethod == NULL) {
	result = 10;
	goto cleanup;
    }
    inputContext = XCreateIC(inputMethod, XNInputStyle,
	    XIMPreeditNothing | XIMStatusNothing, XNClientWindow, child,
	    XNFocusWindow, child, NULL);
    if (inputContext == NULL) {
	result = 11;
	goto cleanup;
    }
    XSetICFocus(inputContext);
    (void)XSetInputFocus(display, child, RevertToParent, CurrentTime);
    if ((XGrabPointer(display, child, False,
	    ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
	    GrabModeAsync, GrabModeAsync, confine, None, CurrentTime)
	    != GrabSuccess)
	    || (XGrabKeyboard(display, child, False, GrabModeAsync,
		    GrabModeAsync, CurrentTime) != GrabSuccess)) {
	result = 12;
	goto cleanup;
    }
    (void)X11WasmQueuePointerEvent(ButtonPress, BrowserJsXId(root),
	    Button1, 0, 15, 15, CurrentTime);
    if (scenario == 3) {
	(void)XDestroyWindow(display, parent);
	parent = None;
    } else {
	(void)XUnmapWindow(display, (scenario == 0) ? parent
		: ((scenario == 1) ? child : confine));
    }
    if (x11wasm_browserDisplay.pointerGrabWindow != None) {
	result = 20;
	goto cleanup;
    }
    if (scenario != 2) {
	if (x11wasm_browserDisplay.keyboardGrabWindow != None) {
	    result = 21;
	    goto cleanup;
	}
	if (x11wasm_focusedInputContext != NULL) {
	    result = 22;
	    goto cleanup;
	}
	if (x11wasm_browserDisplay.pointerCaptureWindow != None) {
	    result = 25;
	    goto cleanup;
	}
	if ((x11wasm_browserDisplay.focusWindow != ((scenario == 1)
		? parent : root))
		|| (x11wasm_browserDisplay.focusRevertTo != RevertToNone)) {
	    result = 23;
	    goto cleanup;
	}
    } else if ((x11wasm_browserDisplay.keyboardGrabWindow != child)
	    || (x11wasm_focusedInputContext != inputContext)) {
	result = 24;
	goto cleanup;
    }
    result = 1;

cleanup:
    (void)XUngrabPointer(display, CurrentTime);
    (void)XUngrabKeyboard(display, CurrentTime);
    (void)XSetInputFocus(display, root, RevertToNone, CurrentTime);
    if (inputContext != NULL) {
	XDestroyIC(inputContext);
    }
    if (inputMethod != NULL) {
	(void)XCloseIM(inputMethod);
    }
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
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

EMSCRIPTEN_KEEPALIVE int
X11WasmTestDomCrossingPairs(void)
{
    Display *display = X11WasmGetDisplay(NULL);
    Window root = DefaultRootWindow(display);
    Window left = XCreateSimpleWindow(display, root, 10, 10, 20, 20, 0, 0, 0);
    Window right = XCreateSimpleWindow(display, root, 50, 10, 20, 20, 0, 0, 0);
    XEvent event;
    int result = 0;

    XMapWindow(display, left);
    XMapWindow(display, right);
    XSelectInput(display, root, NoEventMask);
    XSelectInput(display, left, EnterWindowMask | LeaveWindowMask);
    XSelectInput(display, right, EnterWindowMask | LeaveWindowMask | PointerMotionMask);
    BrowserUpdatePointerState(left, 15, 15, 0);
    BrowserClearEventQueue();
    if (!X11WasmQueueCrossingEvent(LeaveNotify, root, ShiftMask, 55, 15, 1)
	    || X11WasmQueueCrossingEvent(EnterNotify, root, ShiftMask, 55, 15, 1)
	    || !X11WasmQueuePointerEvent(MotionNotify, root, 0, ShiftMask, 55, 15, 1)
	    || !BrowserPopEvent(&event, NULL)
	    || (event.type != LeaveNotify) || (event.xcrossing.window != left)
	    || (event.xcrossing.detail != NotifyNonlinear)
	    || (event.xcrossing.state != ShiftMask)
	    || !BrowserPopEvent(&event, NULL)
	    || (event.type != EnterNotify) || (event.xcrossing.window != right)
	    || (event.xcrossing.detail != NotifyNonlinear)
	    || (event.xcrossing.x != 5) || (event.xcrossing.y != 5)
	    || !BrowserPopEvent(&event, NULL)
	    || (event.type != MotionNotify) || (event.xmotion.window != right)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    if (!X11WasmQueueCrossingEvent(EnterNotify, root, 0, 15, 15, 2)
	    || X11WasmQueueCrossingEvent(LeaveNotify, root, 0, 15, 15, 2)
	    || !BrowserPopEvent(&event, NULL)
	    || (event.type != LeaveNotify) || (event.xcrossing.window != right)
	    || !BrowserPopEvent(&event, NULL)
	    || (event.type != EnterNotify) || (event.xcrossing.window != left)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    result = 1;
cleanup:
    XDestroyWindow(display, left);
    XDestroyWindow(display, right);
    BrowserClearEventQueue();
    return result;
}

/* The initial warp precedes the grab. A synchronous grab may only hold
 * subsequent input, including raw browser button modifiers and timestamps. */
EMSCRIPTEN_KEEPALIVE int
X11WasmTestFrozenPointerQueue(void)
{
    Display *owner = XOpenDisplay(NULL);
    Display *other = XOpenDisplay(NULL);
    Window root = DefaultRootWindow(owner);
    Window w = XCreateSimpleWindow(other, root, 20, 20, 80, 80, 0, 0, 0);
    long mask = ButtonPressMask | ButtonReleaseMask | PointerMotionMask;
    int previousX, previousY, x, y;
    Window rootReturn, childReturn;
    unsigned int buttons;
    XEvent event;
    int ok = 0;

    XMapWindow(other, w);
    XWarpPointer(owner, None, w, 0, 0, 0, 0, 1, 1);
    XSelectInput(other, w, mask);
    XSync(other, True);
    XWarpPointer(owner, None, w, 0, 0, 0, 0, 2, 3);
    if (XGrabPointer(owner, w, False, mask, GrabModeSync, GrabModeAsync,
	    None, None, CurrentTime) != GrabSuccess) goto done;
    if (!XCheckTypedEvent(other, MotionNotify, &event)) goto done;
    XQueryPointer(other, root, &rootReturn, &childReturn, &previousX, &previousY, &x, &y, &buttons);
    Time t = x11wasm_eventTime + 10;
    X11WasmQueuePointerEvent(ButtonPress, w, Button1, ShiftMask, previousX + 1, previousY, t);
    X11WasmQueuePointerEvent(MotionNotify, w, 0, ShiftMask | Button1Mask, previousX + 2, previousY, t + 1);
    X11WasmQueuePointerEvent(ButtonRelease, w, Button1, ShiftMask | Button1Mask, previousX + 3, previousY, t + 2);
    XWarpPointer(owner, None, None, 0, 0, 0, 0, 2, 4);
    XAllowEvents(other, AsyncPointer, CurrentTime);
    XQueryPointer(other, root, &rootReturn, &childReturn, &x, &y, NULL, NULL, &buttons);
    if (x != previousX || y != previousY || buttons != 0 || XPending(owner) || XPending(other)) goto done;
    XAllowEvents(owner, AsyncPointer, CurrentTime);
    if (XPending(owner) != 4 || XPending(other) != 0) goto done;
    XNextEvent(owner, &event);
    if (event.type != ButtonPress || event.xbutton.window != w || event.xbutton.button != Button1
	    || event.xbutton.time != t || event.xbutton.state != ShiftMask
	    || event.xbutton.x_root != previousX + 1) goto done;
    XNextEvent(owner, &event);
    if (event.type != MotionNotify || event.xmotion.time != t + 1
	    || event.xmotion.state != (ShiftMask | Button1Mask) || event.xmotion.x_root != previousX + 2) goto done;
    XNextEvent(owner, &event);
    if (event.type != ButtonRelease || event.xbutton.button != Button1 || event.xbutton.time != t + 2
	    || event.xbutton.state != (ShiftMask | Button1Mask) || event.xbutton.x_root != previousX + 3) goto done;
    XNextEvent(owner, &event);
    if (event.type != MotionNotify || event.xmotion.x_root != previousX + 5
	    || event.xmotion.y_root != previousY + 4) goto done;
    /* On close, the held event belongs to the subscriber on the surviving connection. */
    XGrabPointer(owner, w, False, mask, GrabModeSync, GrabModeAsync, None, None, CurrentTime);
    X11WasmQueuePointerEvent(MotionNotify, w, 0, 0, previousX, previousY, t + 8);
    XCloseDisplay(owner);
    owner = NULL;
    ok = XCheckTypedEvent(other, MotionNotify, &event) && event.xmotion.time == t + 8
	    && event.xmotion.display == other && event.xmotion.window == w;
done:
    if (owner) XCloseDisplay(owner);
    XCloseDisplay(other);
    return ok;
}

/* A second connection exercises ownership and lets us inspect the pending
 * input after the grabbing connection closes. */
EMSCRIPTEN_KEEPALIVE int
X11WasmTestGrabbedInputOrder(void)
{
    Display *owner = XOpenDisplay(NULL);
    Display *childClient = XOpenDisplay(NULL);
    Window root = DefaultRootWindow(owner);
    Window parent = XCreateSimpleWindow(childClient, root, 20, 20, 80, 80, 0, 0, 0);
    Window child = XCreateSimpleWindow(childClient, parent, 10, 10, 40, 40, 0, 0, 0);
    unsigned int key = XKeysymToKeycode(owner, XK_a);
    XEvent event;
    int result = 1;

    XMapWindow(childClient, parent);
    XMapWindow(childClient, child);
    XSetInputFocus(owner, parent, RevertToParent, CurrentTime);
    XWarpPointer(owner, None, child, 0, 0, 0, 0, 3, 4);
    XSelectInput(childClient, child, KeyPressMask | KeyReleaseMask | ButtonPressMask | ButtonReleaseMask);
    XGrabKey(owner, key, ShiftMask, parent, False, GrabModeAsync, GrabModeSync);
    XGrabKey(childClient, key, ShiftMask, child, False, GrabModeAsync, GrabModeSync);
    XSync(owner, True);
    XSync(childClient, True);
    Time t = x11wasm_eventTime + 5;
    (void)BrowserQueueKeyEventFields(KeyPress, child, key, XK_a, ShiftMask, 33, 34, t, 0);
    if (!XCheckTypedEvent(owner, KeyPress, &event) || event.xkey.window != parent
            || event.xkey.time != t || event.xkey.x != 13 || event.xkey.y != 14) goto done;
    XAllowEvents(childClient, ReplayKeyboard, CurrentTime);
    if (XPending(childClient)) goto done;
    XAllowEvents(owner, ReplayKeyboard, CurrentTime);
    if (!XCheckTypedEvent(childClient, KeyPress, &event) || event.xkey.window != child
            || event.xkey.display != childClient || event.xkey.keycode != key
            || event.xkey.state != ShiftMask || event.xkey.time != t
            || event.xkey.x != 3 || event.xkey.y != 4) goto done;
    (void)BrowserQueueKeyEventFields(KeyRelease, child, key, XK_a, ShiftMask, 33, 34, t + 1, 0);
    XAllowEvents(childClient, AsyncKeyboard, CurrentTime);
    if (!XCheckTypedEvent(childClient, KeyRelease, &event) || event.xkey.time != t + 1) goto done;

    result = 2;
    if (XGrabKeyboard(owner, child, False, GrabModeSync, GrabModeSync, CurrentTime) != GrabSuccess) goto done;
    XSync(owner, True);
    XSync(childClient, True);
    t = x11wasm_eventTime + 5;
    (void)BrowserQueueKeyEventFields(KeyPress, child, key, XK_a, 0, 33, 34, t, 0);
    (void)BrowserQueueCorePointerInput(ButtonPress, child, Button1, 0, 33, 34, t + 1);
    (void)BrowserQueueKeyEventFields(KeyRelease, child, key, XK_a, Button1Mask, 33, 34, t + 2, 0);
    (void)BrowserQueueCorePointerInput(ButtonRelease, child, Button1, Button1Mask, 33, 34, t + 3);
    XAllowEvents(childClient, AsyncBoth, CurrentTime);
    if (XPending(owner) || XPending(childClient)) goto done;
    XAllowEvents(owner, SyncBoth, CurrentTime);
    if (XPending(owner) != 1 || XPending(childClient)) goto done;
    XNextEvent(owner, &event);
    if (event.type != KeyPress || event.xkey.time != t) goto done;
    XCloseDisplay(owner);
    owner = NULL;
    if (XPending(childClient) != 3) goto done;
    XNextEvent(childClient, &event);
    if (event.type != ButtonPress || event.xbutton.time != t + 1) goto done;
    XNextEvent(childClient, &event);
    if (event.type != KeyRelease || event.xkey.time != t + 2 || event.xkey.state != Button1Mask) goto done;
    XNextEvent(childClient, &event);
    if (event.type == ButtonRelease && event.xbutton.time == t + 3) result = 0;
done:
    if (owner) XCloseDisplay(owner);
    XCloseDisplay(childClient);
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestCrossingEventHierarchy(void)
{
    Display *display;
    XEvent event;
    Window parent = None;
    Window child = None;
    Window mapTarget = None;
    int parentRootX = 0;
    int parentRootY = 0;
    int childRootX = 0;
    int childRootY = 0;
    int mapTargetRootX = 0;
    int mapTargetRootY = 0;
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    BrowserClearEventQueue();
    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 30, 30, 100,
	    80, 0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    child = XCreateWindow(display, parent, 5, 6, 30, 20, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen), 0,
	    NULL);
    if ((parent == None) || (child == None)
	    || (XSelectInput(display, parent,
		    EnterWindowMask | LeaveWindowMask) != Success)
	    || (XSelectInput(display, child,
		    EnterWindowMask | LeaveWindowMask) != Success)
	    || (XMapWindow(display, parent) != Success)
	    || (XMapWindow(display, child) != Success)) {
	result = 2;
	goto cleanup;
    }
    BrowserWindowRootOffset(parent, &parentRootX, &parentRootY);
    BrowserWindowRootOffset(child, &childRootX, &childRootY);

    BrowserUpdatePointerState(x11wasm_browserDisplay.rootWindow, 1, 1, 0);
    BrowserClearEventQueue();
    if (!BrowserQueuePointerCrossingEvents(0, childRootX + 1,
	    childRootY + 1, 2000)) {
	result = 3;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != EnterNotify)
	    || (event.xcrossing.window != parent)
	    || (event.xcrossing.detail != NotifyVirtual)
	    || (event.xcrossing.subwindow != child)
	    || (event.xcrossing.x_root != childRootX + 1)
	    || (event.xcrossing.y_root != childRootY + 1)) {
	result = 4;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != EnterNotify)
	    || (event.xcrossing.window != child)
	    || (event.xcrossing.detail != NotifyAncestor)
	    || (event.xcrossing.subwindow != None)
	    || (event.xcrossing.x != 1)
	    || (event.xcrossing.y != 1)) {
	result = 5;
	goto cleanup;
    }
    if (XEventsQueued(display, QueuedAlready) != 0) {
	result = 6;
	goto cleanup;
    }

    if (!BrowserQueuePointerCrossingEvents(0, 1, 1, 2001)) {
	result = 7;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != LeaveNotify)
	    || (event.xcrossing.window != child)
	    || (event.xcrossing.detail != NotifyAncestor)
	    || (event.xcrossing.subwindow != None)
	    || (event.xcrossing.x_root != 1)
	    || (event.xcrossing.y_root != 1)) {
	result = 8;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != LeaveNotify)
	    || (event.xcrossing.window != parent)
	    || (event.xcrossing.detail != NotifyVirtual)
	    || (event.xcrossing.subwindow != child)
	    || (event.xcrossing.x_root != 1)
	    || (event.xcrossing.y_root != 1)) {
	result = 9;
	goto cleanup;
    }
    if (XEventsQueued(display, QueuedAlready) != 0) {
	result = 10;
	goto cleanup;
    }

    BrowserUpdatePointerState(parent, parentRootX + 50, parentRootY + 50, 0);
    BrowserClearEventQueue();
    if (!BrowserQueuePointerCrossingEvents(0, childRootX + 2,
	    childRootY + 2, 2002)) {
	result = 11;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != LeaveNotify)
	    || (event.xcrossing.window != parent)
	    || (event.xcrossing.detail != NotifyInferior)
	    || (event.xcrossing.subwindow != None)) {
	result = 12;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != EnterNotify)
	    || (event.xcrossing.window != child)
	    || (event.xcrossing.detail != NotifyAncestor)
	    || (event.xcrossing.subwindow != None)
	    || (event.xcrossing.x != 2)
	    || (event.xcrossing.y != 2)) {
	result = 13;
	goto cleanup;
    }
    if (XEventsQueued(display, QueuedAlready) != 0) {
	result = 14;
	goto cleanup;
    }

    BrowserUpdatePointerState(x11wasm_browserDisplay.rootWindow, 0, 0, 0);
    BrowserClearEventQueue();
    if (XGrabPointer(display, child, True,
	    ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
	    GrabModeAsync, GrabModeAsync, None, None, CurrentTime)
	    != GrabSuccess) {
	result = 15;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL) || event.type != EnterNotify
	    || event.xcrossing.mode != NotifyGrab || event.xcrossing.window != parent
	    || event.xcrossing.detail != NotifyVirtual
	    || !BrowserPopEvent(&event, NULL) || event.type != EnterNotify
	    || event.xcrossing.mode != NotifyGrab || event.xcrossing.window != child
	    || event.xcrossing.detail != NotifyAncestor) {
	result = 32;
	goto cleanup;
    }
    if (!BrowserQueuePointerCrossingEvents(0, childRootX + 3,
	    childRootY + 3, 2003)) {
	result = 16;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != EnterNotify)
	    || (event.xcrossing.window != parent)
	    || (event.xcrossing.detail != NotifyVirtual)) {
	result = 17;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != EnterNotify)
	    || (event.xcrossing.window != child)
	    || (event.xcrossing.detail != NotifyAncestor)
	    || (event.xcrossing.x != 3)
	    || (event.xcrossing.y != 3)) {
	result = 18;
	goto cleanup;
    }
    if ((XEventsQueued(display, QueuedAlready) != 0)
	    || (XUngrabPointer(display, CurrentTime) != Success)) {
	result = 19;
	goto cleanup;
    }

    if (XSelectInput(display, child,
	    EnterWindowMask | LeaveWindowMask | PointerMotionMask)
	    != Success) {
	result = 20;
	goto cleanup;
    }
    BrowserUpdatePointerState(x11wasm_browserDisplay.rootWindow, 0, 0, 0);
    BrowserClearEventQueue();
    if (!X11WasmQueuePointerEvent(MotionNotify, x11wasm_browserDisplay.rootWindow, 0,
	    0, childRootX + 4, childRootY + 4, 2004)) {
	result = 21;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != EnterNotify)
	    || (event.xcrossing.window != parent)
	    || (event.xcrossing.detail != NotifyVirtual)) {
	result = 22;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != EnterNotify)
	    || (event.xcrossing.window != child)
	    || (event.xcrossing.detail != NotifyAncestor)
	    || (event.xcrossing.x != 4)
	    || (event.xcrossing.y != 4)) {
	result = 23;
	goto cleanup;
    }
    if (XPending(display) != 0
            || !X11WasmQueuePointerEvent(MotionNotify, x11wasm_browserDisplay.rootWindow,
                    0, 0, childRootX + 5, childRootY + 5, 2005)
            || !BrowserPopEvent(&event, NULL)
            || (event.type != MotionNotify)
            || (event.xmotion.window != child)
            || (event.xmotion.x != 5)
            || (event.xmotion.y != 5)) {
        result = 24;
	goto cleanup;
    }
    if (XEventsQueued(display, QueuedAlready) != 0) {
	result = 25;
	goto cleanup;
    }

    mapTarget = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 180, 30,
	    40, 30, 0, CopyFromParent, InputOutput,
	    DefaultVisual(display, screen), 0, NULL);
    if ((mapTarget == None)
	    || (XSelectInput(display, mapTarget, EnterWindowMask)
		    != Success)) {
	result = 26;
	goto cleanup;
    }
    BrowserWindowRootOffset(mapTarget, &mapTargetRootX, &mapTargetRootY);
    BrowserUpdatePointerState(x11wasm_browserDisplay.rootWindow, mapTargetRootX + 10,
	    mapTargetRootY + 12, 0);
    BrowserClearEventQueue();
    if (XMapWindow(display, mapTarget) != Success) {
	result = 27;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != EnterNotify)
	    || (event.xcrossing.window != mapTarget)
	    || (event.xcrossing.detail != NotifyAncestor)
	    || (event.xcrossing.x != 10)
	    || (event.xcrossing.y != 12)
	    || (event.xcrossing.x_root != mapTargetRootX + 10)
	    || (event.xcrossing.y_root != mapTargetRootY + 12)) {
	result = 28;
	goto cleanup;
    }
    if (XEventsQueued(display, QueuedAlready) != 0) {
	result = 29;
	goto cleanup;
    }
    result = 1;

cleanup:
    (void)XUngrabPointer(display, CurrentTime);
    BrowserClearEventQueue();
    BrowserUpdatePointerState(x11wasm_browserDisplay.rootWindow, 0, 0, 0);
    if (mapTarget != None) {
	(void)XDestroyWindow(display, mapTarget);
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

EMSCRIPTEN_KEEPALIVE int
X11WasmTestFocusEventHierarchy(void)
{
    Display *display;
    XEvent event;
    Window parentA = None;
    Window childA = None;
    Window parentB = None;
    Window childB = None;
    int result = 0;
    int screen;

#define EXPECT_FOCUS_EVENT(expectedType, expectedWindow, expectedDetail, code) \
    do { \
	if (!BrowserPopEvent(&event, NULL) \
		|| (event.type != (expectedType)) \
		|| (event.xfocus.window != (expectedWindow)) \
		|| (event.xfocus.detail != (expectedDetail)) \
		|| (event.xfocus.mode != NotifyNormal)) { \
	    result = (code); \
	    goto cleanup; \
	} \
    } while (0)

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    BrowserClearEventQueue();
    parentA = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 30, 30, 100,
	    80, 0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    childA = XCreateWindow(display, parentA, 5, 6, 30, 20, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen), 0,
	    NULL);
    parentB = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 180, 30, 100,
	    80, 0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    childB = XCreateWindow(display, parentB, 5, 6, 30, 20, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen), 0,
	    NULL);
    if ((parentA == None) || (childA == None) || (parentB == None)
	    || (childB == None)
	    || (XSelectInput(display, parentA, FocusChangeMask) != Success)
	    || (XSelectInput(display, childA, FocusChangeMask) != Success)
	    || (XSelectInput(display, parentB, FocusChangeMask) != Success)
	    || (XSelectInput(display, childB, FocusChangeMask) != Success)
	    || (XMapWindow(display, parentA) != Success)
	    || (XMapWindow(display, childA) != Success)
	    || (XMapWindow(display, parentB) != Success)
	    || (XMapWindow(display, childB) != Success)
	    || (XSetInputFocus(display, x11wasm_browserDisplay.rootWindow,
		    RevertToParent, CurrentTime) != Success)) {
	result = 2;
	goto cleanup;
    }

    BrowserClearEventQueue();
    if (XSetInputFocus(display, childA, RevertToParent, CurrentTime)
	    != Success) {
	result = 3;
	goto cleanup;
    }
    EXPECT_FOCUS_EVENT(FocusIn, parentA, NotifyVirtual, 4);
    EXPECT_FOCUS_EVENT(FocusIn, childA, NotifyAncestor, 5);
    if (XEventsQueued(display, QueuedAlready) != 0) {
	result = 6;
	goto cleanup;
    }

    if (XSetInputFocus(display, parentA, RevertToParent, CurrentTime)
	    != Success) {
	result = 7;
	goto cleanup;
    }
    EXPECT_FOCUS_EVENT(FocusOut, childA, NotifyAncestor, 8);
    EXPECT_FOCUS_EVENT(FocusIn, parentA, NotifyInferior, 9);
    if (XEventsQueued(display, QueuedAlready) != 0) {
	result = 10;
	goto cleanup;
    }

    if (XSetInputFocus(display, childA, RevertToParent, CurrentTime)
	    != Success) {
	result = 11;
	goto cleanup;
    }
    EXPECT_FOCUS_EVENT(FocusOut, parentA, NotifyInferior, 12);
    EXPECT_FOCUS_EVENT(FocusIn, childA, NotifyAncestor, 13);
    if (XEventsQueued(display, QueuedAlready) != 0) {
	result = 14;
	goto cleanup;
    }

    if (XSetInputFocus(display, childB, RevertToParent, CurrentTime)
	    != Success) {
	result = 15;
	goto cleanup;
    }
    EXPECT_FOCUS_EVENT(FocusOut, childA, NotifyNonlinear, 16);
    EXPECT_FOCUS_EVENT(FocusOut, parentA, NotifyNonlinearVirtual, 17);
    EXPECT_FOCUS_EVENT(FocusIn, parentB, NotifyNonlinearVirtual, 18);
    EXPECT_FOCUS_EVENT(FocusIn, childB, NotifyNonlinear, 19);
    if (XEventsQueued(display, QueuedAlready) != 0) {
	result = 20;
	goto cleanup;
    }
    result = 1;

#undef EXPECT_FOCUS_EVENT

cleanup:
    (void)XSetInputFocus(display, x11wasm_browserDisplay.rootWindow, RevertToParent,
	    CurrentTime);
    BrowserClearEventQueue();
    if (childB != None) {
	(void)XDestroyWindow(display, childB);
    }
    if (parentB != None) {
	(void)XDestroyWindow(display, parentB);
    }
    if (childA != None) {
	(void)XDestroyWindow(display, childA);
    }
    if (parentA != None) {
	(void)XDestroyWindow(display, parentA);
    }
    BrowserClearEventQueue();
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestFocusRevertOnUnviewable(void)
{
    Display *display;
    XEvent event;
    Window parent = None;
    Window child = None;
    Window secondChild = None;
    Window destroyedChild = None;
    Window returnedFocus = None;
    int returnedRevert = 0;
    int result = 0;
    int screen;

#define EXPECT_FOCUS_EVENT(expectedType, expectedWindow, expectedDetail, code) \
    do { \
	if (!BrowserPopEvent(&event, NULL) \
		|| (event.type != (expectedType)) \
		|| (event.xfocus.window != (expectedWindow)) \
		|| (event.xfocus.detail != (expectedDetail)) \
		|| (event.xfocus.mode != NotifyNormal)) { \
	    result = (code); \
	    goto cleanup; \
	} \
    } while (0)

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    BrowserClearEventQueue();
    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 40, 40, 100,
	    80, 0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    child = XCreateWindow(display, parent, 5, 6, 30, 20, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen), 0,
	    NULL);
    if ((parent == None) || (child == None)
	    || (XSelectInput(display, parent, FocusChangeMask) != Success)
	    || (XSelectInput(display, child, FocusChangeMask) != Success)
	    || (XMapWindow(display, parent) != Success)
	    || (XMapWindow(display, child) != Success)
	    || (XSetInputFocus(display, child, RevertToParent, CurrentTime)
		    != Success)) {
	result = 2;
	goto cleanup;
    }

    BrowserClearEventQueue();
    destroyedChild = child;
    if (XDestroyWindow(display, child) != Success) {
	result = 3;
	goto cleanup;
    }
    child = None;
    (void)XGetInputFocus(display, &returnedFocus, &returnedRevert);
    if ((returnedFocus != parent) || (returnedRevert != RevertToNone)) {
	result = 4;
	goto cleanup;
    }
    EXPECT_FOCUS_EVENT(FocusOut, destroyedChild, NotifyAncestor, 5);
    EXPECT_FOCUS_EVENT(FocusIn, parent, NotifyInferior, 6);

    secondChild = XCreateWindow(display, parent, 8, 9, 30, 20, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen), 0,
	    NULL);
    if ((secondChild == None)
	    || (XSelectInput(display, secondChild, FocusChangeMask) != Success)
	    || (XMapWindow(display, secondChild) != Success)
	    || (XSetInputFocus(display, secondChild, RevertToParent,
		    CurrentTime) != Success)) {
	result = 7;
	goto cleanup;
    }
    BrowserClearEventQueue();
    if (XUnmapWindow(display, parent) != Success) {
	result = 8;
	goto cleanup;
    }
    (void)XGetInputFocus(display, &returnedFocus, &returnedRevert);
    if ((returnedFocus != x11wasm_browserDisplay.rootWindow)
	    || (returnedRevert != RevertToNone)) {
	result = 9;
	goto cleanup;
    }
    result = 1;

#undef EXPECT_FOCUS_EVENT

cleanup:
    (void)XSetInputFocus(display, x11wasm_browserDisplay.rootWindow, RevertToParent,
	    CurrentTime);
    BrowserClearEventQueue();
    if (secondChild != None) {
	(void)XDestroyWindow(display, secondChild);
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

static int
BrowserTestQueryTreeOrder(
    Display *display,
    Window parent,
    const Window *expected,
    unsigned int expectedCount)
{
    Window rootReturn = None;
    Window parentReturn = None;
    Window *children = NULL;
    unsigned int childCount = 0;
    unsigned int i;
    int result = 0;

    if (!XQueryTree(display, parent, &rootReturn, &parentReturn, &children,
	    &childCount)) {
	goto cleanup;
    }
    if ((rootReturn != x11wasm_browserDisplay.rootWindow)
	    || (parentReturn != x11wasm_browserDisplay.rootWindow)
	    || (childCount != expectedCount)) {
	goto cleanup;
    }
    for (i = 0; i < expectedCount; i++) {
	if ((children == NULL) || (children[i] != expected[i])) {
	    goto cleanup;
	}
    }
    result = 1;

cleanup:
    if (children != NULL) {
	XFree(children);
    }
    return result;
}

static int
BrowserTestPopConfigureEvent(
    Window window,
    Window above)
{
    XEvent event;

    memset(&event, 0, sizeof(event));
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != ConfigureNotify)
	    || (event.xconfigure.event != window)
	    || (event.xconfigure.window != window)
	    || (event.xconfigure.above != above)) {
	return 0;
    }
    return 1;
}

static int
BrowserTestPopConfigureGeometryEvent(
    Window window,
    int x,
    int y,
    int width,
    int height,
    int borderWidth,
    Window above)
{
    XEvent event;

    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(window, StructureNotifyMask, &event)
	    || (event.type != ConfigureNotify)
	    || (event.xconfigure.event != window)
	    || (event.xconfigure.window != window)
	    || (event.xconfigure.x != x)
	    || (event.xconfigure.y != y)
	    || (event.xconfigure.width != width)
	    || (event.xconfigure.height != height)
	    || (event.xconfigure.border_width != borderWidth)
	    || (event.xconfigure.above != above)
	    || (event.xconfigure.override_redirect != False)) {
	return 0;
    }
    return 1;
}

static int
BrowserTestPopConfigureRequestEvent(
    Window parent,
    Window window,
    int x,
    int y,
    int width,
    int height,
    int borderWidth,
    Window above,
    int detail,
    unsigned long valueMask)
{
    XEvent event;

    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(parent, SubstructureRedirectMask, &event)
	    || (event.type != ConfigureRequest)
	    || (event.xconfigurerequest.parent != parent)
	    || (event.xconfigurerequest.window != window)
	    || (event.xconfigurerequest.x != x)
	    || (event.xconfigurerequest.y != y)
	    || (event.xconfigurerequest.width != width)
	    || (event.xconfigurerequest.height != height)
	    || (event.xconfigurerequest.border_width != borderWidth)
	    || (event.xconfigurerequest.above != above)
	    || (event.xconfigurerequest.detail != detail)
	    || (event.xconfigurerequest.value_mask != valueMask)) {
	return 0;
    }
    return 1;
}

static int
BrowserTestPopResizeRequestEvent(
    Window window,
    int width,
    int height)
{
    XEvent event;

    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(window, ResizeRedirectMask, &event)
	    || (event.type != ResizeRequest)
	    || (event.xresizerequest.window != window)
	    || (event.xresizerequest.width != width)
	    || (event.xresizerequest.height != height)) {
	return 0;
    }
    return 1;
}

static int
BrowserTestPopVisibilityEvent(
    Window window,
    int state)
{
    XEvent event;

    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(window, VisibilityChangeMask, &event)
	    || (event.type != VisibilityNotify)
	    || (event.xvisibility.window != window)
	    || (event.xvisibility.state != state)) {
	return 0;
    }
    return 1;
}

static int
BrowserTestWindowGeometryAttributes(
    Display *display,
    Window window,
    int x,
    int y,
    int width,
    int height,
    int borderWidth)
{
    XWindowAttributes attributes;

    memset(&attributes, 0, sizeof(attributes));
    if (!XGetWindowAttributes(display, window, &attributes)
	    || (attributes.x != x)
	    || (attributes.y != y)
	    || (attributes.width != width)
	    || (attributes.height != height)
	    || (attributes.border_width != borderWidth)) {
	return 0;
    }
    return 1;
}

static int
BrowserTestPopExposeEvent(
    Window window,
    int width,
    int height)
{
    XEvent event;

    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(window, ExposureMask, &event)
	    || (event.type != Expose)
	    || (event.xexpose.window != window)
	    || (event.xexpose.x != 0)
	    || (event.xexpose.y != 0)
	    || (event.xexpose.width != width)
	    || (event.xexpose.height != height)
	    || (event.xexpose.count != 0)) {
	return 0;
    }
    return 1;
}

static int
BrowserTestPopExposeGeometryEvent(
    Window window,
    int x,
    int y,
    int width,
    int height)
{
    XEvent event;

    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(window, ExposureMask, &event)
	    || (event.type != Expose)
	    || (event.xexpose.window != window)
	    || (event.xexpose.x != x)
	    || (event.xexpose.y != y)
	    || (event.xexpose.width != width)
	    || (event.xexpose.height != height)
	    || (event.xexpose.count != 0)) {
	return 0;
    }
    return 1;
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

static int
BrowserTestPopCirculateEvent(
    Window eventWindow,
    Window window,
    int place)
{
    XEvent event;

    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(eventWindow,
	    (eventWindow == window) ? StructureNotifyMask
	    : SubstructureNotifyMask, &event)
	    || (event.type != CirculateNotify)
	    || (event.xcirculate.event != eventWindow)
	    || (event.xcirculate.window != window)
	    || (event.xcirculate.place != place)) {
	return 0;
    }
    return 1;
}

static int
BrowserTestPopCirculateRequestEvent(
    Window parent,
    Window window,
    int place)
{
    XEvent event;

    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(parent, SubstructureRedirectMask, &event)
	    || (event.type != CirculateRequest)
	    || (event.xcirculaterequest.parent != parent)
	    || (event.xcirculaterequest.window != window)
	    || (event.xcirculaterequest.place != place)) {
	return 0;
    }
    return 1;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestConfigureStackingApis(void)
{
    Display *display;
    XSetWindowAttributes attributes;
    XWindowChanges changes;
    XEvent event;
    Window parent = None;
    Window bottom = None;
    Window middle = None;
    Window top = None;
    Window far = None;
    Window rootReturn = None;
    Window rootAfterReturn = None;
    Window expected[4];
    Window restack[3];
    int rootX = -1;
    int rootY = -1;
    int rootAfterX = -1;
    int rootAfterY = -1;
    unsigned int rootWidth = 0;
    unsigned int rootHeight = 0;
    unsigned int rootBorderWidth = 0;
    unsigned int rootDepth = 0;
    unsigned int rootAfterWidth = 0;
    unsigned int rootAfterHeight = 0;
    unsigned int rootAfterBorderWidth = 0;
    unsigned int rootAfterDepth = 0;
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    BrowserClearEventQueue();
    memset(&attributes, 0, sizeof(attributes));
    attributes.event_mask = StructureNotifyMask;
    memset(&changes, 0, sizeof(changes));
    if (!XGetGeometry(display, x11wasm_browserDisplay.rootWindow, &rootReturn,
	    &rootX, &rootY, &rootWidth, &rootHeight, &rootBorderWidth,
	    &rootDepth)) {
	goto cleanup;
    }
    changes.x = rootX + 11;
    changes.y = rootY + 13;
    changes.width = (int)rootWidth + 17;
    changes.height = (int)rootHeight + 19;
    changes.border_width = (int)rootBorderWidth + 3;
    if (XConfigureWindow(display, x11wasm_browserDisplay.rootWindow,
	    CWX | CWY | CWWidth | CWHeight | CWBorderWidth, &changes)
	    != Success) {
	goto cleanup;
    }
    if (!XGetGeometry(display, x11wasm_browserDisplay.rootWindow, &rootAfterReturn,
	    &rootAfterX, &rootAfterY, &rootAfterWidth, &rootAfterHeight,
	    &rootAfterBorderWidth, &rootAfterDepth)
	    || (rootAfterReturn != rootReturn)
	    || (rootAfterX != rootX) || (rootAfterY != rootY)
	    || (rootAfterWidth != rootWidth)
	    || (rootAfterHeight != rootHeight)
	    || (rootAfterBorderWidth != rootBorderWidth)
	    || (rootAfterDepth != rootDepth)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 100, 40, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen), 0, NULL);
    bottom = XCreateWindow(display, parent, 0, 0, 20, 20, 0, CopyFromParent,
	    InputOutput, DefaultVisual(display, screen), CWEventMask,
	    &attributes);
    middle = XCreateWindow(display, parent, 0, 0, 20, 20, 0, CopyFromParent,
	    InputOutput, DefaultVisual(display, screen), CWEventMask,
	    &attributes);
    top = XCreateWindow(display, parent, 0, 0, 20, 20, 0, CopyFromParent,
	    InputOutput, DefaultVisual(display, screen), CWEventMask,
	    &attributes);
    far = XCreateWindow(display, parent, 60, 0, 10, 10, 0, CopyFromParent,
	    InputOutput, DefaultVisual(display, screen), CWEventMask,
	    &attributes);
    if ((parent == None) || (bottom == None) || (middle == None)
	    || (top == None) || (far == None)
	    || (XMapWindow(display, parent) != Success)
	    || (XMapWindow(display, bottom) != Success)
	    || (XMapWindow(display, middle) != Success)
	    || (XMapWindow(display, top) != Success)
	    || (XMapWindow(display, far) != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    expected[0] = bottom;
    expected[1] = middle;
    expected[2] = top;
    expected[3] = far;
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }

    memset(&changes, 0, sizeof(changes));
    changes.sibling = far;
    changes.stack_mode = TopIf;
    if (XConfigureWindow(display, bottom, CWSibling | CWStackMode, &changes)
	    != Success) {
	goto cleanup;
    }
    if (XEventsQueued(display, QueuedAlready) != 0) {
	goto cleanup;
    }
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }

    changes.sibling = middle;
    changes.stack_mode = TopIf;
    if (XConfigureWindow(display, bottom, CWSibling | CWStackMode, &changes)
	    != Success) {
	goto cleanup;
    }
    if (!BrowserTestPopConfigureEvent(bottom, far)) {
	goto cleanup;
    }
    expected[0] = middle;
    expected[1] = top;
    expected[2] = far;
    expected[3] = bottom;
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }

    changes.sibling = middle;
    changes.stack_mode = BottomIf;
    if (XConfigureWindow(display, bottom, CWSibling | CWStackMode, &changes)
	    != Success) {
	goto cleanup;
    }
    if (!BrowserTestPopConfigureEvent(bottom, None)) {
	goto cleanup;
    }
    expected[0] = bottom;
    expected[1] = middle;
    expected[2] = top;
    expected[3] = far;
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }

    memset(&changes, 0, sizeof(changes));
    changes.stack_mode = Opposite;
    if (XConfigureWindow(display, far, CWStackMode, &changes) != Success) {
	goto cleanup;
    }
    if (XEventsQueued(display, QueuedAlready) != 0) {
	goto cleanup;
    }
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }

    if (XConfigureWindow(display, bottom, CWStackMode, &changes) != Success) {
	goto cleanup;
    }
    if (!BrowserTestPopConfigureEvent(bottom, far)) {
	goto cleanup;
    }
    expected[0] = middle;
    expected[1] = top;
    expected[2] = far;
    expected[3] = bottom;
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }

    if ((XLowerWindow(display, bottom) != Success)
	    || (XRaiseWindow(display, middle) != Success)) {
	goto cleanup;
    }
    if (!BrowserTestPopConfigureEvent(bottom, None)
	    || !BrowserTestPopConfigureEvent(middle, far)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    expected[0] = bottom;
    expected[1] = top;
    expected[2] = far;
    expected[3] = middle;
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }

    if (XSelectInput(display, parent, SubstructureNotifyMask) != Success) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    if (XCirculateSubwindowsUp(display, parent) != Success) {
	goto cleanup;
    }
    if (!BrowserTestPopCirculateEvent(bottom, bottom, PlaceOnTop)
	    || !BrowserTestPopCirculateEvent(parent, bottom, PlaceOnTop)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    expected[0] = top;
    expected[1] = far;
    expected[2] = middle;
    expected[3] = bottom;
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }

    if (XCirculateSubwindowsDown(display, parent) != Success) {
	goto cleanup;
    }
    if (!BrowserTestPopCirculateEvent(bottom, bottom, PlaceOnBottom)
	    || !BrowserTestPopCirculateEvent(parent, bottom, PlaceOnBottom)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    expected[0] = bottom;
    expected[1] = top;
    expected[2] = far;
    expected[3] = middle;
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }

    if (XCirculateSubwindows(display, parent, RaiseLowest) != Success) {
	goto cleanup;
    }
    if (!BrowserTestPopCirculateEvent(bottom, bottom, PlaceOnTop)
	    || !BrowserTestPopCirculateEvent(parent, bottom, PlaceOnTop)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    expected[0] = top;
    expected[1] = far;
    expected[2] = middle;
    expected[3] = bottom;
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }

    if (XSelectInput(display, parent, NoEventMask) != Success) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    restack[0] = middle;
    restack[1] = top;
    restack[2] = far;
    if (XRestackWindows(display, restack, 3) != Success) {
	goto cleanup;
    }
    if (!BrowserTestPopConfigureEvent(top, far)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    expected[0] = far;
    expected[1] = top;
    expected[2] = middle;
    expected[3] = bottom;
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    restack[0] = bottom;
    if (XRestackWindows(display, restack, 1) != Success) {
	goto cleanup;
    }
    if (XEventsQueued(display, QueuedAlready) != 0) {
	goto cleanup;
    }
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }

    memset(&changes, 0, sizeof(changes));
    changes.x = 5;
    changes.y = 7;
    changes.width = 21;
    changes.height = 13;
    changes.border_width = 2;
    if (XConfigureWindow(display, top,
	    CWX | CWY | CWWidth | CWHeight | CWBorderWidth, &changes)
	    != Success) {
	goto cleanup;
    }
    if (!BrowserTestPopConfigureGeometryEvent(top, 5, 7, 21, 13, 2, far)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    if (!BrowserTestWindowGeometryAttributes(display, top, 5, 7, 21, 13,
	    2)) {
	goto cleanup;
    }

    if (XMoveWindow(display, top, 9, 11) != Success
	    || !BrowserTestPopConfigureGeometryEvent(top, 9, 11, 21, 13, 2,
		    far)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    if (!BrowserTestWindowGeometryAttributes(display, top, 9, 11, 21, 13,
	    2)) {
	goto cleanup;
    }

    if (XSetWindowBorderWidth(display, top, 4) != Success
	    || !BrowserTestPopConfigureGeometryEvent(top, 9, 11, 21, 13, 4,
		    far)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    if (!BrowserTestWindowGeometryAttributes(display, top, 9, 11, 21, 13,
	    4)) {
	goto cleanup;
    }

    if (XSelectInput(display, top, StructureNotifyMask | ExposureMask)
	    != Success) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    if (XMoveResizeWindow(display, top, 13, 17, 29, 31) != Success
	    || !BrowserTestPopConfigureGeometryEvent(top, 13, 17, 29, 31, 4,
		    far)
	    || !BrowserTestPopExposeEvent(top, 29, 31)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    if (!BrowserTestWindowGeometryAttributes(display, top, 13, 17, 29, 31,
	    4)) {
	goto cleanup;
    }

    if (XResizeWindow(display, top, 33, 35) != Success
	    || !BrowserTestPopConfigureGeometryEvent(top, 13, 17, 33, 35, 4,
		    far)
	    || !BrowserTestPopExposeEvent(top, 33, 35)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    if (!BrowserTestWindowGeometryAttributes(display, top, 13, 17, 33, 35,
	    4)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    BrowserClearEventQueue();
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
    }
    return result;
}

static int
BrowserTestPointerSubwindow(
    int type,
    int x,
    int y,
    Window target,
    Window child)
{
    XEvent event;
    int localX, localY;

    if (type == MotionNotify) {
        /* Start inside the same source window, after any crossing. */
        XWarpPointer(&x11wasm_browserDisplay.display, None,
                x11wasm_browserDisplay.rootWindow, 0, 0, 0, 0, x - 1, y);
    }
    BrowserClearEventQueue();
    BrowserWindowCoordinatesFromRoot(target, x, y, &localX, &localY);
    return X11WasmQueuePointerEvent(type, 0, type == MotionNotify ? 0 : 1,
	    type == ButtonRelease ? Button1Mask : 0, x, y, 1)
	    && XCheckTypedWindowEvent(&x11wasm_browserDisplay.display, target, type, &event)
	    && (event.xmotion.subwindow == child)
	    && (event.xmotion.x == localX) && (event.xmotion.y == localY)
	    && (event.xmotion.x_root == x) && (event.xmotion.y_root == y);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestPointerEventSubwindows(void)
{
    Display *display = X11WasmGetDisplay(NULL);
    Window root = DefaultRootWindow(display);
    Window parent = XCreateSimpleWindow(display, root, 10, 20, 40, 30, 0, 0, 0);
    Window child = XCreateSimpleWindow(display, parent, 5, 7, 20, 15, 0, 0, 0);
    Window grandchild = XCreateSimpleWindow(display, child, 1, 1, 5, 5, 0, 0, 0);
    Window front = None;
    int result = 0;

    XMapWindow(display, parent);
    XMapWindow(display, child);
    XMapWindow(display, grandchild);
    XSelectInput(display, parent,
	    PointerMotionMask | ButtonPressMask | ButtonReleaseMask);
    result = 10;
    if (!BrowserTestPointerSubwindow(MotionNotify, 17, 30, parent, child)
	    || !BrowserTestPointerSubwindow(ButtonPress, 17, 30, parent, child)
	    || !BrowserTestPointerSubwindow(ButtonRelease, 17, 30, parent, child)) {
	goto cleanup;
    }
    XSelectInput(display, grandchild, PointerMotionMask);
    result = 11;
    if (!BrowserTestPointerSubwindow(MotionNotify, 17, 30, grandchild, None)) {
	goto cleanup;
    }
    XSelectInput(display, grandchild, NoEventMask);
    front = XCreateSimpleWindow(display, parent, 5, 7, 10, 10, 0, 0, 0);
    XMapWindow(display, front);
    result = 12;
    if (!BrowserTestPointerSubwindow(MotionNotify, 17, 30, parent, front)) {
	goto cleanup;
    }
    XUnmapWindow(display, front);
    result = 13;
    if (!BrowserTestPointerSubwindow(MotionNotify, 17, 30, parent, child)) {
	goto cleanup;
    }
    result = 14;
    if ((XGrabPointer(display, root, False, PointerMotionMask, GrabModeAsync,
	    GrabModeAsync, None, None, CurrentTime) != GrabSuccess)
	    || !BrowserTestPointerSubwindow(MotionNotify, 17, 30, root, parent)
	    || !BrowserTestPointerSubwindow(MotionNotify, 2, 2, root, None)) {
	goto cleanup;
    }
    XUngrabPointer(display, CurrentTime);
    result = 15;
    if ((XGrabPointer(display, parent, True, PointerMotionMask, GrabModeAsync,
	    GrabModeAsync, None, None, CurrentTime) != GrabSuccess)
	    || !BrowserTestPointerSubwindow(MotionNotify, 17, 30, parent, child)
	    || !BrowserTestPointerSubwindow(MotionNotify, 2, 2, root, None)) {
	goto cleanup;
    }
    XUngrabPointer(display, CurrentTime);
    result = 16;
    if ((XGrabPointer(display, parent, False, PointerMotionMask, GrabModeAsync,
	    GrabModeAsync, None, None, CurrentTime) != GrabSuccess)
	    || !BrowserTestPointerSubwindow(MotionNotify, 2, 2, parent, None)) {
	goto cleanup;
    }
    result = 1;
cleanup:
    XUngrabPointer(display, CurrentTime);
    XDestroyWindow(display, parent);
    BrowserClearEventQueue();
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestQueryPointerApis(void)
{
    Display *display;
    Window parent = None;
    Window child = None;
    Window grandchild = None;
    Window rootReturn = None;
    Window childReturn = None;
    int rootX = -1;
    int rootY = -1;
    int winX = -1;
    int winY = -1;
    unsigned int mask = 0;
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 10, 20, 40,
	    30, 0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    child = XCreateWindow(display, parent, 5, 7, 20, 15, 0, CopyFromParent,
	    InputOutput, DefaultVisual(display, screen), 0, NULL);
    grandchild = XCreateWindow(display, child, 1, 1, 5, 5, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen), 0,
	    NULL);
    if ((parent == None) || (child == None) || (grandchild == None)
	    || (XMapWindow(display, parent) != Success)
	    || (XMapWindow(display, child) != Success)
	    || (XMapWindow(display, grandchild) != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    /* Translate across multiple ancestors in both directions. */
    if (!XTranslateCoordinates(display, child, RootWindow(display, screen), 2, 3,
            &winX, &winY, &childReturn) || winX != 17 || winY != 30 || childReturn != parent ||
            !XTranslateCoordinates(display, RootWindow(display, screen), child, 1, 2,
            &winX, &winY, &childReturn) || winX != -14 || winY != -25 || childReturn != None) {
        goto cleanup;
    }
    BrowserUpdatePointerState(grandchild, 17, 30, Button1Mask | ShiftMask);

    if (!XQueryPointer(display, x11wasm_browserDisplay.rootWindow, &rootReturn,
	    &childReturn, &rootX, &rootY, &winX, &winY, &mask)
	    || (rootReturn != x11wasm_browserDisplay.rootWindow)
	    || (childReturn != parent)
	    || (rootX != 17) || (rootY != 30)
	    || (winX != 17) || (winY != 30)
	    || (mask != (Button1Mask | ShiftMask))) {
	goto cleanup;
    }

    rootReturn = childReturn = None;
    rootX = rootY = winX = winY = -1;
    mask = 0;
    if (!XQueryPointer(display, parent, &rootReturn, &childReturn, &rootX,
	    &rootY, &winX, &winY, &mask)
	    || (rootReturn != x11wasm_browserDisplay.rootWindow)
	    || (childReturn != child)
	    || (rootX != 17) || (rootY != 30)
	    || (winX != 7) || (winY != 10)
	    || (mask != (Button1Mask | ShiftMask))) {
	goto cleanup;
    }

    rootReturn = childReturn = None;
    rootX = rootY = winX = winY = -1;
    mask = 0;
    if (!XQueryPointer(display, child, &rootReturn, &childReturn, &rootX,
	    &rootY, &winX, &winY, &mask)
	    || (rootReturn != x11wasm_browserDisplay.rootWindow)
	    || (childReturn != grandchild)
	    || (rootX != 17) || (rootY != 30)
	    || (winX != 2) || (winY != 3)
	    || (mask != (Button1Mask | ShiftMask))) {
	goto cleanup;
    }

    rootReturn = childReturn = None;
    rootX = rootY = winX = winY = -1;
    mask = 0;
    if (!XQueryPointer(display, grandchild, &rootReturn, &childReturn,
	    &rootX, &rootY, &winX, &winY, &mask)
	    || (rootReturn != x11wasm_browserDisplay.rootWindow)
	    || (childReturn != None)
	    || (rootX != 17) || (rootY != 30)
	    || (winX != 1) || (winY != 2)
	    || (mask != (Button1Mask | ShiftMask))) {
	goto cleanup;
    }

    if (XWarpPointer(display, child, parent, 0, 0, 1, 1, 11, 12)
	    != Success) {
	goto cleanup;
    }
    rootReturn = childReturn = None;
    rootX = rootY = winX = winY = -1;
    mask = 0;
    if (!XQueryPointer(display, x11wasm_browserDisplay.rootWindow, &rootReturn,
	    &childReturn, &rootX, &rootY, &winX, &winY, &mask)
	    || (rootReturn != x11wasm_browserDisplay.rootWindow)
	    || (childReturn != parent)
	    || (rootX != 17) || (rootY != 30)
	    || (winX != 17) || (winY != 30)
	    || (mask != (Button1Mask | ShiftMask))) {
	goto cleanup;
    }

    if (XWarpPointer(display, child, grandchild, 2, 3, 1, 1, 2, 1)
	    != Success) {
	goto cleanup;
    }
    rootReturn = childReturn = None;
    rootX = rootY = winX = winY = -1;
    mask = 0;
    if (!XQueryPointer(display, grandchild, &rootReturn, &childReturn,
	    &rootX, &rootY, &winX, &winY, &mask)
	    || (rootReturn != x11wasm_browserDisplay.rootWindow)
	    || (childReturn != None)
	    || (rootX != 18) || (rootY != 29)
	    || (winX != 2) || (winY != 1)
	    || (mask != (Button1Mask | ShiftMask))) {
	goto cleanup;
    }
    result = 1;

cleanup:
    BrowserClearEventQueue();
    BrowserUpdatePointerState(x11wasm_browserDisplay.rootWindow, 0, 0, 0);
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestSubstructureNotifyApis(void)
{
    Display *display;
    XSetWindowAttributes attributes;
    XWindowChanges changes;
    XEvent event;
    Window parent = None;
    Window child = None;
    Window destroyedChild = None;
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);

    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 80, 60, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen), 0, NULL);
    if ((parent == None)
	    || (XSelectInput(display, parent, SubstructureNotifyMask)
		    != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    child = XCreateWindow(display, parent, 1, 2, 12, 10, 0, CopyFromParent,
	    InputOutput, DefaultVisual(display, screen), 0, NULL);
    if (child == None) {
	goto cleanup;
    }
    if (!BrowserPopMatchingEvent(parent, SubstructureNotifyMask, &event)
	    || (event.type != CreateNotify)
	    || (event.xcreatewindow.parent != parent)
	    || (event.xcreatewindow.window != child)
	    || (event.xcreatewindow.x != 1)
	    || (event.xcreatewindow.y != 2)
	    || (event.xcreatewindow.width != 12)
	    || (event.xcreatewindow.height != 10)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    if (XSelectInput(display, child, StructureNotifyMask) != Success) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    if (XMapWindow(display, child) != Success) {
	goto cleanup;
    }
    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(child, StructureNotifyMask, &event)
	    || (event.type != MapNotify)
	    || (event.xmap.event != child)
	    || (event.xmap.window != child)) {
	goto cleanup;
    }
    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(parent, SubstructureNotifyMask, &event)
	    || (event.type != MapNotify)
	    || (event.xmap.event != parent)
	    || (event.xmap.window != child)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    memset(&changes, 0, sizeof(changes));
    changes.x = 3;
    changes.y = 4;
    changes.width = 20;
    changes.height = 16;
    if (XConfigureWindow(display, child, CWX | CWY | CWWidth | CWHeight,
	    &changes) != Success) {
	goto cleanup;
    }
    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(child, StructureNotifyMask, &event)
	    || (event.type != ConfigureNotify)
	    || (event.xconfigure.event != child)
	    || (event.xconfigure.window != child)
	    || (event.xconfigure.x != 3)
	    || (event.xconfigure.y != 4)
	    || (event.xconfigure.width != 20)
	    || (event.xconfigure.height != 16)) {
	goto cleanup;
    }
    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(parent, SubstructureNotifyMask, &event)
	    || (event.type != ConfigureNotify)
	    || (event.xconfigure.event != parent)
	    || (event.xconfigure.window != child)
	    || (event.xconfigure.x != 3)
	    || (event.xconfigure.y != 4)
	    || (event.xconfigure.width != 20)
	    || (event.xconfigure.height != 16)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    if (XUnmapWindow(display, child) != Success) {
	goto cleanup;
    }
    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(child, StructureNotifyMask, &event)
	    || (event.type != UnmapNotify)
	    || (event.xunmap.event != child)
	    || (event.xunmap.window != child)
	    || (event.xunmap.from_configure != False)) {
	goto cleanup;
    }
    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(parent, SubstructureNotifyMask, &event)
	    || (event.type != UnmapNotify)
	    || (event.xunmap.event != parent)
	    || (event.xunmap.window != child)
	    || (event.xunmap.from_configure != False)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    destroyedChild = child;
    if (XDestroyWindow(display, child) != Success) {
	goto cleanup;
    }
    child = None;
    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(destroyedChild, StructureNotifyMask, &event)
	    || (event.type != DestroyNotify)
	    || (event.xdestroywindow.event != destroyedChild)
	    || (event.xdestroywindow.window != destroyedChild)) {
	goto cleanup;
    }
    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(parent, SubstructureNotifyMask, &event)
	    || (event.type != DestroyNotify)
	    || (event.xdestroywindow.event != parent)
	    || (event.xdestroywindow.window != destroyedChild)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    child = XCreateWindow(display, parent, 7, 8, 9, 10, 0, CopyFromParent,
	    InputOutput, DefaultVisual(display, screen), 0, NULL);
    if ((child == None)
	    || (XSelectInput(display, child, StructureNotifyMask)
		    != Success)
	    || (XMapWindow(display, child) != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    destroyedChild = child;
    if (XDestroyWindow(display, child) != Success) {
	goto cleanup;
    }
    child = None;
    if ((XEventsQueued(display, QueuedAlready) != 4)
	    || (XNextEvent(display, &event) != Success)
	    || (event.type != UnmapNotify)
	    || (event.xunmap.event != destroyedChild)
	    || (event.xunmap.window != destroyedChild)
	    || (event.xunmap.from_configure != False)
	    || (XNextEvent(display, &event) != Success)
	    || (event.type != UnmapNotify)
	    || (event.xunmap.event != parent)
	    || (event.xunmap.window != destroyedChild)
	    || (event.xunmap.from_configure != False)
	    || (XNextEvent(display, &event) != Success)
	    || (event.type != DestroyNotify)
	    || (event.xdestroywindow.event != destroyedChild)
	    || (event.xdestroywindow.window != destroyedChild)
	    || (XNextEvent(display, &event) != Success)
	    || (event.type != DestroyNotify)
	    || (event.xdestroywindow.event != parent)
	    || (event.xdestroywindow.window != destroyedChild)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    child = XCreateWindow(display, parent, 7, 8, 9, 10, 0, CopyFromParent,
	    InputOutput, DefaultVisual(display, screen), 0, NULL);
    if ((child == None)
	    || (XSelectInput(display, child, StructureNotifyMask)
		    != Success)
	    || (XMapWindow(display, child) != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    destroyedChild = child;
    if (XDestroySubwindows(display, parent) != Success) {
	goto cleanup;
    }
    child = None;
    if ((XEventsQueued(display, QueuedAlready) != 4)
	    || (XNextEvent(display, &event) != Success)
	    || (event.type != UnmapNotify)
	    || (event.xunmap.event != destroyedChild)
	    || (event.xunmap.window != destroyedChild)
	    || (event.xunmap.from_configure != False)
	    || (XNextEvent(display, &event) != Success)
	    || (event.type != UnmapNotify)
	    || (event.xunmap.event != parent)
	    || (event.xunmap.window != destroyedChild)
	    || (event.xunmap.from_configure != False)
	    || (XNextEvent(display, &event) != Success)
	    || (event.type != DestroyNotify)
	    || (event.xdestroywindow.event != destroyedChild)
	    || (event.xdestroywindow.window != destroyedChild)
	    || (XNextEvent(display, &event) != Success)
	    || (event.type != DestroyNotify)
	    || (event.xdestroywindow.event != parent)
	    || (event.xdestroywindow.window != destroyedChild)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !BrowserTestQueryTreeOrder(display, parent, NULL, 0)) {
	goto cleanup;
    }

    memset(&attributes, 0, sizeof(attributes));
    attributes.event_mask = NoEventMask;
    if (XChangeWindowAttributes(display, parent, CWEventMask, &attributes)
	    != Success) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    child = XCreateWindow(display, parent, 5, 6, 8, 7, 0, CopyFromParent,
	    InputOutput, DefaultVisual(display, screen), 0, NULL);
    if ((child == None)
	    || BrowserPopMatchingEvent(parent, SubstructureNotifyMask, &event)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    result = 1;

cleanup:
    BrowserClearEventQueue();
    if (child != None) {
	(void)XDestroyWindow(display, child);
    }
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestMapViewableExposeApis(void)
{
    Display *display;
    XSetWindowAttributes attributes;
    XWindowAttributes windowAttributes;
    XEvent event;
    Window parent = None;
    Window child = None;
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    memset(&attributes, 0, sizeof(attributes));
    attributes.event_mask = ExposureMask;
    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 32, 24,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    CWEventMask, &attributes);
    child = (parent != None) ? XCreateWindow(display, parent, 2, 3, 11, 7,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    CWEventMask, &attributes) : None;
    if ((parent == None) || (child == None)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    memset(&windowAttributes, 0, sizeof(windowAttributes));
    if ((XMapWindow(display, child) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !XGetWindowAttributes(display, child, &windowAttributes)
	    || (windowAttributes.map_state != IsUnviewable)) {
	goto cleanup;
    }
    if ((XMapWindow(display, parent) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 2)) {
	goto cleanup;
    }
    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(parent, ExposureMask, &event)
	    || (event.type != Expose)
	    || (event.xexpose.window != parent)
	    || (event.xexpose.x != 0)
	    || (event.xexpose.y != 0)
	    || (event.xexpose.width != 32)
	    || (event.xexpose.height != 24)
	    || (event.xexpose.count != 0)) {
	goto cleanup;
    }
    memset(&event, 0, sizeof(event));
    memset(&windowAttributes, 0, sizeof(windowAttributes));
    if (!BrowserPopMatchingEvent(child, ExposureMask, &event)
	    || (event.type != Expose)
	    || (event.xexpose.window != child)
	    || (event.xexpose.x != 0)
	    || (event.xexpose.y != 0)
	    || (event.xexpose.width != 11)
	    || (event.xexpose.height != 7)
	    || (event.xexpose.count != 0)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !XGetWindowAttributes(display, child, &windowAttributes)
	    || (windowAttributes.map_state != IsViewable)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    BrowserClearEventQueue();
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestResizeRequestRedirectApis(void)
{
    Display *requester = XOpenDisplay(NULL);
    Display *display;
    if (!requester) return 0;
    XWindowChanges changes;
    Window parent = None;
    Window target = None;
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);

    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 100, 80,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    target = (parent != None) ? XCreateWindow(display, parent, 3, 4, 20, 21,
	    1, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL) : None;
    if ((parent == None) || (target == None)
	    || (XSelectInput(display, target,
		    ResizeRedirectMask | StructureNotifyMask)
		    != Success)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XResizeWindow(requester, target, 25, 27) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopResizeRequestEvent(target, 25, 27)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !BrowserTestWindowGeometryAttributes(display, target, 3, 4,
		    20, 21, 1)) {
	goto cleanup;
    }

    if (XSelectInput(display, target, ResizeRedirectMask) != Success) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    if ((XMoveResizeWindow(requester, target, 8, 9, 30, 31) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopResizeRequestEvent(target, 30, 31)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !BrowserTestWindowGeometryAttributes(display, target, 8, 9,
		    20, 21, 1)) {
	goto cleanup;
    }

    memset(&changes, 0, sizeof(changes));
    changes.width = 32;
    changes.border_width = 3;
    BrowserClearEventQueue();
    if ((XConfigureWindow(requester, target, CWWidth | CWBorderWidth,
	    &changes) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopResizeRequestEvent(target, 32, 21)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !BrowserTestWindowGeometryAttributes(display, target, 8, 9,
		    20, 21, 3)) {
	goto cleanup;
    }

    if (XSelectInput(display, parent, SubstructureRedirectMask) != Success) {
	goto cleanup;
    }
    memset(&changes, 0, sizeof(changes));
    changes.x = 11;
    changes.width = 40;
    changes.height = 41;
    BrowserClearEventQueue();
    if ((XConfigureWindow(requester, target, CWX | CWWidth | CWHeight,
	    &changes) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopConfigureRequestEvent(parent, target, 11, 9,
		    40, 41, 3, None, Above, CWX | CWWidth | CWHeight)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !BrowserTestWindowGeometryAttributes(display, target, 8, 9,
		    20, 21, 3)) {
	goto cleanup;
    }

    if (XSelectInput(display, parent, NoEventMask) != Success) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    if ((XMoveWindow(requester, target, 12, 13) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !BrowserTestWindowGeometryAttributes(display, target, 12, 13,
		    20, 21, 3)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    XCloseDisplay(requester);
    BrowserClearEventQueue();
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestVisibilityObscuredApis(void)
{
    Display *display;
    Window parent = None;
    Window bottom = None;
    Window cover = None;
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);

    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 120, 90,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    bottom = (parent != None) ? XCreateWindow(display, parent, 0, 0, 40, 40,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL) : None;
    cover = (parent != None) ? XCreateWindow(display, parent, 10, 10, 20, 20,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL) : None;
    if ((parent == None) || (bottom == None) || (cover == None)
	    || (XMapWindow(display, parent) != Success)
	    || (XSelectInput(display, bottom, VisibilityChangeMask)
		    != Success)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XMapWindow(display, bottom) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopVisibilityEvent(bottom, VisibilityUnobscured)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XMapWindow(display, cover) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopVisibilityEvent(bottom,
		    VisibilityPartiallyObscured)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XMoveResizeWindow(display, cover, 0, 0, 40, 40) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopVisibilityEvent(bottom, VisibilityFullyObscured)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XMoveResizeWindow(display, cover, 0, 0, 40, 40) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XLowerWindow(display, cover) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopVisibilityEvent(bottom, VisibilityUnobscured)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XRaiseWindow(display, cover) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopVisibilityEvent(bottom, VisibilityFullyObscured)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XUnmapWindow(display, cover) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopVisibilityEvent(bottom, VisibilityUnobscured)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    BrowserClearEventQueue();
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestExposeNewlyVisibleApis(void)
{
    Display *display;
    XSetWindowAttributes exposureAttributes;
    Window parent = None;
    Window bottom = None;
    Window cover = None;
    Window parentCover = None;
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    memset(&exposureAttributes, 0, sizeof(exposureAttributes));
    exposureAttributes.event_mask = ExposureMask;

    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 120, 90,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    CWEventMask, &exposureAttributes);
    bottom = (parent != None) ? XCreateWindow(display, parent, 0, 0, 40, 40,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    CWEventMask, &exposureAttributes) : None;
    cover = (parent != None) ? XCreateWindow(display, parent, 10, 10, 20, 20,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL) : None;
    parentCover = (parent != None) ? XCreateWindow(display, parent, 80, 10,
	    20, 20, 0, CopyFromParent, InputOutput,
	    DefaultVisual(display, screen), 0, NULL) : None;
    if ((parent == None) || (bottom == None) || (cover == None)
	    || (parentCover == None)
	    || (XMapWindow(display, parent) != Success)
	    || (XMapWindow(display, bottom) != Success)
	    || (XMapWindow(display, cover) != Success)
	    || (XMapWindow(display, parentCover) != Success)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XUnmapWindow(display, cover) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopExposeGeometryEvent(bottom, 10, 10, 20, 20)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    if (XMapWindow(display, cover) != Success) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    if ((XLowerWindow(display, cover) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopExposeGeometryEvent(bottom, 10, 10, 20, 20)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    if (XRaiseWindow(display, cover) != Success) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    if ((XMoveWindow(display, cover, 50, 50) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopExposeGeometryEvent(bottom, 10, 10, 20, 20)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XUnmapWindow(display, parentCover) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopExposeGeometryEvent(parent, 80, 10, 20, 20)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    BrowserClearEventQueue();
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestCirculateRequestRedirectApis(void)
{
    Display *requester = XOpenDisplay(NULL);
    Display *display;
    if (!requester) return 0;
    Window parent = None;
    Window bottom = None;
    Window middle = None;
    Window top = None;
    Window expected[3];
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);

    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 80, 60,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    bottom = (parent != None) ? XCreateWindow(display, parent, 0, 0, 30, 30,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL) : None;
    middle = (parent != None) ? XCreateWindow(display, parent, 5, 5, 30, 30,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL) : None;
    top = (parent != None) ? XCreateWindow(display, parent, 10, 10, 30, 30,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL) : None;
    if ((parent == None) || (bottom == None) || (middle == None)
	    || (top == None)
	    || (XMapWindow(requester, parent) != Success)
	    || (XMapWindow(requester, bottom) != Success)
	    || (XMapWindow(requester, middle) != Success)
	    || (XMapWindow(requester, top) != Success)
	    || (XSelectInput(display, parent, SubstructureRedirectMask)
		    != Success)) {
	goto cleanup;
    }
    expected[0] = bottom;
    expected[1] = middle;
    expected[2] = top;
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 3)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XCirculateSubwindowsUp(requester, parent) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopCirculateRequestEvent(parent, bottom,
		    PlaceOnTop)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !BrowserTestQueryTreeOrder(display, parent, expected, 3)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XCirculateSubwindowsDown(requester, parent) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopCirculateRequestEvent(parent, top,
		    PlaceOnBottom)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !BrowserTestQueryTreeOrder(display, parent, expected, 3)) {
	goto cleanup;
    }

    if (XSelectInput(display, parent, NoEventMask) != Success) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    if ((XCirculateSubwindowsUp(requester, parent) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    expected[0] = middle;
    expected[1] = top;
    expected[2] = bottom;
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 3)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    XCloseDisplay(requester);
    BrowserClearEventQueue();
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestConfigureRequestRedirectApis(void)
{
    Display *requester = XOpenDisplay(NULL);
    Display *display;
    if (!requester) return 0;
    XSetWindowAttributes attributes;
    XWindowChanges changes;
    XEvent event;
    Window parent = None;
    Window bottom = None;
    Window target = None;
    Window top = None;
    Window overrideChild = None;
    Window expected[4];
    unsigned int allMask = CWX | CWY | CWWidth | CWHeight | CWBorderWidth
	    | CWSibling | CWStackMode;
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);

    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 100, 80,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    bottom = (parent != None) ? XCreateWindow(display, parent, 1, 2, 20, 21,
	    1, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL) : None;
    target = (parent != None) ? XCreateWindow(display, parent, 10, 11, 22,
	    23, 1, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL) : None;
    top = (parent != None) ? XCreateWindow(display, parent, 30, 31, 24, 25,
	    1, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL) : None;
    if ((parent == None) || (bottom == None) || (target == None)
	    || (top == None)
	    || (XSelectInput(display, parent, SubstructureRedirectMask)
		    != Success)
	    || (XSelectInput(display, target, StructureNotifyMask)
		    != Success)) {
	goto cleanup;
    }
    expected[0] = bottom;
    expected[1] = target;
    expected[2] = top;
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 3)) {
	goto cleanup;
    }

    memset(&changes, 0, sizeof(changes));
    changes.x = 41;
    changes.y = 43;
    changes.width = 45;
    changes.height = 47;
    changes.border_width = 3;
    changes.sibling = bottom;
    changes.stack_mode = Below;
    BrowserClearEventQueue();
    if ((XConfigureWindow(requester, target, allMask, &changes) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopConfigureRequestEvent(parent, target, 41, 43,
		    45, 47, 3, bottom, Below, allMask)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !BrowserTestWindowGeometryAttributes(display, target, 10, 11,
		    22, 23, 1)
	    || !BrowserTestQueryTreeOrder(display, parent, expected, 3)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XRaiseWindow(requester, target) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopConfigureRequestEvent(parent, target, 10, 11,
		    22, 23, 1, None, Above, CWStackMode)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !BrowserTestQueryTreeOrder(display, parent, expected, 3)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    expected[0] = bottom;
    expected[1] = target;
    expected[2] = top;
    {
	Window restack[2];

	restack[0] = top;
	restack[1] = target;
	if ((XRestackWindows(requester, restack, 2) != Success)
		|| (XEventsQueued(display, QueuedAlready) != 1)
		|| !BrowserTestPopConfigureRequestEvent(parent, target, 10,
			11, 22, 23, 1, top, Below,
			CWSibling | CWStackMode)
		|| (XEventsQueued(display, QueuedAlready) != 0)
		|| !BrowserTestQueryTreeOrder(display, parent, expected, 3)) {
	    goto cleanup;
	}
    }

    memset(&attributes, 0, sizeof(attributes));
    attributes.override_redirect = True;
    overrideChild = XCreateWindow(display, parent, 5, 6, 12, 13, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    CWOverrideRedirect, &attributes);
    if ((overrideChild == None)
	    || (XSelectInput(display, overrideChild, StructureNotifyMask)
		    != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    memset(&changes, 0, sizeof(changes));
    changes.x = 15;
    changes.y = 16;
    changes.width = 17;
    changes.height = 18;
    if ((XConfigureWindow(requester, overrideChild,
	    CWX | CWY | CWWidth | CWHeight, &changes) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserPopMatchingEvent(overrideChild, StructureNotifyMask,
		    &event)
	    || (event.type != ConfigureNotify)
	    || (event.xconfigure.event != overrideChild)
	    || (event.xconfigure.window != overrideChild)
	    || (event.xconfigure.x != 15)
	    || (event.xconfigure.y != 16)
	    || (event.xconfigure.width != 17)
	    || (event.xconfigure.height != 18)
	    || (event.xconfigure.border_width != 0)
	    || (event.xconfigure.above != top)
	    || (event.xconfigure.override_redirect != True)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !BrowserTestWindowGeometryAttributes(display, overrideChild,
		    15, 16, 17, 18, 0)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    XCloseDisplay(requester);
    BrowserClearEventQueue();
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestMapRequestRedirectApis(void)
{
    Display *requester = XOpenDisplay(NULL);
    Display *display;
    if (!requester) return 0;
    XSetWindowAttributes attributes;
    XWindowAttributes windowAttributes;
    XEvent event;
    Window parent = None;
    Window redirected = None;
    Window overrideChild = None;
    Window raiseTarget = None;
    Window raiseTop = None;
    Window expected[4];
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);

    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 80, 60,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    redirected = (parent != None) ? XCreateWindow(display, parent, 1, 2, 12,
	    10, 0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL) : None;
    if ((parent == None) || (redirected == None)
	    || (XSelectInput(display, parent, SubstructureRedirectMask)
		    != Success)
	    || (XSelectInput(display, redirected, StructureNotifyMask)
		    != Success)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    memset(&event, 0, sizeof(event));
    memset(&windowAttributes, 0, sizeof(windowAttributes));
    if ((XMapWindow(requester, redirected) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserPopMatchingEvent(parent, SubstructureRedirectMask,
		    &event)
	    || (event.type != MapRequest)
	    || (event.xmaprequest.parent != parent)
	    || (event.xmaprequest.window != redirected)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !XGetWindowAttributes(display, redirected, &windowAttributes)
	    || (windowAttributes.map_state != IsUnmapped)) {
	goto cleanup;
    }

    memset(&attributes, 0, sizeof(attributes));
    attributes.override_redirect = True;
    overrideChild = XCreateWindow(display, parent, 3, 4, 13, 11, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    CWOverrideRedirect, &attributes);
    if ((overrideChild == None)
	    || (XSelectInput(display, overrideChild, StructureNotifyMask)
		    != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    memset(&event, 0, sizeof(event));
    memset(&windowAttributes, 0, sizeof(windowAttributes));
    if ((XMapWindow(requester, overrideChild) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserPopMatchingEvent(overrideChild, StructureNotifyMask,
		    &event)
	    || (event.type != MapNotify)
	    || (event.xmap.event != overrideChild)
	    || (event.xmap.window != overrideChild)
	    || (event.xmap.override_redirect != True)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !XGetWindowAttributes(display, overrideChild, &windowAttributes)
	    || (windowAttributes.map_state != IsUnviewable)) {
	goto cleanup;
    }

    raiseTarget = XCreateWindow(display, parent, 5, 6, 14, 12, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen), 0,
	    NULL);
    raiseTop = (raiseTarget != None) ? XCreateWindow(display, parent, 7, 8,
	    15, 13, 0, CopyFromParent, InputOutput,
	    DefaultVisual(display, screen), 0, NULL) : None;
    if ((raiseTarget == None) || (raiseTop == None)) {
	goto cleanup;
    }
    expected[0] = redirected;
    expected[1] = overrideChild;
    expected[2] = raiseTarget;
    expected[3] = raiseTop;
    BrowserClearEventQueue();
    memset(&event, 0, sizeof(event));
    memset(&windowAttributes, 0, sizeof(windowAttributes));
    if ((XMapRaised(requester, raiseTarget) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 2)
	    || !BrowserPopMatchingEvent(parent, SubstructureRedirectMask,
		    &event)
	    || (event.type != ConfigureRequest)
	    || (event.xconfigurerequest.window != raiseTarget)
	    || (event.xconfigurerequest.value_mask != CWStackMode)
	    || (event.xconfigurerequest.detail != Above)
	    || !BrowserPopMatchingEvent(parent, SubstructureRedirectMask,
		    &event)
	    || (event.type != MapRequest)
	    || (event.xmaprequest.parent != parent)
	    || (event.xmaprequest.window != raiseTarget)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !XGetWindowAttributes(display, raiseTarget, &windowAttributes)
	    || (windowAttributes.map_state != IsUnmapped)
	    || !BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    XCloseDisplay(requester);
    BrowserClearEventQueue();
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestXlibApis(void)
{
    char buffer[64];
    int majorOpcode = -1;
    int firstEvent = -1;
    int firstError = -1;
    int extensionCount = -1;
    char **extensionList = NULL;
    int hostCount = -1;
    int screenSaverTimeout = -1;
    int screenSaverInterval = -1;
    int screenSaverPreferBlanking = -1;
    int screenSaverAllowExposures = -1;
    int screenSaverMajor = -1;
    int screenSaverMinor = -1;
    XScreenSaverInfo *screenSaverInfo = NULL;
    int screen;
    Screen *displayScreen = NULL;
    Screen *defaultDisplayScreen = NULL;
    unsigned int bestWidth = 0;
    unsigned int bestHeight = 0;
    XErrorHandler oldErrorHandler;
    unsigned long accessorSerial = 0;
    int result = 0;
    int queryBestBadDrawableOk = 0;
    int queryBestBadShapeOk = 0;
    int queryBestInputOnlyTileOk = 0;
    int queryBestInputOnlyStippleOk = 0;
    int queryBestBadWidthOk = 0;
    int queryBestBadHeightOk = 0;
    Bool hostAccessEnabled = False;
    XHostAddress hostAddresses[2];
    XHostAddress *hostList = NULL;
    XSetWindowAttributes attributes;
    Colormap firstColormap = None;
    Colormap secondColormap = None;
    Window window = None;
    Window notifyWindow = None;
    Window destroyedWindow = None;
    Window selectionInitialOwner = None;
    Window selectionAfterStaleTime = None;
    Window selectionAfterFutureTime = None;
    Window selectionAfterCurrentTime = None;
    Window focusInitialWindow = None;
    Window focusAfterStaleTime = None;
    Window focusAfterFutureTime = None;
    Window focusAfterCurrentTime = None;
    Window focusAfterNoneWindow = None;
    Window focusAfterPointerRootWindow = None;
    Window focusPointerRootEventWindow = None;
    Window destroyParentWindow = None;
    Window destroyChildWindow = None;
    Window destroyGrandchildWindow = None;
    Window destroyedParentWindow = None;
    Window destroyedChildWindow = None;
    Window destroyedGrandchildWindow = None;
    Window simpleWindow = None;
    Window inputOnlyWindow = None;
    Window cursorWindow = None;
    Window invalidInputOnlyWindow = None;
    Window gravityParentWindow = None;
    Window gravitySouthEastWindow = None;
    Window gravityCenterWindow = None;
    Window gravityUnmapWindow = None;
    Window mapSubParentWindow = None;
    Window mapSubBottomWindow = None;
    Window mapSubMiddleWindow = None;
    Window mapSubTopWindow = None;
    Window reparentOldParentWindow = None;
    Window reparentNewParentWindow = None;
    Window reparentChildWindow = None;
    Window reparentRootReturn = None;
    Window reparentParentReturn = None;
    Window *reparentChildrenReturn = NULL;
    Window expectedSubwindowOrder[3];
    unsigned int reparentChildCount = 0;
    Pixmap pixmap = None;
    Pixmap copyExposurePixmap = None;
    Pixmap widePixmap = None;
    Pixmap textPixmap = None;
    XIM inputMethod = NULL;
    XIC inputContext = NULL;
    XVaNestedList preeditAttributes = NULL;
    XVaNestedList statusAttributes = NULL;
    XIMCallback destroyCallback;
    XIMCallback destroyCallbackReturn;
    X11WasmResource *pixmapPtr = NULL;
    X11WasmResource *simpleResourcePtr = NULL;
    XTextProperty listProp;
    XTextProperty titleProp;
    XTextProperty iconProp;
    XTextProperty machineProp;
    XTextProperty customProp;
    XTextProperty mbProp;
    XTextProperty utf8Prop;
    XTextProperty stdProp;
    XTextProperty wideProp;
    XTextProperty readProp;
    char *listValues[2];
    char *emptyListValues[3];
    char *titleValues[1];
    char *iconValues[1];
    char *machineValues[1];
    char *customValues[1];
    char *mbValues[1];
    char *utf8Values[1];
    char *stdValues[1];
    wchar_t wideValue[7];
    wchar_t astralWideValue[2];
    wchar_t *wideValues[1];
    wchar_t fontWideText[3] = {'O', 'K', 0};
    wchar_t fontDrawWideText[2] = {'W', 0};
    wchar_t fontDrawWideSpace[2] = {' ', 0};
    wchar_t **wideList = NULL;
    int wideCount = -1;
    char **stringList = NULL;
    int stringCount = -1;
    char **listedFontNames = NULL;
    int listedFontCount = -1;
    char **listedFontInfoNames = NULL;
    XFontStruct *listedFontInfo = NULL;
    int listedFontInfoCount = -1;
    char **fontPathList = NULL;
    int fontPathCount = -1;
    char *customFontPath[2] = {
	(char *)"/browser/fonts",
	(char *)"/tmp"
    };
    XFontSet fontSet = NULL;
    char **missingCharsets = NULL;
    int missingCharsetCount = -1;
    char *defaultString = NULL;
    XFontSetExtents *fontSetExtents = NULL;
    XFontStruct **fontStructList = NULL;
    char **fontNameList = NULL;
    int fontSetFontCount = 0;
    int fontUtf8Width = 0;
    int fontWideWidth = 0;
    int fontLongWidth = 0;
    int fontCharCount = 0;
    unsigned short fontLongClampedWidth = 0;
    XRectangle fontInkExtent;
    XRectangle fontLogicalExtent;
    XRectangle fontOverallInkExtent;
    XRectangle fontOverallLogicalExtent;
    XRectangle fontPerCharInk[4];
    XRectangle fontPerCharLogical[4];
    XRectangle *fontLongPerCharLogical = NULL;
    Atom customTextAtom = None;
    Atom timestampSelection = None;
    XClassHint classHint;
    XClassHint classHintReturn;
    XSizeHints normalHints;
    XSizeHints normalHintsReturn;
    XSizeHints customHints;
    XSizeHints customHintsReturn;
    unsigned int oldSizeHints[15];
    unsigned int malformedPropertyData[4];
    XWMHints wmHints;
    XWMHints *wmHintsReturn = NULL;
    XWindowAttributes inputOnlyAttributesReturn;
    XWindowAttributes gravityAttributesReturn;
    XWindowAttributes subwindowAttributesReturn;
    XWindowAttributes simpleAttributesReturn;
    XWindowAttributes reparentAttributesReturn;
    Window colormapWindowList[2];
    Window *colormapWindowsReturn = NULL;
    int colormapWindowCount = -1;
    Window transientForReturn = None;
    Atom transientForActualType = None;
    int transientForActualFormat = 0;
    unsigned long transientForItemCount = 0;
    unsigned long transientForBytesAfter = 0;
    unsigned char *transientForData = NULL;
    Atom protocolAtoms[2];
    Atom *protocolAtomsReturn = NULL;
    int protocolAtomCount = -1;
    long suppliedHints = 0;
    long oldSizeHintsSupplied = USPosition | USSize | PAllHints;
    long allSizeHintsSupplied = oldSizeHintsSupplied | PBaseSize
	    | PWinGravity;
    long oldSizeHintsFlags = 0;
    Atom customHintsAtom = None;
    XIconSize iconSizes[2];
    XIconSize *iconSizesReturn = NULL;
    XIconSize *allocatedIconSize = NULL;
    XStandardColormap *allocatedStandardColormap = NULL;
    XStandardColormap standardColormaps[2];
    XStandardColormap standardColormapReturn;
    XStandardColormap *standardColormapsReturn = NULL;
    int iconSizeCount = -1;
    int standardColormapCount = -1;
    XPixmapFormatValues *pixmapFormats = NULL;
    int pixmapFormatCount = -1;
    int *depthList = NULL;
    int depthCount = -1;
    int focusInitialRevert = 0;
    int focusAfterStaleRevert = 0;
    int focusAfterFutureRevert = 0;
    int focusAfterCurrentRevert = 0;
    int focusAfterNoneRevert = 0;
    int focusAfterPointerRootRevert = 0;
    int focusPointerRootX = 0;
    int focusPointerRootY = 0;
    KeyCode passiveGrabKeycode = 0;
    int inheritedBackgroundHasPixel = 0;
    int inheritedBorderHasPixel = 0;
    unsigned long inheritedBackgroundPixel = 0;
    unsigned long inheritedBorderPixel = 0;
    Pixmap inheritedBackgroundPixmap = None;
    Pixmap inheritedBorderPixmap = None;
    XVisualInfo visualTemplate;
    XVisualInfo *visualInfoList = NULL;
    int visualInfoCount = -1;
    XVisualInfo matchedVisualInfo;
    Atom *propertyAtoms = NULL;
    int propertyAtomCount = -1;
    Atom rotatePropertyAtoms[3];
    Atom rotateActualType = None;
    int rotateActualFormat = 0;
    unsigned long rotateNitems = 0;
    unsigned long rotateBytesAfter = 0;
    unsigned char *rotatePropertyData = NULL;
    char *fetchedCutBuffer = NULL;
    int cutBufferLength = -1;
    int cutBufferIndex;
    char cutBufferValues[8] = {'0', '1', '2', '3', '4', '5', '6', '7'};
    Atom standardColormapAtom = None;
    X11WasmProperty *netWmStateProperty = NULL;
    X11WasmResource *stateWindowPtr = NULL;
    Atom netWmStateAtom = None;
    Atom maxVertAtom = None;
    Atom maxHorzAtom = None;
    char *batchAtomNames[3];
    Atom batchAtoms[3];
    char *batchAtomNameReturns[3];
    Atom missingBatchAtom = None;
    int atomNameIndex;
    int netWmStateAddResult = False;
    int netWmStateRemoveResult = False;
    char *fetchedName = NULL;
    char *fetchedIconName = NULL;
    char *fontAtomName = NULL;
    char longText[40000];
    Font queryFont = None;
    Font textItemFont = None;
    Font cursorFont = None;
    Font cursorMaskFont = None;
    XFontStruct *queryFontStruct = NULL;
    XFontStruct *queryFontInfo = NULL;
    XFontStruct *queryGCFontInfo = NULL;
    GC inputOnlyGC = NULL;
    GC queryGC = NULL;
    GC textGC = NULL;
    GContext queryGContext = None;
    Cursor testCursor = None;
    Cursor releasedCursor = None;
    XCharStruct textExtents;
    XTextItem textItems[3];
    XTextItem16 textItems16[2];
    XEvent exposureEvent;
    XColor parsedColor;
    XColor exactColor;
    XColor screenColor;
    XEvent structureEvent;
    XEvent visibilityEvent;
    XEvent colormapEvent;
    XEvent netWmStateEvent;
    int mapNotifyCount = 0;
    int unmapNotifyCount = 0;
    int subwindowEventCount = 0;
    unsigned long serialBeforeWait = 0;
    Time selectionOwnerTime = CurrentTime;
    Time focusChangeTime = CurrentTime;
    int textDirection = 0;
    int textAscent = 0;
    int textDescent = 0;
    XKeyPressedEvent lookupEvent;
    XMappingEvent mappingEvent;
    XEvent mappingNotifyEvent;
    XEvent filterEvent;
    KeySym lookupSym = NoSymbol;
    Status lookupStatus = 0;
    char lookupBuffer[8];
    int lookupLength = 0;
    X11WasmCodepoint utf8Codepoint = 0;
    int utf8CodepointLength = 0;
    long filterEventsReturn = 0;
    Window icClientWindowReturn = None;
    Window icFocusWindowReturn = None;
    XIMStyle icInputStyleReturn = 0;
    XPoint preeditSpot;
    XPoint *preeditSpotReturn = NULL;
    XRectangle preeditArea;
    XRectangle *preeditAreaReturn = NULL;
    XRectangle preeditAreaNeeded;
    XRectangle *preeditAreaNeededReturn = NULL;
    XRectangle statusArea;
    XRectangle *statusAreaReturn = NULL;
    XFontSet preeditFontSetReturn = NULL;
    unsigned long preeditForeground = 0x00112233UL;
    unsigned long preeditForegroundReturn = 0;
    unsigned long preeditBackground = 0x00445566UL;
    unsigned long preeditBackgroundReturn = 0;
    unsigned long statusBackground = 0x00010203UL;
    unsigned long statusBackgroundReturn = 0;
    int preeditLineSpace = 7;
    int preeditLineSpaceReturn = 0;
    Cursor preeditCursorReturn = None;
    KeyCode keyboardMappingKeycode = 0;
    KeyCode changedMappingKeycode = 230;
    KeyCode unicodeSnowmanKeycode = 0;
    KeySym *keyboardMapping = NULL;
    Visual visual16 = { .red_mask = 0xf800, .green_mask = 0x07e0, .blue_mask = 0x001f };
    XImage *image16 = NULL;
    XImage *invalidFormatImage = NULL;
    XImage *invalidDepthImage = NULL;
    XImage *invalidXYBitmapDepthImage = NULL;
    XImage *invalidOffsetImage = NULL;
    XImage *invalidBitmapPadImage = NULL;
    XImage *shortStrideImage = NULL;
    XImage *bitmapImage = NULL;
    XImage *subImage16 = NULL;
    XImage *subBitmapImage = NULL;
    XImage *xyPixmapImage = NULL;
    XImage *subXYPixmapImage = NULL;
    XImage *xyBitmapImage = NULL;
    XImage *xyBitmapReadback = NULL;
    XImage *xyPixmapReadback = NULL;
    XImage *xyPixmapWindowReadback = NULL;
    XImage *xyBitmapSubImage = NULL;
    XImage *bitmapDataReadback = NULL;
    XImage *stackImageReadback = NULL;
    XImage *textReadback = NULL;
    Window xyPixmapWindow = None;
    Pixmap xyBitmapPixmap = None;
    Pixmap bitmapDataPixmap = None;
    Pixmap stackImagePixmap = None;
    Pixmap cursorSourcePixmap = None;
    Pixmap cursorMaskPixmap = None;
    GC xyPixmapWindowGC = NULL;
    GC xyBitmapGC = NULL;
    unsigned char image16Data[8];
    unsigned char bitmapImageData[4];
    unsigned char nibbleData[2] = {0xab, 0xcd};
    XImage nibbleImage = {
        .width = 3, .height = 1, .depth = 4, .bits_per_pixel = 4,
        .bitmap_pad = 8, .format = ZPixmap, .byte_order = MSBFirst,
        .data = (char *)nibbleData
    };
    unsigned char xyPixmapData[3];
    unsigned char xyBitmapData[1];
    char cursorSourceData[1] = {1};
    char cursorMaskData[1] = {1};
    unsigned char xyBitmapSubImageData[16];
    unsigned char stackImageData[16];
    XImage stackImage;
    XImage invalidStackImage;
    XImage invalidBitsImage;
    int keysymsPerKeycode = -1;
    KeySym changedKeyboardMapping[2] = {XK_F13, XK_F14};
    KeySym unicodeSnowman =
	    (KeySym)(X11_WASM_UNICODE_KEYSYM_BASE | 0x2603U);
    KeySym lowerKeySym = NoSymbol;
    KeySym upperKeySym = NoSymbol;
    XModifierKeymap *modifierMap = NULL;
    int modifierIndex = 0;
    int modeSwitchFound = 0;
    int altModifierCount = 0;
    int metaModifierCount = 0;
    int shiftModifierCount = 0;
    unsigned long oldKeyboardMapSerial = 0;
    unsigned long oldModifierMapSerial = 0;
    int modifierBusyKeyPressed = 0;
    char *commandArgv[2];
    char **commandArgvReturn = NULL;
    int commandArgcReturn = -1;
    const char *contextDataOne = "context-one";
    const char *contextDataTwo = "context-two";
    XPointer contextDataReturn = NULL;
    XID contextRidOne = 0x01020304UL;
    XID contextRidTwo = 0x01020305UL;
    XContext contextOne = 101;
    XContext contextTwo = 102;
    XrmQuark quarkOne = NULLQUARK;
    XrmQuark quarkAgain = NULLQUARK;
    XrmQuark quarkTwo = NULLQUARK;
    XrmQuark uniqueQuarkOne = NULLQUARK;
    XrmQuark uniqueQuarkTwo = NULLQUARK;
    XContext stringContext = 0;
    XContext uniqueContext = 0;
    XSizeHints geometryHints;
    int geometryMask = 0;
    int geometryX = 0;
    int geometryY = 0;
    int geometryWidth = 0;
    int geometryHeight = 0;
    int geometryGravity = 0;
    unsigned int parsedWidth = 0;
    unsigned int parsedHeight = 0;
    XIOErrorHandler savedIOErrorHandler = x11wasm_ioErrorHandler;
    XAfterFunction oldAfterFunction = NULL;
    char *savedLocaleModifiers = NULL;
    char imAvailableToken = 0;
    char imCloseToken = 0;
    char imDelayedToken = 0;
    char imDestroyToken = 0;
    Region regionA = NULL;
    Region regionB = NULL;
    Region regionC = NULL;
    Region polygonRegion = NULL;
    XRectangle regionRect;
    XRectangle polygonExtents;
    XPoint polygonPoints[6];
    XGCValues copyGCValues;
    XGCValues stateGCValues;
    Atom pixelSizeAtom = None;
    unsigned long fontPropertyValue = 0;
    unsigned long oldFlushSerial = 0;
    unsigned long oldSyncSerial = 0;
    unsigned long oldCloseSerial = 0;
    const char latin1Text[4] = {'c', 'a', 'f', (char)0xe9};
    XChar2b latin1Text16[4] = {
	{0, 'c'}, {0, 'a'}, {0, 'f'}, {0, 0xe9}
    };
    int latin1TextWidth = 0;
    int latin1TextWidth16 = 0;
    XCharStruct latin1TextExtents;
    XCharStruct latin1TextExtents16;
    XCharStruct fontStructTextExtents;
    unsigned char hostAddressOne[4] = {127, 0, 0, 1};
    unsigned char hostAddressTwo[16] = {
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1
    };

    BrowserInitDisplay();
    BrowserResetHostAccessControl();
    result = 20;
    memset(&attributes, 0, sizeof(attributes));
    memset(hostAddresses, 0, sizeof(hostAddresses));
    memset(&listProp, 0, sizeof(listProp));
    memset(&titleProp, 0, sizeof(titleProp));
    memset(&iconProp, 0, sizeof(iconProp));
    memset(&machineProp, 0, sizeof(machineProp));
    memset(&customProp, 0, sizeof(customProp));
    memset(&mbProp, 0, sizeof(mbProp));
    memset(&utf8Prop, 0, sizeof(utf8Prop));
    memset(&stdProp, 0, sizeof(stdProp));
    memset(&wideProp, 0, sizeof(wideProp));
    memset(&readProp, 0, sizeof(readProp));
    memset(&classHint, 0, sizeof(classHint));
    memset(&classHintReturn, 0, sizeof(classHintReturn));
    memset(&normalHints, 0, sizeof(normalHints));
    memset(&normalHintsReturn, 0, sizeof(normalHintsReturn));
    memset(&customHints, 0, sizeof(customHints));
    memset(&customHintsReturn, 0, sizeof(customHintsReturn));
    memset(&wmHints, 0, sizeof(wmHints));
    memset(&destroyCallback, 0, sizeof(destroyCallback));
    memset(&destroyCallbackReturn, 0, sizeof(destroyCallbackReturn));
    memset(&inputOnlyAttributesReturn, 0, sizeof(inputOnlyAttributesReturn));
    memset(&gravityAttributesReturn, 0, sizeof(gravityAttributesReturn));
    memset(&subwindowAttributesReturn, 0, sizeof(subwindowAttributesReturn));
    memset(&textExtents, 0, sizeof(textExtents));
    memset(&latin1TextExtents, 0, sizeof(latin1TextExtents));
    memset(&fontInkExtent, 0, sizeof(fontInkExtent));
    memset(&fontLogicalExtent, 0, sizeof(fontLogicalExtent));
    memset(&fontOverallInkExtent, 0, sizeof(fontOverallInkExtent));
    memset(&fontOverallLogicalExtent, 0, sizeof(fontOverallLogicalExtent));
    memset(fontPerCharInk, 0, sizeof(fontPerCharInk));
    memset(fontPerCharLogical, 0, sizeof(fontPerCharLogical));
    memset(&exposureEvent, 0, sizeof(exposureEvent));
    memset(&parsedColor, 0, sizeof(parsedColor));
    memset(&exactColor, 0, sizeof(exactColor));
    memset(&screenColor, 0, sizeof(screenColor));
    memset(&structureEvent, 0, sizeof(structureEvent));
    memset(&visibilityEvent, 0, sizeof(visibilityEvent));
    memset(&colormapEvent, 0, sizeof(colormapEvent));
    memset(&netWmStateEvent, 0, sizeof(netWmStateEvent));
    memset(&lookupEvent, 0, sizeof(lookupEvent));
    memset(&mappingEvent, 0, sizeof(mappingEvent));
    memset(&filterEvent, 0, sizeof(filterEvent));
    memset(&matchedVisualInfo, 0, sizeof(matchedVisualInfo));
    memset(&preeditArea, 0, sizeof(preeditArea));
    memset(&preeditAreaNeeded, 0, sizeof(preeditAreaNeeded));
    memset(&statusArea, 0, sizeof(statusArea));
    memset(lookupBuffer, 0, sizeof(lookupBuffer));
    memset(image16Data, 0, sizeof(image16Data));
    memset(bitmapImageData, 0, sizeof(bitmapImageData));
    memset(xyBitmapData, 0, sizeof(xyBitmapData));
    memset(xyBitmapSubImageData, 0, sizeof(xyBitmapSubImageData));
    memset(iconSizes, 0, sizeof(iconSizes));
    memset(standardColormaps, 0, sizeof(standardColormaps));
    memset(batchAtoms, 0, sizeof(batchAtoms));
    memset(batchAtomNameReturns, 0, sizeof(batchAtomNameReturns));
    memset(&standardColormapReturn, 0, sizeof(standardColormapReturn));
    memset(&visualTemplate, 0, sizeof(visualTemplate));
    memset(&regionRect, 0, sizeof(regionRect));
    memset(&copyGCValues, 0, sizeof(copyGCValues));
    memset(&stateGCValues, 0, sizeof(stateGCValues));
    wideValue[0] = (wchar_t)'w';
    wideValue[1] = (wchar_t)'i';
    wideValue[2] = (wchar_t)'d';
    wideValue[3] = (wchar_t)'e';
    wideValue[4] = (wchar_t)' ';
    wideValue[5] = (wchar_t)0x2603U;
    wideValue[6] = 0;
    astralWideValue[0] = (wchar_t)0x1f600U;
    astralWideValue[1] = 0;
    hostAddresses[0].family = FamilyInternet;
    hostAddresses[0].length = (int)sizeof(hostAddressOne);
    hostAddresses[0].address = (char *)hostAddressOne;
    hostAddresses[1].family = FamilyInternet6;
    hostAddresses[1].length = (int)sizeof(hostAddressTwo);
    hostAddresses[1].address = (char *)hostAddressTwo;
    XrmInitialize();
    if ((strcmp(XDisplayName(NULL), "browser") != 0)
	    || (strcmp(XDisplayName("custom:1"), "custom:1") != 0)
	    || (strcmp(XDefaultString(), "") != 0)
	    || (XResourceManagerString(&x11wasm_browserDisplay.display) != NULL)
	    || (XGetDefault(&x11wasm_browserDisplay.display, "wish", "geometry")
		    != NULL)) {
	return 0;
    }
    screen = DefaultScreen(&x11wasm_browserDisplay.display);
    displayScreen = ScreenOfDisplay(&x11wasm_browserDisplay.display, screen);
    defaultDisplayScreen = DefaultScreenOfDisplay(&x11wasm_browserDisplay.display);
    accessorSerial = LastKnownRequestProcessed(&x11wasm_browserDisplay.display);
    if ((displayScreen == NULL) || (defaultDisplayScreen != displayScreen)) {
	return 0;
    }
    if ((XConnectionNumber(&x11wasm_browserDisplay.display)
		    != ConnectionNumber(&x11wasm_browserDisplay.display))
	    || (XConnectionNumber(NULL)
		    != ConnectionNumber(&x11wasm_browserDisplay.display))
	    || (XDefaultScreen(&x11wasm_browserDisplay.display) != screen)
	    || (XDefaultScreen(NULL) != screen)
	    || (XDefaultRootWindow(&x11wasm_browserDisplay.display)
		    != DefaultRootWindow(&x11wasm_browserDisplay.display))
	    || (XDefaultRootWindow(NULL)
		    != DefaultRootWindow(&x11wasm_browserDisplay.display))
	    || (XRootWindow(&x11wasm_browserDisplay.display, screen)
		    != RootWindow(&x11wasm_browserDisplay.display, screen))
	    || (XDefaultVisual(&x11wasm_browserDisplay.display, screen)
		    != DefaultVisual(&x11wasm_browserDisplay.display, screen))
	    || (XDefaultGC(&x11wasm_browserDisplay.display, screen)
		    != DefaultGC(&x11wasm_browserDisplay.display, screen))
	    || (XBlackPixel(&x11wasm_browserDisplay.display, screen)
		    != BlackPixel(&x11wasm_browserDisplay.display, screen))
	    || (XWhitePixel(&x11wasm_browserDisplay.display, screen)
		    != WhitePixel(&x11wasm_browserDisplay.display, screen))
	    || (XQLength(&x11wasm_browserDisplay.display)
		    != QLength(&x11wasm_browserDisplay.display))
	    || (XDisplayWidth(&x11wasm_browserDisplay.display, screen)
		    != DisplayWidth(&x11wasm_browserDisplay.display, screen))
	    || (XDisplayHeight(&x11wasm_browserDisplay.display, screen)
		    != DisplayHeight(&x11wasm_browserDisplay.display, screen))
	    || (XDisplayWidthMM(&x11wasm_browserDisplay.display, screen)
		    != DisplayWidthMM(&x11wasm_browserDisplay.display, screen))
	    || (XDisplayHeightMM(&x11wasm_browserDisplay.display, screen)
		    != DisplayHeightMM(&x11wasm_browserDisplay.display, screen))
	    || (XDisplayPlanes(&x11wasm_browserDisplay.display, screen)
		    != DisplayPlanes(&x11wasm_browserDisplay.display, screen))
	    || (XDisplayCells(&x11wasm_browserDisplay.display, screen)
		    != DisplayCells(&x11wasm_browserDisplay.display, screen))
	    || (XScreenCount(&x11wasm_browserDisplay.display)
		    != ScreenCount(&x11wasm_browserDisplay.display))
	    || (XServerVendor(&x11wasm_browserDisplay.display)
		    != ServerVendor(&x11wasm_browserDisplay.display))
	    || (XProtocolVersion(&x11wasm_browserDisplay.display)
		    != ProtocolVersion(&x11wasm_browserDisplay.display))
	    || (XProtocolRevision(&x11wasm_browserDisplay.display)
		    != ProtocolRevision(&x11wasm_browserDisplay.display))
	    || (XVendorRelease(&x11wasm_browserDisplay.display)
		    != VendorRelease(&x11wasm_browserDisplay.display))
	    || (XDisplayString(&x11wasm_browserDisplay.display)
		    != DisplayString(&x11wasm_browserDisplay.display))
	    || (XDefaultDepth(&x11wasm_browserDisplay.display, screen)
		    != DefaultDepth(&x11wasm_browserDisplay.display, screen))
	    || (XDefaultColormap(&x11wasm_browserDisplay.display, screen)
		    != DefaultColormap(&x11wasm_browserDisplay.display, screen))
	    || (XBitmapUnit(&x11wasm_browserDisplay.display)
		    != BitmapUnit(&x11wasm_browserDisplay.display))
	    || (XBitmapBitOrder(&x11wasm_browserDisplay.display)
		    != BitmapBitOrder(&x11wasm_browserDisplay.display))
	    || (XBitmapPad(&x11wasm_browserDisplay.display)
		    != BitmapPad(&x11wasm_browserDisplay.display))
	    || (XImageByteOrder(&x11wasm_browserDisplay.display)
		    != ImageByteOrder(&x11wasm_browserDisplay.display))
	    || (x11wasm_browserDisplay.display.max_request_size != 65535U)
	    || (XMaxRequestSize(&x11wasm_browserDisplay.display) != 65535L)
	    || (XMaxRequestSize(NULL) != 65535L)
	    || (XExtendedMaxRequestSize(&x11wasm_browserDisplay.display)
		    != X11_WASM_EXTENDED_MAX_REQUEST_SIZE)
	    || (XExtendedMaxRequestSize(NULL)
		    != X11_WASM_EXTENDED_MAX_REQUEST_SIZE)
	    || (XDisplayMotionBufferSize(&x11wasm_browserDisplay.display)
		    != X11_WASM_MOTION_BUFFER_SIZE)
	    || (XAllPlanes() != AllPlanes)
	    || (XNextRequest(&x11wasm_browserDisplay.display)
		    != NextRequest(&x11wasm_browserDisplay.display))
	    || (XLastKnownRequestProcessed(&x11wasm_browserDisplay.display)
		    != accessorSerial)) {
	return 0;
    }
    if ((XScreenOfDisplay(&x11wasm_browserDisplay.display, screen) != displayScreen)
	    || (XScreenOfDisplay(NULL, screen) != displayScreen)
	    || (XDefaultScreenOfDisplay(&x11wasm_browserDisplay.display)
		    != defaultDisplayScreen)
	    || (XDefaultScreenOfDisplay(NULL) != defaultDisplayScreen)
	    || (XDisplayOfScreen(displayScreen)
		    != DisplayOfScreen(displayScreen))
	    || (XRootWindowOfScreen(displayScreen)
		    != RootWindowOfScreen(displayScreen))
	    || (XBlackPixelOfScreen(displayScreen)
		    != BlackPixelOfScreen(displayScreen))
	    || (XWhitePixelOfScreen(displayScreen)
		    != WhitePixelOfScreen(displayScreen))
	    || (XDefaultColormapOfScreen(displayScreen)
		    != DefaultColormapOfScreen(displayScreen))
	    || (XDefaultDepthOfScreen(displayScreen)
		    != DefaultDepthOfScreen(displayScreen))
	    || (XDefaultGCOfScreen(displayScreen)
		    != DefaultGCOfScreen(displayScreen))
	    || (XDefaultVisualOfScreen(displayScreen)
		    != DefaultVisualOfScreen(displayScreen))
	    || (XWidthOfScreen(displayScreen) != WidthOfScreen(displayScreen))
	    || (XHeightOfScreen(displayScreen) != HeightOfScreen(displayScreen))
	    || (XWidthMMOfScreen(displayScreen)
		    != WidthMMOfScreen(displayScreen))
	    || (XHeightMMOfScreen(displayScreen)
		    != HeightMMOfScreen(displayScreen))
	    || (XPlanesOfScreen(displayScreen)
		    != PlanesOfScreen(displayScreen))
	    || (XCellsOfScreen(displayScreen) != CellsOfScreen(displayScreen))
	    || (XMinCmapsOfScreen(displayScreen)
		    != MinCmapsOfScreen(displayScreen))
	    || (XMaxCmapsOfScreen(displayScreen)
		    != MaxCmapsOfScreen(displayScreen))
	    || (XDoesSaveUnders(displayScreen)
		    != DoesSaveUnders(displayScreen))
	    || (XDoesBackingStore(displayScreen)
		    != DoesBackingStore(displayScreen))
	    || (XEventMaskOfScreen(displayScreen)
		    != EventMaskOfScreen(displayScreen))
	    || (XScreenNumberOfScreen(displayScreen) != screen)) {
	return 0;
    }
    if ((XQueryBestCursor(&x11wasm_browserDisplay.display,
		    (Drawable)x11wasm_browserDisplay.rootWindow, 17, 19, &bestWidth,
		    &bestHeight) != True)
	    || (bestWidth != 17U) || (bestHeight != 19U)
	    || (XQueryBestSize(&x11wasm_browserDisplay.display, TileShape,
		    (Drawable)x11wasm_browserDisplay.rootWindow, 23, 29, &bestWidth,
		    &bestHeight) != True)
	    || (bestWidth != 23U) || (bestHeight != 29U)
	    || (XQueryBestStipple(&x11wasm_browserDisplay.display,
		    (Drawable)x11wasm_browserDisplay.rootWindow, 31, 37, &bestWidth,
		    &bestHeight) != True)
	    || (bestWidth != 31U) || (bestHeight != 37U)
	    || (XQueryBestTile(&x11wasm_browserDisplay.display,
		    (Drawable)x11wasm_browserDisplay.rootWindow, 41, 43, NULL,
		    &bestHeight) != True)
	    || (bestHeight != 43U)
	    || (XQueryBestCursor(&x11wasm_browserDisplay.display,
		    (Drawable)x11wasm_browserDisplay.rootWindow, USHRT_MAX, USHRT_MAX,
		    &bestWidth, &bestHeight) != True)
	    || (bestWidth != (unsigned int)DisplayWidth(&x11wasm_browserDisplay.display,
		    screen))
	    || (bestHeight != (unsigned int)DisplayHeight(
		    &x11wasm_browserDisplay.display, screen))) {
	goto cleanup;
    }
    if ((XRootWindow(&x11wasm_browserDisplay.display, -1) != None)
	    || (XRootWindow(&x11wasm_browserDisplay.display,
		    XScreenCount(&x11wasm_browserDisplay.display)) != None)
	    || (XScreenOfDisplay(&x11wasm_browserDisplay.display, -1) != NULL)
	    || (XScreenOfDisplay(&x11wasm_browserDisplay.display,
		    XScreenCount(&x11wasm_browserDisplay.display)) != NULL)
	    || (XDefaultVisual(&x11wasm_browserDisplay.display,
		    XScreenCount(&x11wasm_browserDisplay.display)) != NULL)
	    || (XDefaultGC(&x11wasm_browserDisplay.display,
		    XScreenCount(&x11wasm_browserDisplay.display)) != NULL)
	    || (XDisplayWidth(&x11wasm_browserDisplay.display,
		    XScreenCount(&x11wasm_browserDisplay.display)) != 0)
	    || (XDefaultColormap(&x11wasm_browserDisplay.display,
		    XScreenCount(&x11wasm_browserDisplay.display)) != None)
	    || (XDisplayOfScreen(NULL) != NULL)
	    || (XRootWindowOfScreen(NULL) != None)
	    || (XDefaultVisualOfScreen(NULL) != NULL)
	    || (XDefaultGCOfScreen(NULL) != NULL)
	    || (XWidthOfScreen(NULL) != 0)
	    || (XCellsOfScreen(NULL) != 0)
	    || (XDoesSaveUnders(NULL) != False)
	    || (XDoesBackingStore(NULL) != NotUseful)
	    || (XEventMaskOfScreen(NULL) != 0L)
	    || (XScreenNumberOfScreen(NULL) != -1)) {
	return 0;
    }
    XFlushGC(&x11wasm_browserDisplay.display,
	    DefaultGC(&x11wasm_browserDisplay.display, screen));
    XFlushGC(NULL, NULL);
    if ((x11wasm_browserDisplay.threadsInitialized != 0)
	    || (x11wasm_primaryClient.lockDepth != 0)) {
	return 0;
    }
    if (XInitThreads() != True) {
	return 0;
    }
    if ((x11wasm_browserDisplay.threadsInitialized != 1)
	    || (x11wasm_primaryClient.lockDepth != 0)) {
	return 0;
    }
    XLockDisplay(&x11wasm_browserDisplay.display);
    XLockDisplay(&x11wasm_browserDisplay.display);
    if (x11wasm_primaryClient.lockDepth != 2) {
	return 0;
    }
    XUnlockDisplay(&x11wasm_browserDisplay.display);
    if (x11wasm_primaryClient.lockDepth != 1) {
	return 0;
    }
    XLockDisplay(NULL);
    if (x11wasm_primaryClient.lockDepth != 2) {
	return 0;
    }
    XUnlockDisplay(NULL);
    if (x11wasm_primaryClient.lockDepth != 1) {
	return 0;
    }
    XUnlockDisplay(&x11wasm_browserDisplay.display);
    XUnlockDisplay(&x11wasm_browserDisplay.display);
    if (x11wasm_primaryClient.lockDepth != 0) {
	return 0;
    }
    if ((XFreeThreads() != True)
	    || (x11wasm_browserDisplay.threadsInitialized != 0)
	    || (x11wasm_primaryClient.lockDepth != 0)
	    || (XSupportsLocale() != True)) {
	return 0;
    }
    if (LastKnownRequestProcessed(&x11wasm_browserDisplay.display) != accessorSerial) {
	return 0;
    }
    inputOnlyWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 1, 1, 0, CopyFromParent,
	    InputOnly, (Visual *)CopyFromParent, 0, NULL);
    if ((inputOnlyWindow == None)
	    || (XQueryBestCursor(&x11wasm_browserDisplay.display,
		    (Drawable)inputOnlyWindow, 9, 11, &bestWidth,
		    &bestHeight) != True)
	    || (bestWidth != 9U) || (bestHeight != 11U)) {
	goto cleanup;
    }
    oldErrorHandler = XSetErrorHandler(BrowserTestXErrorHandler);
    x11wasm_browserTestXErrorCount = 0;
    x11wasm_browserTestLastErrorCode = Success;
    x11wasm_browserTestLastRequestCode = 0;
    x11wasm_browserTestLastResourceId = None;
    if (XQueryBestCursor(&x11wasm_browserDisplay.display, (Drawable)0x7ffffffeUL,
	    1, 1, &bestWidth, &bestHeight) == False) {
	queryBestBadDrawableOk = (x11wasm_browserTestXErrorCount == 1)
		&& (x11wasm_browserTestLastErrorCode == BadDrawable)
		&& (x11wasm_browserTestLastRequestCode
			== X11_WASM_XREQ_QUERY_BEST_SIZE)
		&& (x11wasm_browserTestLastResourceId == (XID)0x7ffffffeUL);
    }
    if (XQueryBestSize(&x11wasm_browserDisplay.display, 99,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 1, 1, &bestWidth,
	    &bestHeight) == False) {
	queryBestBadShapeOk = (x11wasm_browserTestXErrorCount == 2)
		&& (x11wasm_browserTestLastErrorCode == BadValue)
		&& (x11wasm_browserTestLastRequestCode
			== X11_WASM_XREQ_QUERY_BEST_SIZE)
		&& (x11wasm_browserTestLastResourceId == (XID)99);
    }
    if (XQueryBestTile(&x11wasm_browserDisplay.display, (Drawable)inputOnlyWindow,
	    1, 1, &bestWidth, &bestHeight) == False) {
	queryBestInputOnlyTileOk = (x11wasm_browserTestXErrorCount == 3)
		&& (x11wasm_browserTestLastErrorCode == BadMatch)
		&& (x11wasm_browserTestLastRequestCode
			== X11_WASM_XREQ_QUERY_BEST_SIZE)
		&& (x11wasm_browserTestLastResourceId == (XID)inputOnlyWindow);
    }
    if (XQueryBestStipple(&x11wasm_browserDisplay.display, (Drawable)inputOnlyWindow,
	    1, 1, &bestWidth, &bestHeight) == False) {
	queryBestInputOnlyStippleOk = (x11wasm_browserTestXErrorCount == 4)
		&& (x11wasm_browserTestLastErrorCode == BadMatch)
		&& (x11wasm_browserTestLastRequestCode
			== X11_WASM_XREQ_QUERY_BEST_SIZE)
		&& (x11wasm_browserTestLastResourceId == (XID)inputOnlyWindow);
    }
    if (XQueryBestTile(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, (unsigned int)USHRT_MAX + 1U,
	    1, &bestWidth, &bestHeight) == False) {
	queryBestBadWidthOk = (x11wasm_browserTestXErrorCount == 5)
		&& (x11wasm_browserTestLastErrorCode == BadValue)
		&& (x11wasm_browserTestLastRequestCode
			== X11_WASM_XREQ_QUERY_BEST_SIZE)
		&& (x11wasm_browserTestLastResourceId == (XID)USHRT_MAX + 1U);
    }
    if (XQueryBestStipple(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 1,
	    (unsigned int)USHRT_MAX + 1U, &bestWidth,
	    &bestHeight) == False) {
	queryBestBadHeightOk = (x11wasm_browserTestXErrorCount == 6)
		&& (x11wasm_browserTestLastErrorCode == BadValue)
		&& (x11wasm_browserTestLastRequestCode
			== X11_WASM_XREQ_QUERY_BEST_SIZE)
		&& (x11wasm_browserTestLastResourceId == (XID)USHRT_MAX + 1U);
    }
    (void)XSetErrorHandler(oldErrorHandler);
    (void)XDestroyWindow(&x11wasm_browserDisplay.display, inputOnlyWindow);
    inputOnlyWindow = None;
    if (!queryBestBadDrawableOk || !queryBestBadShapeOk
	    || !queryBestInputOnlyTileOk || !queryBestInputOnlyStippleOk
	    || !queryBestBadWidthOk || !queryBestBadHeightOk) {
	return 0;
    }
    if ((XGetErrorText(&x11wasm_browserDisplay.display, BadWindow, buffer,
	    (int)sizeof(buffer)) != Success)
	    || (strcmp(buffer, "BadWindow") != 0)) {
	return 0;
    }
    if ((XGetErrorText(&x11wasm_browserDisplay.display, FirstExtensionError, buffer,
	    (int)sizeof(buffer)) != Success)
	    || (strcmp(buffer, "Extension error") != 0)) {
	return 0;
    }
    if ((XGetErrorDatabaseText(&x11wasm_browserDisplay.display, "XProtoError",
	    "missing", "fallback text", buffer, (int)sizeof(buffer))
	    != Success) || (strcmp(buffer, "fallback text") != 0)) {
	return 0;
    }
    if ((XGetErrorDatabaseText(&x11wasm_browserDisplay.display, "XProtoError",
	    "BadWindow", "fallback text", buffer, (int)sizeof(buffer))
	    != Success) || (strcmp(buffer, "BadWindow") != 0)) {
	return 0;
    }
    if ((XGetErrorDatabaseText(&x11wasm_browserDisplay.display, "XProtoError",
	    "3", "fallback text", buffer, (int)sizeof(buffer))
	    != Success) || (strcmp(buffer, "BadWindow") != 0)) {
	return 0;
    }
    if ((XGetErrorDatabaseText(&x11wasm_browserDisplay.display, "XProtoError",
	    "128", "fallback text", buffer, (int)sizeof(buffer))
	    != Success) || (strcmp(buffer, "Extension error") != 0)) {
	return 0;
    }
    if (XQueryExtension(&x11wasm_browserDisplay.display, "RENDER", &majorOpcode,
	    &firstEvent, &firstError) != False) {
	return 0;
    }
    if ((majorOpcode != 0) || (firstEvent != 0) || (firstError != 0)) {
	return 0;
    }
    majorOpcode = firstEvent = firstError = -1;
    if (XQueryExtension(&x11wasm_browserDisplay.display, X11_WASM_EXTENSION_NAME,
	    &majorOpcode, &firstEvent, &firstError) != True) {
	return 0;
    }
    if ((majorOpcode != X11_WASM_EXTENSION_MAJOR_OPCODE)
	    || (firstEvent != 0) || (firstError != 0)) {
	return 0;
    }
    majorOpcode = firstEvent = firstError = -1;
    if (XQueryExtension(&x11wasm_browserDisplay.display,
	    X11_WASM_BIG_REQUESTS_EXTENSION_NAME, &majorOpcode, &firstEvent,
	    &firstError) != True) {
	return 0;
    }
    if ((majorOpcode != X11_WASM_BIG_REQUESTS_MAJOR_OPCODE)
	    || (firstEvent != 0) || (firstError != 0)) {
	return 0;
    }
    majorOpcode = firstEvent = firstError = -1;
    if (XScreenSaverQueryExtension(&x11wasm_browserDisplay.display, &firstEvent,
	    &firstError) != True) {
	return 0;
    }
    if ((firstEvent != X11_WASM_SCREENSAVER_EVENT_BASE)
	    || (firstError != 0)) {
	return 0;
    }
    if (XQueryExtension(&x11wasm_browserDisplay.display, ScreenSaverName,
	    &majorOpcode, &firstEvent, &firstError) != True) {
	return 0;
    }
    if ((majorOpcode != X11_WASM_SCREENSAVER_MAJOR_OPCODE)
	    || (firstEvent != X11_WASM_SCREENSAVER_EVENT_BASE)
	    || (firstError != 0)) {
	return 0;
    }
    if ((XScreenSaverQueryVersion(&x11wasm_browserDisplay.display, &screenSaverMajor,
	    &screenSaverMinor) != True)
	    || (screenSaverMajor != ScreenSaverMajorVersion)
	    || (screenSaverMinor != ScreenSaverMinorVersion)) {
	return 0;
    }
    if (!XQueryExtension(&x11wasm_browserDisplay.display, INAME,
            &majorOpcode, &firstEvent, &firstError)
            || majorOpcode != BROWSER_XI_OPCODE || firstEvent != BROWSER_XI_EVENT
            || firstError != BROWSER_XI_ERROR) {
        goto cleanup;
    }
    XExtensionVersion *xiVersion = XGetExtensionVersion(&x11wasm_browserDisplay.display, INAME);
    int supportsXI13 = xiVersion && xiVersion->present
            && xiVersion->major_version == 1 && xiVersion->minor_version == 3;
    XFree(xiVersion);
    if (!supportsXI13) goto cleanup;
    extensionList = XListExtensions(&x11wasm_browserDisplay.display, &extensionCount);
    if (!XTestQueryExtension(&x11wasm_browserDisplay.display, &firstEvent,
            &firstError, &majorOpcode, &screenSaverMinor)
            || firstEvent || firstError || majorOpcode != XTestMajorVersion
            || screenSaverMinor != XTestMinorVersion || !extensionList
            || extensionCount != (int)x11wasm_browserExtensionCount
            || extensionList[extensionCount] != NULL) goto cleanup;
    for (int i = 0; i < extensionCount; i++) {
        if (!extensionList[i] || strcmp(extensionList[i], x11wasm_browserExtensions[i].name)
                || !XQueryExtension(&x11wasm_browserDisplay.display,
                extensionList[i], &majorOpcode, &firstEvent, &firstError))
            goto cleanup;
        for (int j = 0; j < i; j++) {
            if (!strcmp(extensionList[i], extensionList[j])) goto cleanup;
        }
    }
    XFreeExtensionList(extensionList);
    extensionList = NULL;
    if ((XListHosts(&x11wasm_browserDisplay.display, &hostCount, &hostAccessEnabled)
	    != NULL) || (hostCount != 0) || (hostAccessEnabled != True)) {
	return 0;
    }
    if ((XSetAccessControl(&x11wasm_browserDisplay.display, DisableAccess)
		    != Success)
	    || (XListHosts(&x11wasm_browserDisplay.display, &hostCount,
		    &hostAccessEnabled) != NULL)
	    || (hostCount != 0) || (hostAccessEnabled != False)) {
	goto cleanup;
    }
    if ((XSetAccessControl(&x11wasm_browserDisplay.display, EnableAccess)
		    != Success)
	    || (XListHosts(&x11wasm_browserDisplay.display, &hostCount,
		    &hostAccessEnabled) != NULL)
	    || (hostCount != 0) || (hostAccessEnabled != True)) {
	goto cleanup;
    }
    if ((XDisableAccessControl(&x11wasm_browserDisplay.display) != Success)
	    || (XListHosts(&x11wasm_browserDisplay.display, &hostCount,
		    &hostAccessEnabled) != NULL)
	    || (hostCount != 0) || (hostAccessEnabled != False)) {
	goto cleanup;
    }
    if ((XEnableAccessControl(&x11wasm_browserDisplay.display) != Success)
	    || (XListHosts(&x11wasm_browserDisplay.display, &hostCount,
		    &hostAccessEnabled) != NULL)
	    || (hostCount != 0) || (hostAccessEnabled != True)) {
	goto cleanup;
    }
    if (XAddHost(&x11wasm_browserDisplay.display, &hostAddresses[0]) != Success) {
	goto cleanup;
    }
    hostList = XListHosts(&x11wasm_browserDisplay.display, &hostCount,
	    &hostAccessEnabled);
    if ((hostList == NULL) || (hostCount != 1) || (hostAccessEnabled != True)
	    || (hostList[0].family != FamilyInternet)
	    || (hostList[0].length != (int)sizeof(hostAddressOne))
	    || (memcmp(hostList[0].address, hostAddressOne,
		    sizeof(hostAddressOne)) != 0)) {
	goto cleanup;
    }
    XFree(hostList);
    hostList = NULL;
    if (XAddHost(&x11wasm_browserDisplay.display, &hostAddresses[0]) != Success) {
	goto cleanup;
    }
    hostList = XListHosts(&x11wasm_browserDisplay.display, &hostCount,
	    &hostAccessEnabled);
    if ((hostList == NULL) || (hostCount != 1)) {
	goto cleanup;
    }
    XFree(hostList);
    hostList = NULL;
    if (XAddHosts(&x11wasm_browserDisplay.display, hostAddresses, 2) != Success) {
	goto cleanup;
    }
    hostList = XListHosts(&x11wasm_browserDisplay.display, &hostCount,
	    &hostAccessEnabled);
    if ((hostList == NULL) || (hostCount != 2)
	    || (hostList[1].family != FamilyInternet6)
	    || (hostList[1].length != (int)sizeof(hostAddressTwo))
	    || (memcmp(hostList[1].address, hostAddressTwo,
		    sizeof(hostAddressTwo)) != 0)) {
	goto cleanup;
    }
    XFree(hostList);
    hostList = NULL;
    if (XRemoveHost(&x11wasm_browserDisplay.display, &hostAddresses[0]) != Success) {
	goto cleanup;
    }
    hostList = XListHosts(&x11wasm_browserDisplay.display, &hostCount,
	    &hostAccessEnabled);
    if ((hostList == NULL) || (hostCount != 1)
	    || (hostList[0].family != FamilyInternet6)) {
	goto cleanup;
    }
    XFree(hostList);
    hostList = NULL;
    if ((XRemoveHosts(&x11wasm_browserDisplay.display, hostAddresses, 2) != Success)
	    || (XListHosts(&x11wasm_browserDisplay.display, &hostCount,
		    &hostAccessEnabled) != NULL)
	    || (hostCount != 0) || (hostAccessEnabled != True)) {
	goto cleanup;
    }
    quarkOne = XrmStringToQuark("x11.wasm.context");
    quarkAgain = XrmStringToQuark("x11.wasm.context");
    quarkTwo = XrmPermStringToQuark("x11.wasm.other");
    uniqueQuarkOne = XrmUniqueQuark();
    uniqueQuarkTwo = XrmUniqueQuark();
    stringContext = XStringToContext("x11.wasm.context");
    uniqueContext = XUniqueContext();
    if ((XrmStringToQuark(NULL) != NULLQUARK)
	    || (XrmPermStringToQuark(NULL) != NULLQUARK)
	    || (XrmQuarkToString(NULLQUARK) != NULLSTRING)
	    || (quarkOne == NULLQUARK)
	    || (quarkOne != quarkAgain)
	    || (quarkTwo == NULLQUARK)
	    || (quarkTwo == quarkOne)
	    || (strcmp(XrmQuarkToString(quarkOne), "x11.wasm.context") != 0)
	    || (strcmp(XrmQuarkToString(quarkTwo), "x11.wasm.other") != 0)
	    || (stringContext != (XContext)quarkOne)
	    || (uniqueQuarkOne == NULLQUARK)
	    || (uniqueQuarkTwo == NULLQUARK)
	    || (uniqueQuarkOne == uniqueQuarkTwo)
	    || (uniqueContext == (XContext)uniqueQuarkOne)
	    || (uniqueContext == (XContext)uniqueQuarkTwo)
	    || (XrmQuarkToString(uniqueQuarkOne) != NULLSTRING)
	    || (XrmQuarkToString(99999) != NULLSTRING)) {
	goto cleanup;
    }
    if ((XFindContext(&x11wasm_browserDisplay.display, contextRidOne, contextOne,
	    &contextDataReturn) != XCNOENT)
	    || (XDeleteContext(&x11wasm_browserDisplay.display, contextRidOne,
		    contextOne) != XCNOENT)
	    || (XSaveContext(&x11wasm_browserDisplay.display, contextRidOne,
		    contextOne, contextDataOne) != Success)) {
	goto cleanup;
    }
    contextDataReturn = NULL;
    if ((XFindContext(&x11wasm_browserDisplay.display, contextRidOne, contextOne,
	    &contextDataReturn) != Success)
	    || (contextDataReturn != (XPointer)contextDataOne)
	    || (XFindContext(&x11wasm_browserDisplay.display, contextRidOne, contextTwo,
		    NULL) != XCNOENT)
	    || (XFindContext(&x11wasm_browserDisplay.display, contextRidTwo, contextOne,
		    NULL) != XCNOENT)) {
	goto cleanup;
    }
    if ((XSaveContext(&x11wasm_browserDisplay.display, contextRidOne, contextOne,
	    contextDataTwo) != Success)
	    || (XSaveContext(&x11wasm_browserDisplay.display, contextRidOne,
		    contextTwo, contextDataOne) != Success)
	    || (XSaveContext(&x11wasm_browserDisplay.display, contextRidTwo,
		    contextOne, contextDataOne) != Success)) {
	goto cleanup;
    }
    contextDataReturn = NULL;
    if ((XFindContext(&x11wasm_browserDisplay.display, contextRidOne, contextOne,
	    &contextDataReturn) != Success)
	    || (contextDataReturn != (XPointer)contextDataTwo)
	    || (XFindContext(&x11wasm_browserDisplay.display, contextRidOne, contextTwo,
		    NULL) != Success)
	    || (XFindContext(&x11wasm_browserDisplay.display, contextRidTwo, contextOne,
		    NULL) != Success)
	    || (XDeleteContext(&x11wasm_browserDisplay.display, contextRidOne,
		    contextOne) != Success)
	    || (XFindContext(&x11wasm_browserDisplay.display, contextRidOne, contextOne,
		    NULL) != XCNOENT)
	    || (XDeleteContext(&x11wasm_browserDisplay.display, contextRidOne,
		    contextOne) != XCNOENT)) {
	goto cleanup;
    }
    contextDataReturn = NULL;
    if ((XSaveContext(&x11wasm_browserDisplay.display, contextRidOne, contextOne,
	    contextDataOne) != Success)
	    || (XFindContext(&x11wasm_browserDisplay.display, contextRidOne, contextOne,
		    &contextDataReturn) != Success)
	    || (contextDataReturn != (XPointer)contextDataOne)
	    || (XDeleteContext(&x11wasm_browserDisplay.display, contextRidOne,
		    contextOne) != Success)
	    || (XFindContext(&x11wasm_browserDisplay.display, contextRidOne, contextOne,
		    NULL) != XCNOENT)) {
	goto cleanup;
    }
    geometryX = 1;
    geometryY = 2;
    parsedWidth = 3;
    parsedHeight = 4;
    geometryMask = XParseGeometry("=80x24+300-49", &geometryX, &geometryY,
	    &parsedWidth, &parsedHeight);
    if ((geometryMask != (XValue | YValue | WidthValue | HeightValue
		    | YNegative))
	    || (geometryX != 300) || (geometryY != -49)
	    || (parsedWidth != 80) || (parsedHeight != 24)) {
	goto cleanup;
    }
    geometryMask = XParseGeometry("-0-0", &geometryX, &geometryY,
	    &parsedWidth, &parsedHeight);
    if ((geometryMask != (XValue | YValue | XNegative | YNegative))
	    || (geometryX != 0) || (geometryY != 0)
	    || (parsedWidth != 80) || (parsedHeight != 24)) {
	goto cleanup;
    }
    geometryX = 7;
    geometryY = 8;
    parsedWidth = 9;
    parsedHeight = 10;
    geometryMask = XParseGeometry("bad", &geometryX, &geometryY,
	    &parsedWidth, &parsedHeight);
    if ((geometryMask != NoValue) || (geometryX != 7) || (geometryY != 8)
	    || (parsedWidth != 9) || (parsedHeight != 10)) {
	goto cleanup;
    }
    geometryX = 11;
    geometryY = 12;
    parsedWidth = 13;
    parsedHeight = 14;
    geometryMask = XParseGeometry("5x-10", &geometryX, &geometryY,
	    &parsedWidth, &parsedHeight);
    if ((geometryMask != NoValue) || (geometryX != 11) || (geometryY != 12)
	    || (parsedWidth != 13) || (parsedHeight != 14)) {
	goto cleanup;
    }
    geometryMask = XParseGeometry("5x+10", &geometryX, &geometryY,
	    &parsedWidth, &parsedHeight);
    if ((geometryMask != NoValue) || (geometryX != 11) || (geometryY != 12)
	    || (parsedWidth != 13) || (parsedHeight != 14)) {
	goto cleanup;
    }

    memset(&geometryHints, 0, sizeof(geometryHints));
    geometryMask = XWMGeometry(&x11wasm_browserDisplay.display,
	    DefaultScreen(&x11wasm_browserDisplay.display), "80x24+10-20", NULL, 2,
	    &geometryHints, &geometryX, &geometryY, &geometryWidth,
	    &geometryHeight, &geometryGravity);
    if ((geometryMask != (XValue | YValue | WidthValue | HeightValue
		    | YNegative))
	    || (geometryX != 10)
	    || (geometryY != (DisplayHeight(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)) - 20 - 24 - 4))
	    || (geometryWidth != 80) || (geometryHeight != 24)
	    || (geometryGravity != SouthWestGravity)) {
	goto cleanup;
    }

    memset(&geometryHints, 0, sizeof(geometryHints));
    geometryHints.flags = PBaseSize | PResizeInc | PMinSize | PMaxSize;
    geometryHints.base_width = 10;
    geometryHints.base_height = 20;
    geometryHints.width_inc = 5;
    geometryHints.height_inc = 10;
    geometryHints.min_width = 15;
    geometryHints.min_height = 25;
    geometryHints.max_width = 70;
    geometryHints.max_height = 90;
    geometryMask = XWMGeometry(&x11wasm_browserDisplay.display,
	    DefaultScreen(&x11wasm_browserDisplay.display), "4x3-10+12",
	    "9x9+1-2", 1, &geometryHints, &geometryX, &geometryY,
	    &geometryWidth, &geometryHeight, &geometryGravity);
    if ((geometryMask != (XValue | YValue | WidthValue | HeightValue
		    | XNegative))
	    || (geometryX != (DisplayWidth(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)) - 10 - 30 - 2))
	    || (geometryY != 12) || (geometryWidth != 30)
	    || (geometryHeight != 50)
	    || (geometryGravity != NorthEastGravity)) {
	goto cleanup;
    }

    memset(&geometryHints, 0, sizeof(geometryHints));
    geometryHints.flags = PMinSize | PResizeInc;
    geometryHints.min_width = 20;
    geometryHints.min_height = 30;
    geometryHints.width_inc = 2;
    geometryHints.height_inc = 3;
    geometryMask = XWMGeometry(&x11wasm_browserDisplay.display,
	    DefaultScreen(&x11wasm_browserDisplay.display), NULL, "8x6-4-5", 3,
	    &geometryHints, &geometryX, &geometryY, &geometryWidth,
	    &geometryHeight, &geometryGravity);
    if ((geometryMask != (XNegative | YNegative))
	    || (geometryX != (DisplayWidth(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)) - 4 - 36 - 6))
	    || (geometryY != (DisplayHeight(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)) - 5 - 48 - 6))
	    || (geometryWidth != 36) || (geometryHeight != 48)
	    || (geometryGravity != SouthEastGravity)) {
	goto cleanup;
    }

    memset(&geometryHints, 0, sizeof(geometryHints));
    geometryHints.flags = PResizeInc | PMaxSize;
    geometryHints.width_inc = 10;
    geometryHints.height_inc = 10;
    geometryHints.max_width = 50;
    geometryHints.max_height = 60;
    geometryMask = XWMGeometry(&x11wasm_browserDisplay.display,
	    DefaultScreen(&x11wasm_browserDisplay.display), "9x9", NULL, 0,
	    &geometryHints, &geometryX, &geometryY, &geometryWidth,
	    &geometryHeight, &geometryGravity);
    if ((geometryMask != (WidthValue | HeightValue))
	    || (geometryX != 0) || (geometryY != 0)
	    || (geometryWidth != 50) || (geometryHeight != 60)
	    || (geometryGravity != NorthWestGravity)) {
	goto cleanup;
    }
    keyboardMappingKeycode = XKeysymToKeycode(&x11wasm_browserDisplay.display, XK_a);
    keyboardMapping = XGetKeyboardMapping(&x11wasm_browserDisplay.display,
	    keyboardMappingKeycode, 1, &keysymsPerKeycode);
    if ((keyboardMapping == NULL) || (keysymsPerKeycode < 2)
	    || (keyboardMapping[0] != XK_a)
	    || (keyboardMapping[1] != XK_A)) {
	goto cleanup;
    }
    XFree(keyboardMapping);
    keyboardMapping = NULL;
    lookupEvent.keycode = keyboardMappingKeycode;
    if ((XKeycodeToKeysym(&x11wasm_browserDisplay.display, keyboardMappingKeycode, -1)
		!= NoSymbol)
	    || (XKeycodeToKeysym(&x11wasm_browserDisplay.display,
		    keyboardMappingKeycode, X11_WASM_KEYSYMS_PER_KEYCODE)
		!= NoSymbol)
	    || (XLookupKeysym(&lookupEvent, -1) != NoSymbol)
	    || (XLookupKeysym(&lookupEvent, X11_WASM_KEYSYMS_PER_KEYCODE)
		!= NoSymbol)
	    || (XkbKeycodeToKeysym(&x11wasm_browserDisplay.display,
		    keyboardMappingKeycode, 0, 0) != XK_a)
	    || (XkbKeycodeToKeysym(&x11wasm_browserDisplay.display,
		    keyboardMappingKeycode, 0, 1) != XK_A)
	    || (XkbKeycodeToKeysym(&x11wasm_browserDisplay.display,
		    keyboardMappingKeycode, 1, 0) != NoSymbol)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    oldKeyboardMapSerial = x11wasm_browserDisplay.keyboardMapSerial;
    if ((XChangeKeyboardMapping(&x11wasm_browserDisplay.display,
		    changedMappingKeycode, 2, changedKeyboardMapping, 1)
		    != Success)
	    || (x11wasm_browserDisplay.keyboardMapSerial <= oldKeyboardMapSerial)) {
	goto cleanup;
    }
    memset(&mappingNotifyEvent, 0, sizeof(mappingNotifyEvent));
    if ((XNextEvent(&x11wasm_browserDisplay.display, &mappingNotifyEvent) != Success)
	    || (mappingNotifyEvent.type != MappingNotify)
	    || (mappingNotifyEvent.xmapping.request != MappingKeyboard)
	    || (mappingNotifyEvent.xmapping.first_keycode
		    != changedMappingKeycode)
	    || (mappingNotifyEvent.xmapping.count != 1)
	    || (XEventsQueued(&x11wasm_browserDisplay.display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    keyboardMapping = XGetKeyboardMapping(&x11wasm_browserDisplay.display,
	    changedMappingKeycode, 1, &keysymsPerKeycode);
    lookupEvent.keycode = changedMappingKeycode;
    if ((keyboardMapping == NULL) || (keysymsPerKeycode < 2)
	    || (keyboardMapping[0] != XK_F13)
	    || (keyboardMapping[1] != XK_F14)
	    || (XKeycodeToKeysym(&x11wasm_browserDisplay.display,
		    changedMappingKeycode, 0) != XK_F13)
	    || (XKeycodeToKeysym(&x11wasm_browserDisplay.display,
		    changedMappingKeycode, 1) != XK_F14)
	    || (XLookupKeysym(&lookupEvent, 0) != XK_F13)
	    || (XLookupKeysym(&lookupEvent, 1) != XK_F14)
	    || (XKeysymToKeycode(&x11wasm_browserDisplay.display, XK_F13)
		    != changedMappingKeycode)) {
	goto cleanup;
    }
    XFree(keyboardMapping);
    keyboardMapping = NULL;
    unicodeSnowmanKeycode = XKeysymToKeycode(&x11wasm_browserDisplay.display,
	    unicodeSnowman);
    keyboardMapping = XGetKeyboardMapping(&x11wasm_browserDisplay.display,
	    unicodeSnowmanKeycode, 1, &keysymsPerKeycode);
    if ((unicodeSnowmanKeycode == 0) || (keyboardMapping == NULL)
	    || (keysymsPerKeycode < 1)
	    || (keyboardMapping[0] != unicodeSnowman)) {
	goto cleanup;
    }
    XFree(keyboardMapping);
    keyboardMapping = NULL;
    oldKeyboardMapSerial = x11wasm_browserDisplay.keyboardMapSerial;
    mappingEvent.request = MappingKeyboard;
    mappingEvent.first_keycode = unicodeSnowmanKeycode;
    mappingEvent.count = 1;
    if ((XRefreshKeyboardMapping(&mappingEvent) != Success)
	    || (x11wasm_browserDisplay.keyboardMapSerial <= oldKeyboardMapSerial)
	    || (XKeycodeToKeysym(&x11wasm_browserDisplay.display,
		    unicodeSnowmanKeycode, 0) == unicodeSnowman)) {
	goto cleanup;
    }
    unicodeSnowmanKeycode = XKeysymToKeycode(&x11wasm_browserDisplay.display,
	    unicodeSnowman);
    keyboardMapping = XGetKeyboardMapping(&x11wasm_browserDisplay.display,
	    unicodeSnowmanKeycode, 1, &keysymsPerKeycode);
    if ((unicodeSnowmanKeycode == 0) || (keyboardMapping == NULL)
	    || (keysymsPerKeycode < 1)
	    || (keyboardMapping[0] != unicodeSnowman)) {
	goto cleanup;
    }
    XFree(keyboardMapping);
    keyboardMapping = NULL;
    if ((XStringToKeysym("U2603") != unicodeSnowman)
	    || (XKeysymToString(unicodeSnowman) == NULL)
	    || (strcmp(XKeysymToString(unicodeSnowman), "U2603") != 0)
	    || (XStringToKeysym("U0001F600")
		!= (KeySym)(X11_WASM_UNICODE_KEYSYM_BASE | 0x1f600U))
	    || (strcmp(XKeysymToString((KeySym)(X11_WASM_UNICODE_KEYSYM_BASE
		    | 0x1f600U)), "U0001F600") != 0)
	    || (XStringToKeysym("U00E9") != (KeySym)0x00e9U)
	    || (XStringToKeysym("eacute") != (KeySym)0x00e9U)
	    || (strcmp(XKeysymToString((KeySym)0x00e9U), "eacute") != 0)
	    || (XStringToKeysym("adiaeresis") != (KeySym)0x00e4U)
	    || (strcmp(XKeysymToString((KeySym)0x00e4U), "adiaeresis") != 0)
	    || (XStringToKeysym("dead_acute") != (KeySym)0xfe51U)
	    || (strcmp(XKeysymToString((KeySym)0xfe51U), "dead_acute") != 0)
	    || (XStringToKeysym("XF86AudioRaiseVolume")
		    != (KeySym)0x1008ff13UL)
	    || (strcmp(XKeysymToString((KeySym)0x1008ff13UL),
		    "XF86AudioRaiseVolume") != 0)
	    || (XStringToKeysym("U0021") != XK_exclam)
	    || (strcmp(XKeysymToString(XK_exclam), "exclam") != 0)
	    || (XStringToKeysym("U0001") != NoSymbol)
	    || (XStringToKeysym("U007F") != NoSymbol)
	    || (XStringToKeysym("U00110000") != NoSymbol)
	    || (XStringToKeysym("0x1008ffff") != (KeySym)0x1008ffffUL)
	    || (XStringToKeysym("0x") != NoSymbol)
	    || (XStringToKeysym("0x100000000") != NoSymbol)) {
	goto cleanup;
    }
    XConvertCase(XK_A, &lowerKeySym, &upperKeySym);
    if ((lowerKeySym != XK_a) || (upperKeySym != XK_A)) {
	goto cleanup;
    }
    XConvertCase(XK_z, &lowerKeySym, &upperKeySym);
    if ((lowerKeySym != XK_z) || (upperKeySym != XK_Z)) {
	goto cleanup;
    }
    XConvertCase(XK_Eacute, &lowerKeySym, &upperKeySym);
    if ((lowerKeySym != XK_eacute) || (upperKeySym != XK_Eacute)) {
	goto cleanup;
    }
    XConvertCase(XK_oslash, &lowerKeySym, &upperKeySym);
    if ((lowerKeySym != XK_oslash) || (upperKeySym != XK_Oslash)) {
	goto cleanup;
    }
    XConvertCase(XK_THORN, &lowerKeySym, &upperKeySym);
    if ((lowerKeySym != XK_thorn) || (upperKeySym != XK_THORN)) {
	goto cleanup;
    }
    XConvertCase(XK_multiply, &lowerKeySym, &upperKeySym);
    if ((lowerKeySym != XK_multiply) || (upperKeySym != XK_multiply)) {
	goto cleanup;
    }
    upperKeySym = NoSymbol;
    XConvertCase(XK_B, NULL, &upperKeySym);
    if (upperKeySym != XK_B) {
	goto cleanup;
    }
    lowerKeySym = NoSymbol;
    XConvertCase(XK_b, &lowerKeySym, NULL);
    if (lowerKeySym != XK_b) {
	goto cleanup;
    }
    image16 = XCreateImage(&x11wasm_browserDisplay.display, &visual16, 16, ZPixmap, 0,
	    (char *)image16Data, 3, 1, 32, 0);
    invalidFormatImage = XCreateImage(&x11wasm_browserDisplay.display,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 24, 99, 0, NULL,
	    1, 1, 32, 0);
    invalidDepthImage = XCreateImage(&x11wasm_browserDisplay.display,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 0, ZPixmap, 0, NULL,
	    1, 1, 32, 0);
    invalidXYBitmapDepthImage = XCreateImage(&x11wasm_browserDisplay.display,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 8, XYBitmap, 0, NULL,
	    1, 1, 32, 0);
    invalidOffsetImage = XCreateImage(&x11wasm_browserDisplay.display,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 1, XYBitmap, -1, NULL,
	    1, 1, 32, 0);
    invalidBitmapPadImage = XCreateImage(&x11wasm_browserDisplay.display,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 24, ZPixmap, 0, NULL,
	    1, 1, 24, 0);
    shortStrideImage = XCreateImage(&x11wasm_browserDisplay.display,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 16, ZPixmap, 0, NULL,
	    3, 1, 32, 2);
    bitmapImage = XCreateImage(&x11wasm_browserDisplay.display,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 1, XYBitmap, 0,
	    (char *)bitmapImageData, 17, 1, 32, 0);
    if ((image16 == NULL) || (invalidFormatImage != NULL)
	    || (invalidDepthImage != NULL)
	    || (invalidXYBitmapDepthImage != NULL)
	    || (invalidOffsetImage != NULL)
	    || (invalidBitmapPadImage != NULL)
	    || (shortStrideImage != NULL)
	    || (bitmapImage == NULL)
	    || (image16->bits_per_pixel != 16)
	    || (image16->bytes_per_line != 8)
	    || (image16->red_mask != 0xf800)
	    || (image16->green_mask != 0x07e0)
	    || (image16->blue_mask != 0x001f)
	    || (bitmapImage->bits_per_pixel != 1)
	    || (bitmapImage->bytes_per_line != 4)
	    || (XPutPixel(image16, 0, 0, 0xf800UL) == 0)
	    || (XPutPixel(image16, 1, 0, 0x07e0UL) == 0)
	    || (XPutPixel(image16, 2, 0, 0x001fUL) == 0)
	    || (XPutPixel(bitmapImage, 16, 0, 1UL) == 0)
	    || (XGetPixel(image16, 0, 0) != 0xf800UL)
	    || (XGetPixel(image16, 1, 0) != 0x07e0UL)
	    || (XGetPixel(image16, 2, 0) != 0x001fUL)
	    || (XGetPixel(bitmapImage, 16, 0) != 1UL)
	    || (bitmapImageData[2] != 1U)) {
	goto cleanup;
    }
    memset(stackImageData, 0, sizeof(stackImageData));
    memset(&stackImage, 0, sizeof(stackImage));
    stackImage.width = 2;
    stackImage.height = 1;
    stackImage.format = ZPixmap;
    stackImage.data = (char *)stackImageData;
    stackImage.byte_order = LSBFirst;
    stackImage.bitmap_bit_order = LSBFirst;
    stackImage.depth = DefaultDepth(&x11wasm_browserDisplay.display,
	    DefaultScreen(&x11wasm_browserDisplay.display));
    memset(&invalidStackImage, 0, sizeof(invalidStackImage));
    invalidStackImage.width = 2;
    invalidStackImage.height = 1;
    invalidStackImage.format = XYBitmap;
    invalidStackImage.depth = 8;
    invalidStackImage.byte_order = LSBFirst;
    invalidStackImage.bitmap_bit_order = LSBFirst;
    memset(&invalidBitsImage, 0, sizeof(invalidBitsImage));
    invalidBitsImage.width = 2;
    invalidBitsImage.height = 1;
    invalidBitsImage.format = ZPixmap;
    invalidBitsImage.depth = 8;
    invalidBitsImage.bits_per_pixel = 7;
    invalidBitsImage.byte_order = LSBFirst;
    invalidBitsImage.bitmap_bit_order = LSBFirst;
    if ((XInitImage(NULL) != 0) || (XInitImage(&invalidStackImage) != 0)
	    || (XInitImage(&invalidBitsImage) != 0)
	    || (XInitImage(&stackImage) == 0)
	    || (stackImage.bits_per_pixel != BrowserImageBitsPerPixel(
		    (unsigned int)stackImage.depth))
	    || (stackImage.bytes_per_line != BrowserImageBytesPerLine(
		    2U, stackImage.bits_per_pixel, stackImage.bitmap_pad))
	    || (stackImage.f.get_pixel == NULL)) {
	goto cleanup;
    }
    memset(&stackImage.f, 0, sizeof(stackImage.f));
    if ((_XInitImageFuncPtrs(NULL) != Success)
	    || (_XInitImageFuncPtrs(&stackImage) != Success)
	    || (stackImage.f.get_pixel == NULL)
	    || (XPutPixel(&stackImage, 0, 0, 0x123456UL) == 0)
	    || (XPutPixel(&stackImage, 1, 0, 0xabcdefUL) == 0)
	    || (XGetPixel(&stackImage, 0, 0) != 0x123456UL)
	    || (XGetPixel(&stackImage, 1, 0) != 0xabcdefUL)) {
	goto cleanup;
    }
    stackImagePixmap = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 2, 1,
	    (unsigned int)stackImage.depth);
    if ((stackImagePixmap == None)
	    || (XPutImage(&x11wasm_browserDisplay.display, stackImagePixmap, NULL,
		    &stackImage, 0, 0, 0, 0, 2, 1) != Success)) {
	goto cleanup;
    }
    stackImageReadback = XGetImage(&x11wasm_browserDisplay.display, stackImagePixmap,
	    0, 0, 2, 1, AllPlanes, ZPixmap);
    if ((stackImageReadback == NULL)
	    || (XGetPixel(stackImageReadback, 0, 0) != 0x123456UL)
	    || (XGetPixel(stackImageReadback, 1, 0) != 0xabcdefUL)) {
	goto cleanup;
    }
    subImage16 = XSubImage(image16, 1, 0, 2, 1);
    subBitmapImage = XSubImage(bitmapImage, 16, 0, 1, 1);
    if ((subImage16 == NULL) || (subBitmapImage == NULL)
	    || (subImage16->width != 2) || (subImage16->height != 1)
	    || (subImage16->bits_per_pixel != 16)
	    || (subBitmapImage->width != 1) || (subBitmapImage->height != 1)
	    || (subBitmapImage->bits_per_pixel != 1)
	    || (XGetPixel(subImage16, 0, 0) != 0x07e0UL)
	    || (XGetPixel(subImage16, 1, 0) != 0x001fUL)
	    || (XGetPixel(subBitmapImage, 0, 0) != 1UL)
	    || (XAddPixel(subImage16, 1) != Success)
	    || (XAddPixel(subBitmapImage, 1) != Success)
	    || (XGetPixel(subImage16, 0, 0) != 0x07e1UL)
	    || (XGetPixel(subImage16, 1, 0) != 0x0020UL)
	    || (XGetPixel(subBitmapImage, 0, 0) != 0UL)) {
	goto cleanup;
    }
    (void)XDestroyImage(subImage16);
    subImage16 = NULL;
    (void)XDestroyImage(subBitmapImage);
    subBitmapImage = NULL;
    memset(image16Data, 0, sizeof(image16Data));
    image16->byte_order = MSBFirst;
    image16->xoffset = 1;
    memset(bitmapImageData, 0, sizeof(bitmapImageData));
    memset(xyPixmapData, 0, sizeof(xyPixmapData));
    bitmapImage->bitmap_bit_order = MSBFirst;
    bitmapImage->xoffset = 1;
    if ((XPutPixel(image16, 0, 0, 0x1234UL) == 0)
	    || (XGetPixel(image16, 0, 0) != 0x1234UL)
	    || (image16Data[0] != 0x12U)
	    || (image16Data[1] != 0x34U)
	    || (XPutPixel(bitmapImage, 0, 0, 1UL) == 0)
	    || (XGetPixel(bitmapImage, 0, 0) != 1UL)
	    || (bitmapImageData[3] != 0x40U)) {
	goto cleanup;
    }
    if (!XInitImage(&nibbleImage) || nibbleImage.bytes_per_line != 2
            || XGetPixel(&nibbleImage, 0, 0) != 0xa
            || XGetPixel(&nibbleImage, 1, 0) != 0xb
            || !XPutPixel(&nibbleImage, 2, 0, 1) || nibbleData[1] != 0x1d) {
        goto cleanup;
    }
    nibbleImage.byte_order = LSBFirst;
    if (XGetPixel(&nibbleImage, 0, 0) != 0xb
            || XGetPixel(&nibbleImage, 1, 0) != 0xa
            || !XPutPixel(&nibbleImage, 2, 0, 2) || nibbleData[1] != 0x12) {
        goto cleanup;
    }
    xyPixmapImage = XCreateImage(&x11wasm_browserDisplay.display,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 3, XYPixmap, 0,
	    (char *)xyPixmapData, 3, 1, 8, 0);
    if ((xyPixmapImage == NULL)
	    || (xyPixmapImage->bits_per_pixel != 1)
	    || (xyPixmapImage->bytes_per_line != 1)
	    || (XPutPixel(xyPixmapImage, 0, 0, 5UL) == 0)
	    || (XPutPixel(xyPixmapImage, 1, 0, 2UL) == 0)
	    || (XPutPixel(xyPixmapImage, 2, 0, 7UL) == 0)
	    || (XGetPixel(xyPixmapImage, 0, 0) != 5UL)
	    || (XGetPixel(xyPixmapImage, 1, 0) != 2UL)
	    || (XGetPixel(xyPixmapImage, 2, 0) != 7UL)
	    || (xyPixmapData[0] != 0x05U)
	    || (xyPixmapData[1] != 0x06U)
	    || (xyPixmapData[2] != 0x05U)) {
	goto cleanup;
    }
    subXYPixmapImage = XSubImage(xyPixmapImage, 1, 0, 2, 1);
    if ((subXYPixmapImage == NULL)
	    || (subXYPixmapImage->format != XYPixmap)
	    || (subXYPixmapImage->bits_per_pixel != 1)
	    || (XGetPixel(subXYPixmapImage, 0, 0) != 2UL)
	    || (XGetPixel(subXYPixmapImage, 1, 0) != 7UL)) {
	goto cleanup;
    }
    xyBitmapData[0] = 0x01U;
    xyBitmapPixmap = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 2, 1,
	    (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)));
    xyBitmapGC = (xyBitmapPixmap != None)
	    ? XCreateGC(&x11wasm_browserDisplay.display, xyBitmapPixmap, 0, NULL)
	    : NULL;
    xyBitmapImage = XCreateImage(&x11wasm_browserDisplay.display,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 1, XYBitmap, 0,
	    (char *)xyBitmapData, 2, 1, 8, 1);
    if ((xyBitmapPixmap == None) || (xyBitmapGC == NULL)
	    || (xyBitmapImage == NULL)
	    || (XSetForeground(&x11wasm_browserDisplay.display, xyBitmapGC, 0xff0000UL)
		    != Success)
	    || (XSetBackground(&x11wasm_browserDisplay.display, xyBitmapGC, 0x0000ffUL)
		    != Success)
	    || (XPutImage(&x11wasm_browserDisplay.display, xyBitmapPixmap, xyBitmapGC,
		    xyBitmapImage, 0, 0, 0, 0, 2, 1) != Success)) {
	goto cleanup;
    }
    xyBitmapReadback = XGetImage(&x11wasm_browserDisplay.display, xyBitmapPixmap,
	    0, 0, 2, 1, AllPlanes, ZPixmap);
    if ((xyBitmapReadback == NULL)
	    || (XGetPixel(xyBitmapReadback, 0, 0) != 0xff0000UL)
	    || (XGetPixel(xyBitmapReadback, 1, 0) != 0x0000ffUL)) {
	goto cleanup;
    }
    xyPixmapReadback = XGetImage(&x11wasm_browserDisplay.display, xyBitmapPixmap,
	    0, 0, 2, 1, AllPlanes, XYPixmap);
    if ((xyPixmapReadback == NULL)
	    || (xyPixmapReadback->format != XYPixmap)
	    || (xyPixmapReadback->bits_per_pixel != 1)
	    || (XGetPixel(xyPixmapReadback, 0, 0) != 0xff0000UL)
	    || (XGetPixel(xyPixmapReadback, 1, 0) != 0x0000ffUL)) {
	goto cleanup;
    }
    xyPixmapWindow = XCreateSimpleWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 2, 1, 0, 0UL, 0UL);
    xyPixmapWindowGC = (xyPixmapWindow != None)
	    ? XCreateGC(&x11wasm_browserDisplay.display, xyPixmapWindow, 0, NULL)
	    : NULL;
    if ((xyPixmapWindow == None) || (xyPixmapWindowGC == NULL)
	    || (XMapWindow(&x11wasm_browserDisplay.display, xyPixmapWindow) != Success)
	    || (XSetForeground(&x11wasm_browserDisplay.display, xyPixmapWindowGC,
		    0x123456UL) != Success)
	    || (XSetBackground(&x11wasm_browserDisplay.display, xyPixmapWindowGC,
		    0xabcdefUL) != Success)
	    || (XPutImage(&x11wasm_browserDisplay.display, xyPixmapWindow,
		    xyPixmapWindowGC, xyBitmapImage, 0, 0, 0, 0, 2, 1)
		    != Success)) {
	goto cleanup;
    }
    xyPixmapWindowReadback = XGetImage(&x11wasm_browserDisplay.display, xyPixmapWindow,
	    0, 0, 2, 1, AllPlanes, XYPixmap);
    if ((xyPixmapWindowReadback == NULL)
	    || (xyPixmapWindowReadback->format != XYPixmap)
	    || (XGetPixel(xyPixmapWindowReadback, 0, 0) != 0x123456UL)
	    || (XGetPixel(xyPixmapWindowReadback, 1, 0) != 0xabcdefUL)) {
	goto cleanup;
    }
    if (XPutImage(&x11wasm_browserDisplay.display, xyPixmapWindow, xyPixmapWindowGC,
	    xyPixmapReadback, 0, 0, 0, 0, 2, 1) != Success) {
	goto cleanup;
    }
    (void)XDestroyImage(xyPixmapWindowReadback);
    xyPixmapWindowReadback = NULL;
    xyPixmapWindowReadback = XGetImage(&x11wasm_browserDisplay.display, xyPixmapWindow,
	    0, 0, 2, 1, AllPlanes, ZPixmap);
    if ((xyPixmapWindowReadback == NULL)
	    || (XGetPixel(xyPixmapWindowReadback, 0, 0) != 0xff0000UL)
	    || (XGetPixel(xyPixmapWindowReadback, 1, 0) != 0x0000ffUL)) {
	goto cleanup;
    }
    if ((XSetForeground(&x11wasm_browserDisplay.display, xyBitmapGC, 0xaabbccUL)
	    != Success)
	    || (XSetBackground(&x11wasm_browserDisplay.display, xyBitmapGC, 0x445566UL)
		    != Success)
	    || (XSetPlaneMask(&x11wasm_browserDisplay.display, xyBitmapGC, 0x00ff00UL)
		    != Success)
	    || (XPutImage(&x11wasm_browserDisplay.display, xyBitmapPixmap, xyBitmapGC,
		    xyBitmapImage, 0, 0, 0, 0, 2, 1) != Success)) {
	goto cleanup;
    }
    (void)XDestroyImage(xyBitmapReadback);
    xyBitmapReadback = NULL;
    xyBitmapReadback = XGetImage(&x11wasm_browserDisplay.display, xyBitmapPixmap,
	    0, 0, 2, 1, AllPlanes, ZPixmap);
    if ((xyBitmapReadback == NULL)
	    || (XGetPixel(xyBitmapReadback, 0, 0) != 0xffbb00UL)
	    || (XGetPixel(xyBitmapReadback, 1, 0) != 0x0055ffUL)) {
	goto cleanup;
    }
    (void)XDestroyImage(xyPixmapReadback);
    xyPixmapReadback = NULL;
    xyPixmapReadback = XGetImage(&x11wasm_browserDisplay.display, xyBitmapPixmap,
	    0, 0, 2, 1, 0x00ff00UL, XYPixmap);
    if ((xyPixmapReadback == NULL)
	    || (xyPixmapReadback->depth != 8)
	    || (XGetPixel(xyPixmapReadback, 0, 0) != 0xbbUL)
	    || (XGetPixel(xyPixmapReadback, 1, 0) != 0x55UL)) {
	goto cleanup;
    }
    if ((XSetForeground(&x11wasm_browserDisplay.display, xyBitmapGC, 0xff0000UL)
	    != Success)
	    || (XSetBackground(&x11wasm_browserDisplay.display, xyBitmapGC, 0x0000ffUL)
		    != Success)
	    || (XSetPlaneMask(&x11wasm_browserDisplay.display, xyBitmapGC, AllPlanes)
		    != Success)
	    || (XPutImage(&x11wasm_browserDisplay.display, xyBitmapPixmap, xyBitmapGC,
		    xyBitmapImage, 0, 0, 0, 0, 2, 1) != Success)) {
	goto cleanup;
    }
    (void)XDestroyImage(xyBitmapReadback);
    xyBitmapReadback = NULL;
    xyBitmapReadback = XGetImage(&x11wasm_browserDisplay.display, xyBitmapPixmap,
	    0, 0, 2, 1, AllPlanes, ZPixmap);
    if ((xyBitmapReadback == NULL)
	    || (XGetPixel(xyBitmapReadback, 0, 0) != 0xff0000UL)
	    || (XGetPixel(xyBitmapReadback, 1, 0) != 0x0000ffUL)) {
	goto cleanup;
    }
    (void)XDestroyImage(xyPixmapReadback);
    xyPixmapReadback = NULL;
    xyPixmapReadback = XGetImage(&x11wasm_browserDisplay.display, xyBitmapPixmap,
	    0, 0, 2, 1, 1UL, XYPixmap);
    if ((xyPixmapReadback == NULL)
	    || (xyPixmapReadback->depth != 1)
	    || (XGetPixel(xyPixmapReadback, 0, 0) != 0UL)
	    || (XGetPixel(xyPixmapReadback, 1, 0) != 1UL)) {
	goto cleanup;
    }
    (void)XDestroyImage(xyPixmapReadback);
    xyPixmapReadback = NULL;
    xyPixmapReadback = XGetImage(&x11wasm_browserDisplay.display, xyBitmapPixmap,
	    0, 0, 2, 1, 0UL, XYPixmap);
    if (xyPixmapReadback != NULL) {
	goto cleanup;
    }
    xyBitmapSubImage = XCreateImage(&x11wasm_browserDisplay.display,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)),
	    (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), ZPixmap, 0,
	    (char *)xyBitmapSubImageData, 2, 1, 32, 0);
    if ((xyBitmapSubImage == NULL)
	    || (XGetSubImage(&x11wasm_browserDisplay.display,
		    (Drawable)xyBitmapPixmap, 0, 0, 2, 1, AllPlanes,
		    ZPixmap, xyBitmapSubImage, 0, 0) != xyBitmapSubImage)
	    || (XGetPixel(xyBitmapSubImage, 0, 0) != 0xff0000UL)
	    || (XGetPixel(xyBitmapSubImage, 1, 0) != 0x0000ffUL)) {
	goto cleanup;
    }
    bitmapDataPixmap = XCreatePixmapFromBitmapData(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, (char *)xyBitmapData, 2, 1,
	    0x0a0b0cUL, 0x010203UL,
	    (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)));
    if (bitmapDataPixmap == None) {
	goto cleanup;
    }
    bitmapDataReadback = XGetImage(&x11wasm_browserDisplay.display, bitmapDataPixmap,
	    0, 0, 2, 1, AllPlanes, ZPixmap);
    if ((bitmapDataReadback == NULL)
	    || (XGetPixel(bitmapDataReadback, 0, 0) != 0x0a0b0cUL)
	    || (XGetPixel(bitmapDataReadback, 1, 0) != 0x010203UL)) {
	goto cleanup;
    }
    copyGCValues.graphics_exposures = False;
    if (XChangeGC(&x11wasm_browserDisplay.display, xyBitmapGC,
	    GCGraphicsExposures, &copyGCValues) != Success) {
	goto cleanup;
    }
    (void)XDestroyImage(xyBitmapReadback);
    xyBitmapReadback = NULL;
    if (XCopyArea(&x11wasm_browserDisplay.display, (Drawable)xyBitmapPixmap,
	    (Drawable)xyBitmapPixmap, xyBitmapGC, 0, 0, 1, 1, 1, 0)
	    != Success) {
	goto cleanup;
    }
    xyBitmapReadback = XGetImage(&x11wasm_browserDisplay.display, xyBitmapPixmap,
	    0, 0, 2, 1, AllPlanes, ZPixmap);
    if ((xyBitmapReadback == NULL)
	    || (XGetPixel(xyBitmapReadback, 0, 0) != 0xff0000UL)
	    || (XGetPixel(xyBitmapReadback, 1, 0) != 0xff0000UL)) {
	goto cleanup;
    }
    if ((XSetForeground(&x11wasm_browserDisplay.display, xyBitmapGC, 0x112233UL)
	    != Success)
	    || (XSetBackground(&x11wasm_browserDisplay.display, xyBitmapGC, 0x445566UL)
		    != Success)
	    || (XPutImage(&x11wasm_browserDisplay.display, xyBitmapPixmap, xyBitmapGC,
		    xyBitmapImage, 0, 0, 0, 0, 2, 1) != Success)
	    || (XSetPlaneMask(&x11wasm_browserDisplay.display, xyBitmapGC, 0x00ff00UL)
		    != Success)
	    || (XCopyArea(&x11wasm_browserDisplay.display, (Drawable)xyBitmapPixmap,
		    (Drawable)xyBitmapPixmap, xyBitmapGC, 0, 0, 1, 1, 1, 0)
		    != Success)) {
	goto cleanup;
    }
    (void)XDestroyImage(xyBitmapReadback);
    xyBitmapReadback = NULL;
    xyBitmapReadback = XGetImage(&x11wasm_browserDisplay.display, xyBitmapPixmap,
	    0, 0, 2, 1, AllPlanes, ZPixmap);
    if ((xyBitmapReadback == NULL)
	    || (XGetPixel(xyBitmapReadback, 0, 0) != 0x112233UL)
	    || (XGetPixel(xyBitmapReadback, 1, 0) != 0x442266UL)) {
	goto cleanup;
    }
    if ((XSetForeground(&x11wasm_browserDisplay.display, xyBitmapGC, 0xff0000UL)
	    != Success)
	    || (XSetBackground(&x11wasm_browserDisplay.display, xyBitmapGC, 0xff0000UL)
		    != Success)
	    || (XSetPlaneMask(&x11wasm_browserDisplay.display, xyBitmapGC, AllPlanes)
		    != Success)
	    || (XPutImage(&x11wasm_browserDisplay.display, xyBitmapPixmap, xyBitmapGC,
		    xyBitmapImage, 0, 0, 0, 0, 2, 1) != Success)) {
	goto cleanup;
    }
    (void)XDestroyImage(xyBitmapReadback);
    xyBitmapReadback = NULL;
    xyBitmapReadback = XGetImage(&x11wasm_browserDisplay.display, xyBitmapPixmap,
	    0, 0, 2, 1, AllPlanes, ZPixmap);
    if ((xyBitmapReadback == NULL)
	    || (XGetPixel(xyBitmapReadback, 0, 0) != 0xff0000UL)
	    || (XGetPixel(xyBitmapReadback, 1, 0) != 0xff0000UL)) {
	goto cleanup;
    }
    copyGCValues.foreground = 0x00ff00UL;
    copyGCValues.background = 0x0000ffUL;
    if ((XChangeGC(&x11wasm_browserDisplay.display, xyBitmapGC,
		    GCForeground | GCBackground, &copyGCValues) != Success)
	    || (XCopyPlane(&x11wasm_browserDisplay.display, (Drawable)xyBitmapPixmap,
		    (Drawable)xyBitmapPixmap, xyBitmapGC, 0, 0, 1, 1, 1, 0,
		    0x800000UL) != Success)) {
	goto cleanup;
    }
    (void)XDestroyImage(xyBitmapReadback);
    xyBitmapReadback = NULL;
    xyBitmapReadback = XGetImage(&x11wasm_browserDisplay.display, xyBitmapPixmap,
	    0, 0, 2, 1, AllPlanes, ZPixmap);
    if ((xyBitmapReadback == NULL)
	    || (XGetPixel(xyBitmapReadback, 0, 0) != 0xff0000UL)
	    || (XGetPixel(xyBitmapReadback, 1, 0) != 0x00ff00UL)) {
	goto cleanup;
    }
    if ((XSetState(&x11wasm_browserDisplay.display, xyBitmapGC, 0x010203UL,
		    0x040506UL, GXinvert, 0x00ffffUL) != Success)
	    || (XSetPlaneMask(&x11wasm_browserDisplay.display, xyBitmapGC,
		    0x0000ffUL) != Success)
	    || (XSetGraphicsExposures(&x11wasm_browserDisplay.display, xyBitmapGC,
		    False) != Success)
	    || (XSetSubwindowMode(&x11wasm_browserDisplay.display, xyBitmapGC,
		    IncludeInferiors) != Success)
	    || (XGetGCValues(&x11wasm_browserDisplay.display, xyBitmapGC,
		    GCForeground | GCBackground | GCFunction | GCPlaneMask
		    | GCGraphicsExposures | GCSubwindowMode,
		    &stateGCValues) != True)
	    || (stateGCValues.foreground != 0x010203UL)
	    || (stateGCValues.background != 0x040506UL)
	    || (stateGCValues.function != GXinvert)
	    || (stateGCValues.plane_mask != 0x0000ffUL)
	    || (stateGCValues.graphics_exposures != False)
	    || (stateGCValues.subwindow_mode != IncludeInferiors)) {
	goto cleanup;
    }
    regionA = XCreateRegion();
    regionB = XCreateRegion();
    regionC = XCreateRegion();
    if ((regionA == NULL) || (regionB == NULL) || (regionC == NULL)
	    || !XEmptyRegion(regionA) || !XEqualRegion(regionA, regionB)
	    || XPointInRegion(regionA, 2, 3)
	    || !XEqualRegion(NULL, regionC)) {
	goto cleanup;
    }
    BrowserSetRectangleBounds(&regionRect, (int)SHRT_MAX + 1,
	    (int)SHRT_MIN - 1, (int)SHRT_MAX + 4, (int)SHRT_MIN + 3);
    if ((regionRect.x != SHRT_MAX) || (regionRect.y != SHRT_MIN)
	    || (regionRect.width != 3) || (regionRect.height != 4)) {
	goto cleanup;
    }
    BrowserSetRectangleBounds(&regionRect, 2, 3, 12, 11);
    (void)XUnionRectWithRegion(&regionRect, regionA, regionA);
    if (XEmptyRegion(regionA)
	    || !XPointInRegion(regionA, 2, 3)
	    || !XPointInRegion(regionA, 11, 10)
	    || XPointInRegion(regionA, 12, 10)
	    || XPointInRegion(regionA, 11, 11)
	    || (XRectInRegion(regionA, 2, 3, 10, 8) != RectangleIn)
	    || (XRectInRegion(regionA, 1, 3, 10, 8) != RectanglePart)
	    || (XRectInRegion(regionA, 12, 3, 1, 1) != RectangleOut)
	    || (XRectInRegion(regionA, 2, 3, 0, 8) != RectangleOut)
	    || XEqualRegion(regionA, regionB)) {
	goto cleanup;
    }
    BrowserSetRectangleBounds(&regionRect, 2, 3, 7, 11);
    (void)XUnionRectWithRegion(&regionRect, regionB, regionB);
    BrowserSetRectangleBounds(&regionRect, 7, 3, 12, 11);
    (void)XUnionRectWithRegion(&regionRect, regionB, regionB);
    if (!XEqualRegion(regionA, regionB)) {
	goto cleanup;
    }
    if ((XRectInRegion(regionB, 2, 3, 10, 8) != RectangleIn)
	    || (XRectInRegion(regionB, 6, 3, 2, 8) != RectangleIn)) {
	goto cleanup;
    }
    (void)XOffsetRegion(regionB, 1, 0);
    if (XEqualRegion(regionA, regionB)
	    || XPointInRegion(regionB, 2, 3)
	    || !XPointInRegion(regionB, 12, 10)) {
	goto cleanup;
    }
    (void)XOffsetRegion(regionB, -1, 0);
    (void)XUnionRegion(regionA, NULL, regionC);
    if (!XEqualRegion(regionA, regionB)
	    || !XEqualRegion(regionA, regionC)) {
	goto cleanup;
    }
    (void)XSubtractRegion(regionC, regionC, regionC);
    BrowserSetRectangleBounds(&regionRect, 1, 2, 3, 4);
    (void)XUnionRectWithRegion(&regionRect, regionC, regionC);
    (void)XOffsetRegion(regionC, SHRT_MAX, SHRT_MAX);
    (void)XClipBox(regionC, &regionRect);
    if ((regionRect.x != SHRT_MAX) || (regionRect.y != SHRT_MAX)
	    || (regionRect.width != 2) || (regionRect.height != 2)) {
	goto cleanup;
    }
    (void)XSubtractRegion(regionC, regionC, regionC);
    BrowserSetRectangleBounds(&regionRect, -1, -2, 1, 1);
    (void)XUnionRectWithRegion(&regionRect, regionC, regionC);
    (void)XOffsetRegion(regionC, SHRT_MIN, SHRT_MIN);
    (void)XClipBox(regionC, &regionRect);
    if ((regionRect.x != SHRT_MIN) || (regionRect.y != SHRT_MIN)
	    || (regionRect.width != 2) || (regionRect.height != 3)) {
	goto cleanup;
    }
    (void)XSubtractRegion(regionC, regionC, regionC);
    (void)XXorRegion(regionA, regionB, regionC);
    if (!XEmptyRegion(regionC)) {
	goto cleanup;
    }
    (void)XSubtractRegion(regionB, regionB, regionB);
    BrowserSetRectangleBounds(&regionRect, 7, 3, 15, 11);
    (void)XUnionRectWithRegion(&regionRect, regionB, regionB);
    (void)XXorRegion(regionA, regionB, regionC);
    if (!XPointInRegion(regionC, 2, 3)
	    || XPointInRegion(regionC, 8, 4)
	    || !XPointInRegion(regionC, 14, 10)) {
	goto cleanup;
    }
    (void)XXorRegion(regionA, regionB, regionA);
    if (!XEqualRegion(regionA, regionC)) {
	goto cleanup;
    }
    (void)XSubtractRegion(regionB, regionB, regionB);
    (void)XXorRegion(regionA, regionB, regionC);
    if (!XEqualRegion(regionA, regionC)) {
	goto cleanup;
    }
    (void)XSubtractRegion(regionA, regionA, regionA);
    BrowserSetRectangleBounds(&regionRect, 10, 20, 20, 34);
    (void)XUnionRectWithRegion(&regionRect, regionA, regionA);
    (void)XShrinkRegion(regionA, 2, 3);
    if (!XPointInRegion(regionA, 12, 23)
	    || !XPointInRegion(regionA, 17, 30)
	    || XPointInRegion(regionA, 11, 23)
	    || XPointInRegion(regionA, 12, 22)
	    || XPointInRegion(regionA, 18, 30)
	    || XPointInRegion(regionA, 17, 31)) {
	goto cleanup;
    }
    (void)XShrinkRegion(regionA, -1, -2);
    if (!XPointInRegion(regionA, 11, 21)
	    || !XPointInRegion(regionA, 18, 32)
	    || XPointInRegion(regionA, 10, 21)
	    || XPointInRegion(regionA, 11, 20)
	    || XPointInRegion(regionA, 19, 32)
	    || XPointInRegion(regionA, 18, 33)) {
	goto cleanup;
    }
    (void)XShrinkRegion(regionA, 20, 0);
    if (!XEmptyRegion(regionA)) {
	goto cleanup;
    }
    polygonPoints[0].x = 2;
    polygonPoints[0].y = 3;
    polygonPoints[1].x = 12;
    polygonPoints[1].y = 3;
    polygonPoints[2].x = 12;
    polygonPoints[2].y = 11;
    polygonPoints[3].x = 2;
    polygonPoints[3].y = 11;
    polygonRegion = XPolygonRegion(polygonPoints, 4, EvenOddRule);
    memset(&polygonExtents, 0, sizeof(polygonExtents));
    (void)XClipBox(polygonRegion, &polygonExtents);
    if ((polygonRegion == NULL) || XEmptyRegion(polygonRegion)
	    || (polygonExtents.x != 2) || (polygonExtents.y != 3)
	    || (polygonExtents.width != 10)
	    || (polygonExtents.height != 8)
	    || !XPointInRegion(polygonRegion, 2, 3)
	    || !XPointInRegion(polygonRegion, 11, 10)
	    || XPointInRegion(polygonRegion, 12, 10)
	    || XPointInRegion(polygonRegion, 11, 11)) {
	goto cleanup;
    }
    XDestroyRegion(polygonRegion);
    polygonRegion = NULL;
    polygonPoints[0].x = 0;
    polygonPoints[0].y = 0;
    polygonPoints[1].x = 6;
    polygonPoints[1].y = 0;
    polygonPoints[2].x = 6;
    polygonPoints[2].y = 6;
    polygonPoints[3].x = 3;
    polygonPoints[3].y = 6;
    polygonPoints[4].x = 3;
    polygonPoints[4].y = 3;
    polygonPoints[5].x = 0;
    polygonPoints[5].y = 3;
    polygonRegion = XPolygonRegion(polygonPoints, 6, WindingRule);
    if ((polygonRegion == NULL) || XEmptyRegion(polygonRegion)
	    || !XPointInRegion(polygonRegion, 1, 1)
	    || !XPointInRegion(polygonRegion, 4, 4)
	    || XPointInRegion(polygonRegion, 1, 4)
	    || XPointInRegion(polygonRegion, 6, 5)) {
	goto cleanup;
    }
    XDestroyRegion(polygonRegion);
    polygonRegion = NULL;
    polygonRegion = XPolygonRegion(polygonPoints, 2, EvenOddRule);
    if ((polygonRegion == NULL) || !XEmptyRegion(polygonRegion)) {
	goto cleanup;
    }
    XDestroyRegion(polygonRegion);
    polygonRegion = NULL;
    modifierMap = XGetModifierMapping(&x11wasm_browserDisplay.display);
    if ((modifierMap == NULL) || (modifierMap->max_keypermod < 2)) {
	goto cleanup;
    }
    for (modifierIndex = 0;
	    modifierIndex < 8 * modifierMap->max_keypermod;
	    modifierIndex++) {
	KeyCode keycode = modifierMap->modifiermap[modifierIndex];
	int mapIndex = modifierIndex / modifierMap->max_keypermod;
	KeySym keySym;

	if (keycode == 0) {
	    continue;
	}
	keySym = XKeycodeToKeysym(&x11wasm_browserDisplay.display, keycode, 0);
	if ((keySym == XK_Mode_switch) && (mapIndex == Mod5MapIndex)) {
	    modeSwitchFound = 1;
	} else if (((keySym == XK_Alt_L) || (keySym == XK_Alt_R))
		&& (mapIndex == Mod1MapIndex)) {
	    altModifierCount++;
	} else if (((keySym == XK_Meta_L) || (keySym == XK_Meta_R))
		&& (mapIndex == Mod4MapIndex)) {
	    metaModifierCount++;
	} else if (((keySym == XK_Shift_L) || (keySym == XK_Shift_R))
		&& (mapIndex == ShiftMapIndex)) {
	    shiftModifierCount++;
	}
    }
    if (!modeSwitchFound || (altModifierCount < 2)
	    || (metaModifierCount < 2) || (shiftModifierCount < 2)) {
	goto cleanup;
    }
    XFreeModifiermap(modifierMap);
    modifierMap = XNewModifiermap(1);
    if ((modifierMap == NULL) || (modifierMap->max_keypermod != 1)
	    || (modifierMap->modifiermap == NULL)) {
	goto cleanup;
    }
    modifierMap = XInsertModifiermapEntry(modifierMap,
	    (KeyCode)X11_WASM_KEYCODE_SEMICOLON, Mod3MapIndex);
    modifierMap = XInsertModifiermapEntry(modifierMap,
	    (KeyCode)X11_WASM_KEYCODE_SEMICOLON, ShiftMapIndex);
    oldModifierMapSerial = x11wasm_browserDisplay.modifierMapSerial;
    if ((modifierMap == NULL)
	    || (XSetModifierMapping(&x11wasm_browserDisplay.display, modifierMap)
		    != MappingFailed)
	    || (x11wasm_browserDisplay.modifierMapSerial != oldModifierMapSerial)) {
	goto cleanup;
    }
    modifierMap = XDeleteModifiermapEntry(modifierMap,
	    (KeyCode)X11_WASM_KEYCODE_SEMICOLON, ShiftMapIndex);
    modifierMap = XInsertModifiermapEntry(modifierMap,
	    (KeyCode)X11_WASM_KEYCODE_EQUAL, Mod3MapIndex);
    modifierMap = XDeleteModifiermapEntry(modifierMap,
	    (KeyCode)X11_WASM_KEYCODE_SEMICOLON, Mod3MapIndex);
    oldModifierMapSerial = x11wasm_browserDisplay.modifierMapSerial;
    BrowserClearEventQueue();
    if ((modifierMap == NULL) || (modifierMap->max_keypermod != 2)
	    || (modifierMap->modifiermap[Mod3MapIndex
		    * modifierMap->max_keypermod] != X11_WASM_KEYCODE_EQUAL)
	    || (modifierMap->modifiermap[Mod3MapIndex
		    * modifierMap->max_keypermod + 1] != 0)
	    || (XSetModifierMapping(&x11wasm_browserDisplay.display, modifierMap)
		    != MappingSuccess)
	    || (x11wasm_browserDisplay.modifierMapSerial <= oldModifierMapSerial)) {
	goto cleanup;
    }
    memset(&mappingNotifyEvent, 0, sizeof(mappingNotifyEvent));
    if ((XNextEvent(&x11wasm_browserDisplay.display, &mappingNotifyEvent) != Success)
	    || (mappingNotifyEvent.type != MappingNotify)
	    || (mappingNotifyEvent.xmapping.request != MappingModifier)
	    || (mappingNotifyEvent.xmapping.first_keycode != 0)
	    || (mappingNotifyEvent.xmapping.count != 0)
	    || (XEventsQueued(&x11wasm_browserDisplay.display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    XFreeModifiermap(modifierMap);
    modifierMap = XGetModifierMapping(&x11wasm_browserDisplay.display);
    if ((modifierMap == NULL) || (modifierMap->max_keypermod != 2)
	    || (modifierMap->modifiermap[ShiftMapIndex
		    * modifierMap->max_keypermod] != 0)
	    || (modifierMap->modifiermap[Mod3MapIndex
		    * modifierMap->max_keypermod] != X11_WASM_KEYCODE_EQUAL)
	    || (modifierMap->modifiermap[Mod3MapIndex
		    * modifierMap->max_keypermod + 1] != 0)) {
	goto cleanup;
    }
    if (!BrowserQueueKeyEventFields(KeyPress, x11wasm_browserDisplay.rootWindow,
	    (KeyCode)X11_WASM_KEYCODE_EQUAL, XK_equal, 0, 0, 0,
	    CurrentTime, 0)) {
	goto cleanup;
    }
    modifierBusyKeyPressed = 1;
    BrowserClearEventQueue();
    oldModifierMapSerial = x11wasm_browserDisplay.modifierMapSerial;
    modifierMap->modifiermap[Mod3MapIndex * modifierMap->max_keypermod] =
	    X11_WASM_KEYCODE_SEMICOLON;
    if ((XSetModifierMapping(&x11wasm_browserDisplay.display, modifierMap)
		    != MappingBusy)
	    || (x11wasm_browserDisplay.modifierMapSerial != oldModifierMapSerial)
	    || (XEventsQueued(&x11wasm_browserDisplay.display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    if (!BrowserQueueKeyEventFields(KeyRelease, x11wasm_browserDisplay.rootWindow,
	    (KeyCode)X11_WASM_KEYCODE_EQUAL, XK_equal, 0, 0, 0,
	    CurrentTime, 0)) {
	goto cleanup;
    }
    modifierBusyKeyPressed = 0;
    BrowserClearEventQueue();
    XFreeModifiermap(modifierMap);
    modifierMap = XGetModifierMapping(&x11wasm_browserDisplay.display);
    if ((modifierMap == NULL) || (modifierMap->max_keypermod != 2)
	    || (modifierMap->modifiermap[Mod3MapIndex
		    * modifierMap->max_keypermod] != X11_WASM_KEYCODE_EQUAL)
	    || (modifierMap->modifiermap[Mod3MapIndex
		    * modifierMap->max_keypermod + 1] != 0)) {
	goto cleanup;
    }
    modifierMap->modifiermap[ShiftMapIndex * modifierMap->max_keypermod] = 0;
    XFreeModifiermap(modifierMap);
    modifierMap = NULL;
    oldModifierMapSerial = x11wasm_browserDisplay.modifierMapSerial;
    mappingEvent.request = MappingModifier;
    mappingEvent.first_keycode = 0;
    mappingEvent.count = 0;
    if ((XRefreshKeyboardMapping(&mappingEvent) != Success)
	    || (x11wasm_browserDisplay.modifierMapSerial <= oldModifierMapSerial)) {
	goto cleanup;
    }
    modifierMap = XGetModifierMapping(&x11wasm_browserDisplay.display);
    if ((modifierMap == NULL) || (modifierMap->max_keypermod < 2)
	    || (XKeycodeToKeysym(&x11wasm_browserDisplay.display,
		    modifierMap->modifiermap[ShiftMapIndex
		    * modifierMap->max_keypermod], 0) != XK_Shift_L)) {
	goto cleanup;
    }
    XFreeModifiermap(modifierMap);
    modifierMap = NULL;
    savedLocaleModifiers = (x11wasm_localeModifiers != NULL)
	    ? BrowserDupString(x11wasm_localeModifiers) : NULL;
    if ((strcmp(XSetLocaleModifiers("@im=x11wasm"), "@im=x11wasm") != 0)
	    || (strcmp(XSetLocaleModifiers(NULL), "@im=x11wasm") != 0)
	    || (strcmp(XSetLocaleModifiers(""), "") != 0)) {
	goto cleanup;
    }
    x11wasm_browserTestIMInstantiateCount = 0;
    x11wasm_browserTestIMInstantiateDisplay = NULL;
    x11wasm_browserTestIMInstantiateClientData = NULL;
    x11wasm_browserTestIMInstantiateCallData = NULL;
    if (!XRegisterIMInstantiateCallback(&x11wasm_browserDisplay.display, NULL, NULL,
	    NULL, BrowserTestIMInstantiateCallback,
	    (XPointer)&imAvailableToken)
	    || (x11wasm_browserTestIMInstantiateCount != 0)
	    || !XRegisterIMInstantiateCallback(&x11wasm_browserDisplay.display, NULL,
		    NULL, NULL, BrowserTestIMInstantiateCallback,
		    (XPointer)&imAvailableToken)
	    || !XUnregisterIMInstantiateCallback(&x11wasm_browserDisplay.display,
		    NULL, NULL, NULL, BrowserTestIMInstantiateCallback,
		    (XPointer)&imAvailableToken)
	    || XUnregisterIMInstantiateCallback(&x11wasm_browserDisplay.display,
		    NULL, NULL, NULL, BrowserTestIMInstantiateCallback,
		    (XPointer)&imAvailableToken)) {
	goto cleanup;
    }
    oldCloseSerial = x11wasm_browserDisplay.closeSerial;
    (void)XSynchronize(&x11wasm_browserDisplay.display, True);
    (void)XInitThreads();
    XLockDisplay(&x11wasm_browserDisplay.display);
    (void)XGrabServer(&x11wasm_browserDisplay.display);
    serialBeforeWait = LastKnownRequestProcessed(&x11wasm_browserDisplay.display);
    if (!XRegisterIMInstantiateCallback(&x11wasm_browserDisplay.display, NULL, NULL,
	    NULL, BrowserTestIMInstantiateCallback, (XPointer)&imCloseToken)
	    || (XCloseDisplay(&x11wasm_browserDisplay.display) != Success)
	    || (LastKnownRequestProcessed(&x11wasm_browserDisplay.display)
		    <= serialBeforeWait)
	    || (x11wasm_browserDisplay.closeSerial <= oldCloseSerial)
	    || (x11wasm_browserDisplay.serverGrabDepth != 0)
	    || (x11wasm_primaryClient.synchronize != 0)
	    || (x11wasm_browserDisplay.threadsInitialized != 0)
	    || (x11wasm_primaryClient.lockDepth != 0)
	    || (x11wasm_primaryClient.afterFunction != NULL)
	    || XUnregisterIMInstantiateCallback(&x11wasm_browserDisplay.display,
		    NULL, NULL, NULL, BrowserTestIMInstantiateCallback,
		    (XPointer)&imCloseToken)) {
	goto cleanup;
    }
    stackImagePixmap = None;
    xyBitmapPixmap = None;
    bitmapDataPixmap = None;
    xyPixmapWindow = None;
    xyPixmapWindowGC = NULL;
    xyBitmapGC = NULL;
    (void)XSetLocaleModifiers("@im=none");
    if (XOpenIM(&x11wasm_browserDisplay.display, NULL, NULL, NULL) != NULL) {
	goto cleanup;
    }
    x11wasm_browserTestIMInstantiateCount = 0;
    x11wasm_browserTestIMInstantiateDisplay = NULL;
    x11wasm_browserTestIMInstantiateClientData = NULL;
    x11wasm_browserTestIMInstantiateCallData = NULL;
    if (!XRegisterIMInstantiateCallback(&x11wasm_browserDisplay.display, NULL, NULL,
	    NULL, BrowserTestIMInstantiateCallback,
	    (XPointer)&imDelayedToken)
	    || (x11wasm_browserTestIMInstantiateCount != 0)) {
	goto cleanup;
    }
    (void)XSetLocaleModifiers("@im=x11wasm");
    if ((x11wasm_browserTestIMInstantiateCount != 1)
	    || (x11wasm_browserTestIMInstantiateDisplay != &x11wasm_browserDisplay.display)
	    || (x11wasm_browserTestIMInstantiateClientData
		    != (XPointer)&imDelayedToken)
	    || (x11wasm_browserTestIMInstantiateCallData != NULL)
	    || XUnregisterIMInstantiateCallback(&x11wasm_browserDisplay.display,
		    NULL, NULL, NULL, BrowserTestIMInstantiateCallback,
		    (XPointer)&imDelayedToken)) {
	goto cleanup;
    }
    inputMethod = XOpenIM(&x11wasm_browserDisplay.display, NULL, NULL, NULL);
    if (inputMethod == NULL) {
	goto cleanup;
    }
    destroyCallback.client_data = (XPointer)&imDestroyToken;
    destroyCallback.callback = BrowserTestIMDestroyCallback;
    x11wasm_browserTestIMDestroyCount = 0;
    x11wasm_browserTestIMDestroyMethod = NULL;
    x11wasm_browserTestIMDestroyClientData = NULL;
    x11wasm_browserTestIMDestroyCallData = NULL;
    if ((XSetIMValues(inputMethod, XNDestroyCallback, &destroyCallback,
	    NULL) != NULL)
	    || (XGetIMValues(inputMethod, XNDestroyCallback,
		    &destroyCallbackReturn, NULL) != NULL)
	    || (destroyCallbackReturn.client_data != destroyCallback.client_data)
	    || (destroyCallbackReturn.callback != destroyCallback.callback)) {
	goto cleanup;
    }
    inputContext = XCreateIC(inputMethod,
	    XNInputStyle, XIMPreeditNothing | XIMStatusNothing,
	    XNClientWindow, x11wasm_browserDisplay.rootWindow,
	    XNFocusWindow, x11wasm_browserDisplay.rootWindow,
	    NULL);
    if ((inputContext == NULL)
	    || (XGetICValues(inputContext, XNFilterEvents, &filterEventsReturn,
		    XNClientWindow, &icClientWindowReturn,
		    XNFocusWindow, &icFocusWindowReturn, NULL) != NULL)
	    || ((filterEventsReturn & KeyPressMask) == 0)
	    || (icClientWindowReturn != x11wasm_browserDisplay.rootWindow)
	    || (icFocusWindowReturn != x11wasm_browserDisplay.rootWindow)) {
	goto cleanup;
    }
    filterEvent.xkey.type = KeyPress;
    filterEvent.xkey.display = &x11wasm_browserDisplay.display;
    filterEvent.xkey.window = x11wasm_browserDisplay.rootWindow;
    filterEvent.xkey.state = X11_WASM_IME_CONTROL_STATE;
    filterEvent.xkey.keycode = BrowserKeycodeFromKeySym(XK_a);
    if (XFilterEvent(&filterEvent, x11wasm_browserDisplay.rootWindow) != False) {
	goto cleanup;
    }
    XSetICFocus(inputContext);
    if ((XFilterEvent(&filterEvent, x11wasm_browserDisplay.rootWindow) != True)
	    || (XFilterEvent(&filterEvent, None) != True)
	    || (XFilterEvent(&filterEvent, (Window)0x7fffffebUL) != False)) {
	goto cleanup;
    }
    XUnsetICFocus(inputContext);
    if (XFilterEvent(&filterEvent, x11wasm_browserDisplay.rootWindow) != False) {
	goto cleanup;
    }
    XSetICFocus(inputContext);
    XDestroyIC(inputContext);
    inputContext = NULL;
    if ((x11wasm_focusedInputContext != NULL)
	    || (XFilterEvent(&filterEvent, x11wasm_browserDisplay.rootWindow)
		    != False)) {
	goto cleanup;
    }
    (void)XCloseIM(inputMethod);
    inputMethod = NULL;
    if ((x11wasm_browserTestIMDestroyCount != 1)
	    || (x11wasm_browserTestIMDestroyMethod == NULL)
	    || (x11wasm_browserTestIMDestroyClientData != (XPointer)&imDestroyToken)
	    || (x11wasm_browserTestIMDestroyCallData != NULL)) {
	goto cleanup;
    }
    x11wasm_browserTestXIOErrorCount = 0;
    if (XSetIOErrorHandler(BrowserTestXIOErrorHandler) == NULL) {
	goto cleanup;
    }
    if ((x11wasm_ioErrorHandler == NULL)
	    || (x11wasm_ioErrorHandler(&x11wasm_browserDisplay.display) != 0)
	    || (x11wasm_browserTestXIOErrorCount != 1)) {
	goto cleanup;
    }
    if (XSetIOErrorHandler(NULL) != BrowserTestXIOErrorHandler) {
	goto cleanup;
    }
    if ((x11wasm_ioErrorHandler == NULL)
	    || (x11wasm_ioErrorHandler == BrowserTestXIOErrorHandler)
	    || (x11wasm_ioErrorHandler(&x11wasm_browserDisplay.display) != 0)
	    || (x11wasm_browserTestXIOErrorCount != 1)) {
	goto cleanup;
    }

    screen = DefaultScreen(&x11wasm_browserDisplay.display);
    xyBitmapPixmap = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 1, 1,
	    (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display, screen));
    xyBitmapGC = (xyBitmapPixmap != None)
	    ? XCreateGC(&x11wasm_browserDisplay.display, xyBitmapPixmap, 0, NULL)
	    : NULL;
    if ((xyBitmapPixmap == None) || (xyBitmapGC == NULL)) {
	goto cleanup;
    }
    allocatedIconSize = XAllocIconSize();
    allocatedStandardColormap = XAllocStandardColormap();
    if ((allocatedIconSize == NULL)
	    || (allocatedIconSize->min_width != 0)
	    || (allocatedIconSize->min_height != 0)
	    || (allocatedIconSize->max_width != 0)
	    || (allocatedIconSize->max_height != 0)
	    || (allocatedIconSize->width_inc != 0)
	    || (allocatedIconSize->height_inc != 0)
	    || (allocatedStandardColormap == NULL)
	    || (allocatedStandardColormap->colormap != None)
	    || (allocatedStandardColormap->red_max != 0)
	    || (allocatedStandardColormap->red_mult != 0)
	    || (allocatedStandardColormap->green_max != 0)
	    || (allocatedStandardColormap->green_mult != 0)
	    || (allocatedStandardColormap->blue_max != 0)
	    || (allocatedStandardColormap->blue_mult != 0)
	    || (allocatedStandardColormap->base_pixel != 0)
	    || (allocatedStandardColormap->visualid != 0)
	    || (allocatedStandardColormap->killid != None)) {
	goto cleanup;
    }
    XFree(allocatedIconSize);
    allocatedIconSize = NULL;
    XFree(allocatedStandardColormap);
    allocatedStandardColormap = NULL;
    pixmapFormats = XListPixmapFormats(&x11wasm_browserDisplay.display,
	    &pixmapFormatCount);
    if ((pixmapFormats == NULL) || (pixmapFormatCount != 2)
	    || (pixmapFormats[0].depth != 1)
	    || (pixmapFormats[0].bits_per_pixel != 1)
	    || (pixmapFormats[0].scanline_pad != 32)
	    || (pixmapFormats[1].depth
		    != DefaultDepth(&x11wasm_browserDisplay.display, screen))
	    || (pixmapFormats[1].bits_per_pixel != 32)
	    || (pixmapFormats[1].scanline_pad != 32)) {
	goto cleanup;
    }
    XFree(pixmapFormats);
    pixmapFormats = NULL;
    depthList = XListDepths(&x11wasm_browserDisplay.display, screen, &depthCount);
    if ((depthList == NULL) || (depthCount != 2)
	    || (depthList[0] != DefaultDepth(&x11wasm_browserDisplay.display, screen))
	    || (depthList[1] != 1)) {
	goto cleanup;
    }
    XFree(depthList);
    depthList = NULL;
    depthCount = -1;
    depthList = XListDepths(&x11wasm_browserDisplay.display, screen + 1, &depthCount);
    if ((depthList != NULL) || (depthCount != -1)) {
	goto cleanup;
    }
    visualInfoList = XGetVisualInfo(&x11wasm_browserDisplay.display, VisualNoMask,
	    NULL, &visualInfoCount);
    if ((visualInfoList == NULL) || (visualInfoCount != 1)
	    || (visualInfoList[0].visual
		    != DefaultVisual(&x11wasm_browserDisplay.display, screen))
	    || (visualInfoList[0].visualid
		    != XVisualIDFromVisual(DefaultVisual(&x11wasm_browserDisplay.display,
			    screen)))
	    || (visualInfoList[0].screen != screen)
	    || (visualInfoList[0].depth
		    != DefaultDepth(&x11wasm_browserDisplay.display, screen))) {
	goto cleanup;
    }
    XFree(visualInfoList);
    visualInfoList = NULL;
    visualInfoCount = -1;
    visualTemplate.visualid = XVisualIDFromVisual(
	    DefaultVisual(&x11wasm_browserDisplay.display, screen));
    visualInfoList = XGetVisualInfo(&x11wasm_browserDisplay.display, VisualIDMask,
	    &visualTemplate, &visualInfoCount);
    if ((visualInfoList == NULL) || (visualInfoCount != 1)
	    || (visualInfoList[0].visualid != visualTemplate.visualid)) {
	goto cleanup;
    }
    XFree(visualInfoList);
    visualInfoList = NULL;
    visualInfoCount = -1;
    visualTemplate.visualid = XVisualIDFromVisual(
	    DefaultVisual(&x11wasm_browserDisplay.display, screen));
    visualTemplate.screen = screen;
    visualTemplate.depth = DefaultDepth(&x11wasm_browserDisplay.display, screen);
    visualTemplate.c_class = DefaultVisual(&x11wasm_browserDisplay.display,
	    screen)->c_class;
    visualTemplate.red_mask = DefaultVisual(&x11wasm_browserDisplay.display,
	    screen)->red_mask;
    visualTemplate.green_mask = DefaultVisual(&x11wasm_browserDisplay.display,
	    screen)->green_mask;
    visualTemplate.blue_mask = DefaultVisual(&x11wasm_browserDisplay.display,
	    screen)->blue_mask;
    visualTemplate.colormap_size = DefaultVisual(&x11wasm_browserDisplay.display,
	    screen)->map_entries;
    visualTemplate.bits_per_rgb = DefaultVisual(&x11wasm_browserDisplay.display,
	    screen)->bits_per_rgb;
    visualInfoList = XGetVisualInfo(&x11wasm_browserDisplay.display, VisualAllMask,
	    &visualTemplate, &visualInfoCount);
    if ((visualInfoList == NULL) || (visualInfoCount != 1)
	    || (visualInfoList[0].red_mask != visualTemplate.red_mask)
	    || (visualInfoList[0].green_mask != visualTemplate.green_mask)
	    || (visualInfoList[0].blue_mask != visualTemplate.blue_mask)
	    || (visualInfoList[0].colormap_size
		    != visualTemplate.colormap_size)
	    || (visualInfoList[0].bits_per_rgb
		    != visualTemplate.bits_per_rgb)) {
	goto cleanup;
    }
    XFree(visualInfoList);
    visualInfoList = NULL;
    visualInfoCount = -1;
    visualTemplate.red_mask ^= 1UL;
    visualInfoList = XGetVisualInfo(&x11wasm_browserDisplay.display,
	    VisualRedMaskMask | VisualGreenMaskMask | VisualBlueMaskMask,
	    &visualTemplate, &visualInfoCount);
    if ((visualInfoList != NULL) || (visualInfoCount != 0)) {
	goto cleanup;
    }
    visualInfoCount = -1;
    visualTemplate.visualid++;
    visualInfoList = XGetVisualInfo(&x11wasm_browserDisplay.display, VisualIDMask,
	    &visualTemplate, &visualInfoCount);
    if ((visualInfoList != NULL) || (visualInfoCount != 0)) {
	goto cleanup;
    }
    visualInfoCount = -1;
    visualInfoList = XGetVisualInfo(&x11wasm_browserDisplay.display, VisualScreenMask,
	    NULL, &visualInfoCount);
    if ((visualInfoList != NULL) || (visualInfoCount != 0)) {
	goto cleanup;
    }
    if (!XMatchVisualInfo(&x11wasm_browserDisplay.display, screen,
	    DefaultDepth(&x11wasm_browserDisplay.display, screen),
	    DefaultVisual(&x11wasm_browserDisplay.display, screen)->c_class,
	    &matchedVisualInfo)
	    || (matchedVisualInfo.visual
		    != DefaultVisual(&x11wasm_browserDisplay.display, screen))
	    || (matchedVisualInfo.screen != screen)
	    || (matchedVisualInfo.depth
		    != DefaultDepth(&x11wasm_browserDisplay.display, screen))
	    || (matchedVisualInfo.c_class
		    != DefaultVisual(&x11wasm_browserDisplay.display, screen)->c_class)
	    || XMatchVisualInfo(&x11wasm_browserDisplay.display, screen,
		    DefaultDepth(&x11wasm_browserDisplay.display, screen) + 1,
		    DefaultVisual(&x11wasm_browserDisplay.display, screen)->c_class,
		    &matchedVisualInfo)) {
	goto cleanup;
    }
    result = 30;
    firstColormap = XCreateColormap(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow,
	    DefaultVisual(&x11wasm_browserDisplay.display, screen), AllocNone);
    secondColormap = XCreateColormap(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow,
	    DefaultVisual(&x11wasm_browserDisplay.display, screen), AllocNone);
    if ((firstColormap == None) || (secondColormap == None)) {
	goto cleanup;
    }
    simpleWindow = XCreateSimpleWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 2, 3, 17, 11, 2, 0x112233UL,
	    0x445566UL);
    simpleResourcePtr = X11WasmFindResource((XID)simpleWindow);
    if ((simpleWindow == None) || (simpleResourcePtr == NULL)
	    || (simpleResourcePtr->type != X11_WASM_RESOURCE_WINDOW)
	    || (simpleResourcePtr->c_class != InputOutput)
	    || !simpleResourcePtr->hasBackgroundPixel
	    || (simpleResourcePtr->atts.background_pixel != 0x445566UL)
	    || !simpleResourcePtr->hasBorderPixel
	    || (simpleResourcePtr->atts.border_pixel != 0x112233UL)
	    || !XGetWindowAttributes(&x11wasm_browserDisplay.display, simpleWindow,
		    &simpleAttributesReturn)
	    || (simpleAttributesReturn.x != 2)
	    || (simpleAttributesReturn.y != 3)
	    || (simpleAttributesReturn.width != 17)
	    || (simpleAttributesReturn.height != 11)
	    || (simpleAttributesReturn.border_width != 2)
	    || (simpleAttributesReturn.depth
		    != DefaultDepth(&x11wasm_browserDisplay.display, screen))
	    || (simpleAttributesReturn.c_class != InputOutput)) {
	goto cleanup;
    }
    attributes.colormap = firstColormap;
    window = XCreateWindow(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    0, 0, 1, 1, 0, CopyFromParent, InputOutput,
	    DefaultVisual(&x11wasm_browserDisplay.display, screen), CWColormap,
	    &attributes);
    if (window == None) {
	goto cleanup;
    }
    pixmap = XCreatePixmap(&x11wasm_browserDisplay.display, (Drawable)window, 1, 1,
	    (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display, screen));
    copyExposurePixmap = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)window, 4, 4,
	    (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display, screen));
    pixmapPtr = X11WasmFindResource((XID)pixmap);
    if ((copyExposurePixmap == None) || (pixmapPtr == NULL)
	    || (pixmapPtr->type != X11_WASM_RESOURCE_PIXMAP)
	    || (pixmapPtr->width != 1)
	    || (pixmapPtr->height != 1)
	    || (pixmapPtr->depth
		    != (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display,
			    screen))
	    || (pixmapPtr->atts.colormap != firstColormap)) {
	goto cleanup;
    }
    X11WasmSetPixmapColormap(pixmap, secondColormap);
    if (pixmapPtr->atts.colormap != secondColormap) {
	goto cleanup;
    }
    widePixmap = XCreatePixmap(&x11wasm_browserDisplay.display, (Drawable)window,
	    40000, 2, (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display,
		    screen));
    pixmapPtr = X11WasmFindResource((XID)widePixmap);
    if ((widePixmap == None) || (pixmapPtr == NULL)
	    || (pixmapPtr->type != X11_WASM_RESOURCE_PIXMAP)
	    || (pixmapPtr->width != 40000)
	    || (pixmapPtr->height != 2)
	    || (XFillRectangle(&x11wasm_browserDisplay.display, (Drawable)widePixmap,
		    xyBitmapGC, 35000, 1, 1, 1) != Success)
	    || !pixmapPtr->damaged
	    || (pixmapPtr->damage.x != SHRT_MAX)
	    || (pixmapPtr->damage.y != 1)
	    || (pixmapPtr->damage.width != 1)
	    || (pixmapPtr->damage.height != 1)) {
	goto cleanup;
    }
    X11WasmSetPixmapColormap((Pixmap)window, firstColormap);
    X11WasmSetPixmapColormap(pixmap, (Colormap)0x7fffffecUL);
    pixmapPtr = X11WasmFindResource((XID)pixmap);
    if ((pixmapPtr == NULL) || (pixmapPtr->atts.colormap != secondColormap)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    (void)XInstallColormap(&x11wasm_browserDisplay.display, secondColormap);
    (void)XSelectInput(&x11wasm_browserDisplay.display, window, ColormapChangeMask);
    if (XSetWindowColormap(&x11wasm_browserDisplay.display, window, secondColormap)
	    != Success) {
	goto cleanup;
    }
    if (!BrowserPopMatchingEvent(window, ColormapChangeMask, &colormapEvent)
	    || (colormapEvent.type != ColormapNotify)
	    || (colormapEvent.xcolormap.window != window)
	    || (colormapEvent.xcolormap.colormap != secondColormap)
	    || (colormapEvent.xcolormap.new != True)
	    || (colormapEvent.xcolormap.state != ColormapInstalled)) {
	goto cleanup;
    }
    memset(&colormapEvent, 0, sizeof(colormapEvent));
    attributes.colormap = firstColormap;
    if (XChangeWindowAttributes(&x11wasm_browserDisplay.display, window, CWColormap,
	    &attributes) != Success) {
	goto cleanup;
    }
    if (!BrowserPopMatchingEvent(window, ColormapChangeMask, &colormapEvent)
	    || (colormapEvent.type != ColormapNotify)
	    || (colormapEvent.xcolormap.window != window)
	    || (colormapEvent.xcolormap.colormap != firstColormap)
	    || (colormapEvent.xcolormap.new != True)
	    || (colormapEvent.xcolormap.state != ColormapUninstalled)) {
	goto cleanup;
    }
    memset(&colormapEvent, 0, sizeof(colormapEvent));
    if ((XSetWindowColormap(&x11wasm_browserDisplay.display, window, firstColormap)
	    != Success)
	    || BrowserPopMatchingEvent(window, ColormapChangeMask,
		    &colormapEvent)) {
	goto cleanup;
    }
    (void)XUninstallColormap(&x11wasm_browserDisplay.display, secondColormap);
    BrowserClearEventQueue();
    (void)XSelectInput(&x11wasm_browserDisplay.display, window,
	    VisibilityChangeMask);
    result = 40;
    if (XMapWindow(&x11wasm_browserDisplay.display, window) != Success) {
	goto cleanup;
    }
    if (!BrowserPopMatchingEvent(window, VisibilityChangeMask,
	    &visibilityEvent)
	    || (visibilityEvent.type != VisibilityNotify)
	    || (visibilityEvent.xvisibility.window != window)
	    || (visibilityEvent.xvisibility.state != VisibilityUnobscured)
	    || BrowserPopMatchingEvent(window, VisibilityChangeMask,
		    &visibilityEvent)) {
	goto cleanup;
    }
    if (XUnmapWindow(&x11wasm_browserDisplay.display, window) != Success) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    (void)XSelectInput(&x11wasm_browserDisplay.display, window, StructureNotifyMask);
    if ((XMapWindow(&x11wasm_browserDisplay.display, window) != Success)
	    || (XMapWindow(&x11wasm_browserDisplay.display, window) != Success)) {
	goto cleanup;
    }
    while (BrowserPopMatchingEvent(window, StructureNotifyMask,
	    &structureEvent)) {
	if (structureEvent.type == MapNotify) {
	    mapNotifyCount++;
	}
	memset(&structureEvent, 0, sizeof(structureEvent));
    }
    if (mapNotifyCount != 1) {
	goto cleanup;
    }
    if ((XUnmapWindow(&x11wasm_browserDisplay.display, window) != Success)
	    || (XUnmapWindow(&x11wasm_browserDisplay.display, window) != Success)) {
	goto cleanup;
    }
    while (BrowserPopMatchingEvent(window, StructureNotifyMask,
	    &structureEvent)) {
	if (structureEvent.type == UnmapNotify) {
	    unmapNotifyCount++;
	}
	memset(&structureEvent, 0, sizeof(structureEvent));
    }
    if (unmapNotifyCount != 1) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    mapSubParentWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 8, 8, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen), 0,
	    NULL);
    mapSubBottomWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    mapSubParentWindow, 0, 0, 2, 2, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen), 0,
	    NULL);
    mapSubMiddleWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    mapSubParentWindow, 1, 1, 2, 2, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen), 0,
	    NULL);
    mapSubTopWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    mapSubParentWindow, 2, 2, 2, 2, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen), 0,
	    NULL);
    if ((mapSubParentWindow == None) || (mapSubBottomWindow == None)
	    || (mapSubMiddleWindow == None) || (mapSubTopWindow == None)
	    || (XMapWindow(&x11wasm_browserDisplay.display, mapSubParentWindow)
		    != Success)
	    || (XSelectInput(&x11wasm_browserDisplay.display, mapSubBottomWindow,
		    StructureNotifyMask) != Success)
	    || (XSelectInput(&x11wasm_browserDisplay.display, mapSubMiddleWindow,
		    StructureNotifyMask) != Success)
	    || (XSelectInput(&x11wasm_browserDisplay.display, mapSubTopWindow,
		    StructureNotifyMask) != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    expectedSubwindowOrder[0] = mapSubTopWindow;
    expectedSubwindowOrder[1] = mapSubMiddleWindow;
    expectedSubwindowOrder[2] = mapSubBottomWindow;
    subwindowEventCount = 0;
    if (XMapSubwindows(&x11wasm_browserDisplay.display, mapSubParentWindow)
	    != Success) {
	goto cleanup;
    }
    while (BrowserPopMatchingEvent(None, StructureNotifyMask,
	    &structureEvent)) {
	if (structureEvent.type == MapNotify) {
	    if ((subwindowEventCount >= 3)
		    || (structureEvent.xmap.window
			    != expectedSubwindowOrder[subwindowEventCount])) {
		goto cleanup;
	    }
	    subwindowEventCount++;
	}
	memset(&structureEvent, 0, sizeof(structureEvent));
    }
    if ((subwindowEventCount != 3)
	    || !XGetWindowAttributes(&x11wasm_browserDisplay.display,
		    mapSubBottomWindow, &subwindowAttributesReturn)
	    || (subwindowAttributesReturn.map_state != IsViewable)
	    || !XGetWindowAttributes(&x11wasm_browserDisplay.display,
		    mapSubMiddleWindow, &subwindowAttributesReturn)
	    || (subwindowAttributesReturn.map_state != IsViewable)
	    || !XGetWindowAttributes(&x11wasm_browserDisplay.display,
		    mapSubTopWindow, &subwindowAttributesReturn)
	    || (subwindowAttributesReturn.map_state != IsViewable)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    expectedSubwindowOrder[0] = mapSubBottomWindow;
    expectedSubwindowOrder[1] = mapSubMiddleWindow;
    expectedSubwindowOrder[2] = mapSubTopWindow;
    subwindowEventCount = 0;
    if (XUnmapSubwindows(&x11wasm_browserDisplay.display, mapSubParentWindow)
	    != Success) {
	goto cleanup;
    }
    while (BrowserPopMatchingEvent(None, StructureNotifyMask,
	    &structureEvent)) {
	if (structureEvent.type == UnmapNotify) {
	    if ((subwindowEventCount >= 3)
		    || (structureEvent.xunmap.window
			    != expectedSubwindowOrder[subwindowEventCount])) {
		goto cleanup;
	    }
	    subwindowEventCount++;
	}
	memset(&structureEvent, 0, sizeof(structureEvent));
    }
    if ((subwindowEventCount != 3)
	    || !XGetWindowAttributes(&x11wasm_browserDisplay.display,
		    mapSubBottomWindow, &subwindowAttributesReturn)
	    || (subwindowAttributesReturn.map_state != IsUnmapped)
	    || !XGetWindowAttributes(&x11wasm_browserDisplay.display,
		    mapSubMiddleWindow, &subwindowAttributesReturn)
	    || (subwindowAttributesReturn.map_state != IsUnmapped)
	    || !XGetWindowAttributes(&x11wasm_browserDisplay.display,
		    mapSubTopWindow, &subwindowAttributesReturn)
	    || (subwindowAttributesReturn.map_state != IsUnmapped)) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    reparentOldParentWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 20, 20, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen), 0,
	    NULL);
    reparentNewParentWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 30, 0, 20, 20, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen), 0,
	    NULL);
    reparentChildWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    reparentOldParentWindow, 1, 2, 5, 6, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen), 0,
	    NULL);
    if ((reparentOldParentWindow == None)
	    || (reparentNewParentWindow == None)
	    || (reparentChildWindow == None)
	    || (XSelectInput(&x11wasm_browserDisplay.display, reparentChildWindow,
		    StructureNotifyMask) != Success)
	    || (XSelectInput(&x11wasm_browserDisplay.display, reparentOldParentWindow,
		    SubstructureNotifyMask) != Success)
	    || (XSelectInput(&x11wasm_browserDisplay.display, reparentNewParentWindow,
		    SubstructureNotifyMask) != Success)
	    || (XMapWindow(&x11wasm_browserDisplay.display, reparentOldParentWindow)
		    != Success)
	    || (XMapWindow(&x11wasm_browserDisplay.display, reparentNewParentWindow)
		    != Success)
	    || (XMapWindow(&x11wasm_browserDisplay.display, reparentChildWindow)
		    != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    if (XReparentWindow(&x11wasm_browserDisplay.display, reparentChildWindow,
	    reparentNewParentWindow, 7, 9) != Success) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if ((XNextEvent(&x11wasm_browserDisplay.display, &structureEvent) != Success)
	    || (structureEvent.type != UnmapNotify)
	    || (structureEvent.xunmap.event != reparentChildWindow)
	    || (structureEvent.xunmap.window != reparentChildWindow)
	    || (structureEvent.xunmap.from_configure != False)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if ((XNextEvent(&x11wasm_browserDisplay.display, &structureEvent) != Success)
	    || (structureEvent.type != UnmapNotify)
	    || (structureEvent.xunmap.event != reparentOldParentWindow)
	    || (structureEvent.xunmap.window != reparentChildWindow)
	    || (structureEvent.xunmap.from_configure != False)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if ((XNextEvent(&x11wasm_browserDisplay.display, &structureEvent) != Success)
	    || (structureEvent.type != ReparentNotify)
	    || (structureEvent.xreparent.event != reparentChildWindow)
	    || (structureEvent.xreparent.window != reparentChildWindow)
	    || (structureEvent.xreparent.parent != reparentNewParentWindow)
	    || (structureEvent.xreparent.x != 7)
	    || (structureEvent.xreparent.y != 9)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if ((XNextEvent(&x11wasm_browserDisplay.display, &structureEvent) != Success)
	    || (structureEvent.type != ReparentNotify)
	    || (structureEvent.xreparent.event != reparentOldParentWindow)
	    || (structureEvent.xreparent.window != reparentChildWindow)
	    || (structureEvent.xreparent.parent != reparentNewParentWindow)
	    || (structureEvent.xreparent.x != 7)
	    || (structureEvent.xreparent.y != 9)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if ((XNextEvent(&x11wasm_browserDisplay.display, &structureEvent) != Success)
	    || (structureEvent.type != ReparentNotify)
	    || (structureEvent.xreparent.event != reparentNewParentWindow)
	    || (structureEvent.xreparent.window != reparentChildWindow)
	    || (structureEvent.xreparent.parent != reparentNewParentWindow)
	    || (structureEvent.xreparent.x != 7)
	    || (structureEvent.xreparent.y != 9)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if ((XNextEvent(&x11wasm_browserDisplay.display, &structureEvent) != Success)
	    || (structureEvent.type != MapNotify)
	    || (structureEvent.xmap.event != reparentChildWindow)
	    || (structureEvent.xmap.window != reparentChildWindow)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if ((XNextEvent(&x11wasm_browserDisplay.display, &structureEvent) != Success)
	    || (structureEvent.type != MapNotify)
	    || (structureEvent.xmap.event != reparentNewParentWindow)
	    || (structureEvent.xmap.window != reparentChildWindow)
	    || (XEventsQueued(&x11wasm_browserDisplay.display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    if (!XGetWindowAttributes(&x11wasm_browserDisplay.display, reparentChildWindow,
	    &reparentAttributesReturn)
	    || (reparentAttributesReturn.x != 7)
	    || (reparentAttributesReturn.y != 9)
	    || (reparentAttributesReturn.map_state != IsViewable)) {
	goto cleanup;
    }
    if (!XQueryTree(&x11wasm_browserDisplay.display, reparentOldParentWindow,
	    &reparentRootReturn, &reparentParentReturn,
	    &reparentChildrenReturn, &reparentChildCount)
	    || (reparentChildCount != 0)
	    || (reparentChildrenReturn != NULL)) {
	goto cleanup;
    }
    if (!XQueryTree(&x11wasm_browserDisplay.display, reparentNewParentWindow,
	    &reparentRootReturn, &reparentParentReturn,
	    &reparentChildrenReturn, &reparentChildCount)
	    || (reparentChildCount != 1)
	    || (reparentChildrenReturn == NULL)
	    || (reparentChildrenReturn[0] != reparentChildWindow)) {
	goto cleanup;
    }
    XFree(reparentChildrenReturn);
    reparentChildrenReturn = NULL;
    BrowserClearEventQueue();

    serialBeforeWait = LastKnownRequestProcessed(&x11wasm_browserDisplay.display);
    if ((XPending(&x11wasm_browserDisplay.display) != 0)
	    || (LastKnownRequestProcessed(&x11wasm_browserDisplay.display)
		<= serialBeforeWait)) {
	goto cleanup;
    }

    BrowserSetCommonEventFields(&structureEvent, ClientMessage, window,
	    CurrentTime);
    structureEvent.xclient.window = window;
    if (!BrowserQueueEventWhenIdle(&structureEvent)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if ((XNextEvent(&x11wasm_browserDisplay.display, &structureEvent) != Success)
	    || (structureEvent.type != ClientMessage)
	    || (structureEvent.xclient.window != window)) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    BrowserSetCommonEventFields(&structureEvent, MapNotify, window,
	    CurrentTime);
    structureEvent.xmap.event = window;
    structureEvent.xmap.window = window;
    if (!BrowserQueueEventWhenIdle(&structureEvent)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if ((XWindowEvent(&x11wasm_browserDisplay.display, window, StructureNotifyMask,
		    &structureEvent) != Success)
	    || (structureEvent.type != MapNotify)
	    || (structureEvent.xmap.window != window)) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    BrowserSetCommonEventFields(&exposureEvent, NoExpose, (Window)pixmap,
	    CurrentTime);
    exposureEvent.xnoexpose.drawable = (Drawable)pixmap;
    exposureEvent.xnoexpose.major_code = X11_WASM_XREQ_COPY_AREA;
    exposureEvent.xnoexpose.minor_code = 0;
    BrowserSetCommonEventFields(&structureEvent, MapNotify, window,
	    CurrentTime);
    structureEvent.xmap.event = window;
    structureEvent.xmap.window = window;
    if (!BrowserEnqueue(&x11wasm_primaryClient, &exposureEvent, 0, 0)
	    || !BrowserEnqueue(&x11wasm_primaryClient, &structureEvent, 0, 0)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if ((XWindowEvent(&x11wasm_browserDisplay.display, window, StructureNotifyMask,
		    &structureEvent) != Success)
	    || (structureEvent.type != MapNotify)
	    || (structureEvent.xmap.window != window)
	    || (XEventsQueued(&x11wasm_browserDisplay.display, QueuedAlready) != 1)) {
	goto cleanup;
    }
    memset(&exposureEvent, 0, sizeof(exposureEvent));
    if ((XNextEvent(&x11wasm_browserDisplay.display, &exposureEvent) != Success)
	    || (exposureEvent.type != NoExpose)
	    || (exposureEvent.xnoexpose.drawable != (Drawable)pixmap)
	    || (XEventsQueued(&x11wasm_browserDisplay.display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    BrowserSetCommonEventFields(&exposureEvent, NoExpose, (Window)pixmap,
	    CurrentTime);
    exposureEvent.xnoexpose.drawable = (Drawable)pixmap;
    exposureEvent.xnoexpose.major_code = X11_WASM_XREQ_COPY_PLANE;
    exposureEvent.xnoexpose.minor_code = 0;
    if (!BrowserEnqueue(&x11wasm_primaryClient, &exposureEvent, 0, 0)) {
	goto cleanup;
    }
    memset(&structureEvent, 0x7f, sizeof(structureEvent));
    serialBeforeWait = LastKnownRequestProcessed(&x11wasm_browserDisplay.display);
    if (XCheckWindowEvent(&x11wasm_browserDisplay.display, window,
		    StructureNotifyMask, &structureEvent)
	    || (LastKnownRequestProcessed(&x11wasm_browserDisplay.display)
		<= serialBeforeWait)
	    || (XEventsQueued(&x11wasm_browserDisplay.display, QueuedAlready) != 1)) {
	goto cleanup;
    }
    memset(&exposureEvent, 0, sizeof(exposureEvent));
    if ((XNextEvent(&x11wasm_browserDisplay.display, &exposureEvent) != Success)
	    || (exposureEvent.type != NoExpose)
	    || (exposureEvent.xnoexpose.drawable != (Drawable)pixmap)
	    || (exposureEvent.xnoexpose.major_code
		!= X11_WASM_XREQ_COPY_PLANE)
	    || (XEventsQueued(&x11wasm_browserDisplay.display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    memset(&attributes, 0, sizeof(attributes));
    gravityParentWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 100, 100, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen), 0,
	    NULL);
    attributes.event_mask = StructureNotifyMask;
    attributes.win_gravity = SouthEastGravity;
    gravitySouthEastWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    gravityParentWindow, 10, 10, 10, 10, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen),
	    CWEventMask | CWWinGravity, &attributes);
    attributes.win_gravity = CenterGravity;
    gravityCenterWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    gravityParentWindow, 20, 20, 10, 10, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen),
	    CWEventMask | CWWinGravity, &attributes);
    attributes.win_gravity = UnmapGravity;
    gravityUnmapWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    gravityParentWindow, 30, 30, 10, 10, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen),
	    CWEventMask | CWWinGravity, &attributes);
    if ((gravityParentWindow == None) || (gravitySouthEastWindow == None)
	    || (gravityCenterWindow == None) || (gravityUnmapWindow == None)
	    || (XMapWindow(&x11wasm_browserDisplay.display, gravityParentWindow)
		!= Success)
	    || (XMapWindow(&x11wasm_browserDisplay.display, gravitySouthEastWindow)
		!= Success)
	    || (XMapWindow(&x11wasm_browserDisplay.display, gravityCenterWindow)
		!= Success)
	    || (XMapWindow(&x11wasm_browserDisplay.display, gravityUnmapWindow)
		!= Success)) {
	goto cleanup;
    }
    if ((XSetWindowBackgroundPixmap(&x11wasm_browserDisplay.display,
		    gravityParentWindow, pixmap) != Success)
	    || (XSetWindowBackgroundPixmap(&x11wasm_browserDisplay.display,
		    gravitySouthEastWindow, (Pixmap)ParentRelative)
		    != Success)) {
	goto cleanup;
    }
    BrowserResolveWindowBackgroundStyle(
	    X11WasmFindResource((XID)gravitySouthEastWindow),
	    &inheritedBackgroundHasPixel, &inheritedBackgroundPixel,
	    &inheritedBackgroundPixmap);
    if (inheritedBackgroundHasPixel || (inheritedBackgroundPixmap != pixmap)) {
	goto cleanup;
    }
    if (XSetWindowBackground(&x11wasm_browserDisplay.display, gravityParentWindow,
	    0x112233UL) != Success) {
	goto cleanup;
    }
    BrowserResolveWindowBackgroundStyle(
	    X11WasmFindResource((XID)gravitySouthEastWindow),
	    &inheritedBackgroundHasPixel, &inheritedBackgroundPixel,
	    &inheritedBackgroundPixmap);
    if (!inheritedBackgroundHasPixel
	    || (inheritedBackgroundPixel != 0x112233UL)
	    || (inheritedBackgroundPixmap != None)) {
	goto cleanup;
    }
    if ((XSetWindowBorderPixmap(&x11wasm_browserDisplay.display,
		    gravityParentWindow, pixmap) != Success)
	    || (XSetWindowBorderPixmap(&x11wasm_browserDisplay.display,
		    gravityCenterWindow, (Pixmap)CopyFromParent) != Success)) {
	goto cleanup;
    }
    BrowserResolveWindowBorderStyle(
	    X11WasmFindResource((XID)gravityCenterWindow),
	    &inheritedBorderHasPixel, &inheritedBorderPixel,
	    &inheritedBorderPixmap);
    if (inheritedBorderHasPixel || (inheritedBorderPixmap != pixmap)) {
	goto cleanup;
    }
    if (XSetWindowBorder(&x11wasm_browserDisplay.display, gravityParentWindow,
	    0x445566UL) != Success) {
	goto cleanup;
    }
    BrowserResolveWindowBorderStyle(
	    X11WasmFindResource((XID)gravityCenterWindow),
	    &inheritedBorderHasPixel, &inheritedBorderPixel,
	    &inheritedBorderPixmap);
    if (!inheritedBorderHasPixel || (inheritedBorderPixel != 0x445566UL)
	    || (inheritedBorderPixmap != None)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    if (XResizeWindow(&x11wasm_browserDisplay.display, gravityParentWindow, 130, 140)
	    != Success) {
	goto cleanup;
    }
    if (!XGetWindowAttributes(&x11wasm_browserDisplay.display, gravitySouthEastWindow,
	    &gravityAttributesReturn)
	    || (gravityAttributesReturn.x != 40)
	    || (gravityAttributesReturn.y != 50)
	    || !BrowserPopMatchingEvent(gravitySouthEastWindow,
		StructureNotifyMask, &structureEvent)
	    || (structureEvent.type != GravityNotify)
	    || (structureEvent.xgravity.x != 40)
	    || (structureEvent.xgravity.y != 50)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    memset(&gravityAttributesReturn, 0, sizeof(gravityAttributesReturn));
    if (!XGetWindowAttributes(&x11wasm_browserDisplay.display, gravityCenterWindow,
	    &gravityAttributesReturn)
	    || (gravityAttributesReturn.x != 35)
	    || (gravityAttributesReturn.y != 40)
	    || !BrowserPopMatchingEvent(gravityCenterWindow,
		StructureNotifyMask, &structureEvent)
	    || (structureEvent.type != GravityNotify)
	    || (structureEvent.xgravity.x != 35)
	    || (structureEvent.xgravity.y != 40)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    memset(&gravityAttributesReturn, 0, sizeof(gravityAttributesReturn));
    if (!XGetWindowAttributes(&x11wasm_browserDisplay.display, gravityUnmapWindow,
	    &gravityAttributesReturn)
	    || (gravityAttributesReturn.map_state != IsUnmapped)
	    || !BrowserPopMatchingEvent(gravityUnmapWindow,
		StructureNotifyMask, &structureEvent)
	    || (structureEvent.type != UnmapNotify)
	    || (structureEvent.xunmap.from_configure != True)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    if (XSetInputFocus(&x11wasm_browserDisplay.display, gravitySouthEastWindow,
	    RevertToParent, CurrentTime) != Success) {
	goto cleanup;
    }
    focusChangeTime = x11wasm_eventTime;
    (void)XGetInputFocus(&x11wasm_browserDisplay.display, &focusInitialWindow,
	    &focusInitialRevert);
    if ((focusChangeTime <= 1)
	    || (XSetInputFocus(&x11wasm_browserDisplay.display, gravityCenterWindow,
		    RevertToNone, focusChangeTime - 1) != Success)) {
	goto cleanup;
    }
    (void)XGetInputFocus(&x11wasm_browserDisplay.display, &focusAfterStaleTime,
	    &focusAfterStaleRevert);
    if (XSetInputFocus(&x11wasm_browserDisplay.display, gravityCenterWindow,
	    RevertToNone, x11wasm_eventTime + 1) != Success) {
	goto cleanup;
    }
    (void)XGetInputFocus(&x11wasm_browserDisplay.display, &focusAfterFutureTime,
	    &focusAfterFutureRevert);
    if (XSetInputFocus(&x11wasm_browserDisplay.display, gravityCenterWindow,
	    RevertToNone, CurrentTime) != Success) {
	goto cleanup;
    }
    (void)XGetInputFocus(&x11wasm_browserDisplay.display, &focusAfterCurrentTime,
	    &focusAfterCurrentRevert);
    if ((focusInitialWindow != gravitySouthEastWindow)
	    || (focusInitialRevert != RevertToParent)
	    || (focusAfterStaleTime != gravitySouthEastWindow)
	    || (focusAfterStaleRevert != RevertToParent)
	    || (focusAfterFutureTime != gravitySouthEastWindow)
	    || (focusAfterFutureRevert != RevertToParent)
	    || (focusAfterCurrentTime != gravityCenterWindow)
	    || (focusAfterCurrentRevert != RevertToNone)) {
	goto cleanup;
    }
    if (XSetInputFocus(&x11wasm_browserDisplay.display, None, RevertToPointerRoot,
	    CurrentTime) != Success) {
	goto cleanup;
    }
    (void)XGetInputFocus(&x11wasm_browserDisplay.display, &focusAfterNoneWindow,
	    &focusAfterNoneRevert);
    BrowserWindowRootOffset(gravitySouthEastWindow, &focusPointerRootX,
	    &focusPointerRootY);
    BrowserUpdatePointerState(gravitySouthEastWindow, focusPointerRootX + 1,
	    focusPointerRootY + 1, 0);
    if (XSetInputFocus(&x11wasm_browserDisplay.display, PointerRoot, RevertToNone,
	    CurrentTime) != Success) {
	goto cleanup;
    }
    (void)XGetInputFocus(&x11wasm_browserDisplay.display,
	    &focusAfterPointerRootWindow, &focusAfterPointerRootRevert);
    focusPointerRootEventWindow = BrowserGetFocusWindow();
    if ((focusAfterNoneWindow != None)
	    || (focusAfterNoneRevert != RevertToPointerRoot)
	    || (focusAfterPointerRootWindow != PointerRoot)
	    || (focusAfterPointerRootRevert != RevertToNone)
	    || (focusPointerRootEventWindow != gravitySouthEastWindow)
	    || (XSetInputFocus(&x11wasm_browserDisplay.display,
		    x11wasm_browserDisplay.rootWindow, RevertToParent,
		    CurrentTime) != Success)) {
	goto cleanup;
    }
    BrowserUpdatePointerState(x11wasm_browserDisplay.rootWindow, 0, 0, 0);
    BrowserClearEventQueue();

    memset(&attributes, 0, sizeof(attributes));
    attributes.event_mask = StructureNotifyMask;
    notifyWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 1, 1, 2, 2, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen),
	    CWEventMask, &attributes);
    if (notifyWindow == None) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    timestampSelection = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_TIMESTAMP_SELECTION", False);
    if ((timestampSelection == None)
	    || (XSetSelectionOwner(&x11wasm_browserDisplay.display,
		    timestampSelection, window, CurrentTime) != Success)) {
	goto cleanup;
    }
    selectionOwnerTime = x11wasm_eventTime;
    selectionInitialOwner = XGetSelectionOwner(&x11wasm_browserDisplay.display,
	    timestampSelection);
    if ((selectionOwnerTime <= 1)
	    || (XSetSelectionOwner(&x11wasm_browserDisplay.display,
		    timestampSelection, notifyWindow, selectionOwnerTime - 1)
		!= Success)) {
	goto cleanup;
    }
    selectionAfterStaleTime = XGetSelectionOwner(&x11wasm_browserDisplay.display,
	    timestampSelection);
    if (XSetSelectionOwner(&x11wasm_browserDisplay.display, timestampSelection,
	    notifyWindow, x11wasm_eventTime + 1) != Success) {
	goto cleanup;
    }
    selectionAfterFutureTime = XGetSelectionOwner(&x11wasm_browserDisplay.display,
	    timestampSelection);
    if (XSetSelectionOwner(&x11wasm_browserDisplay.display, timestampSelection,
	    notifyWindow, CurrentTime) != Success) {
	goto cleanup;
    }
    selectionAfterCurrentTime = XGetSelectionOwner(&x11wasm_browserDisplay.display,
	    timestampSelection);
    if ((selectionInitialOwner != window)
	    || (selectionAfterStaleTime != window)
	    || (selectionAfterFutureTime != window)
	    || (selectionAfterCurrentTime != notifyWindow)
	    || (XSetSelectionOwner(&x11wasm_browserDisplay.display,
		    timestampSelection, None, CurrentTime) != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    destroyedWindow = notifyWindow;
    if (XDestroyWindow(&x11wasm_browserDisplay.display, notifyWindow) != Success) {
	goto cleanup;
    }
    notifyWindow = None;
    if (!BrowserPopMatchingEvent(destroyedWindow, StructureNotifyMask,
	    &structureEvent)
	    || (structureEvent.type != DestroyNotify)
	    || (structureEvent.xdestroywindow.event != destroyedWindow)
	    || (structureEvent.xdestroywindow.window != destroyedWindow)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if (BrowserPopMatchingEvent(destroyedWindow, StructureNotifyMask,
	    &structureEvent)) {
	goto cleanup;
    }
    destroyedWindow = None;
    BrowserClearEventQueue();

    memset(&attributes, 0, sizeof(attributes));
    attributes.event_mask = StructureNotifyMask;
    destroyParentWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 1, 1, 8, 8, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen),
	    CWEventMask, &attributes);
    destroyChildWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    destroyParentWindow, 1, 1, 4, 4, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen),
	    CWEventMask, &attributes);
    destroyGrandchildWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    destroyChildWindow, 1, 1, 2, 2, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen),
	    CWEventMask, &attributes);
    if ((destroyParentWindow == None) || (destroyChildWindow == None)
	    || (destroyGrandchildWindow == None)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    destroyedParentWindow = destroyParentWindow;
    destroyedChildWindow = destroyChildWindow;
    destroyedGrandchildWindow = destroyGrandchildWindow;
    if (XDestroyWindow(&x11wasm_browserDisplay.display, destroyParentWindow)
	    != Success) {
	goto cleanup;
    }
    destroyParentWindow = None;
    destroyChildWindow = None;
    destroyGrandchildWindow = None;
    if (!BrowserPopMatchingEvent(destroyedGrandchildWindow,
	    StructureNotifyMask, &structureEvent)
	    || (structureEvent.type != DestroyNotify)
	    || (structureEvent.xdestroywindow.window
		!= destroyedGrandchildWindow)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if (!BrowserPopMatchingEvent(destroyedChildWindow, StructureNotifyMask,
	    &structureEvent)
	    || (structureEvent.type != DestroyNotify)
	    || (structureEvent.xdestroywindow.window != destroyedChildWindow)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if (!BrowserPopMatchingEvent(destroyedParentWindow, StructureNotifyMask,
	    &structureEvent)
	    || (structureEvent.type != DestroyNotify)
	    || (structureEvent.xdestroywindow.window != destroyedParentWindow)
	    || (X11WasmFindResource((XID)destroyedParentWindow) != NULL)
	    || (X11WasmFindResource((XID)destroyedChildWindow) != NULL)
	    || (X11WasmFindResource((XID)destroyedGrandchildWindow)
		!= NULL)) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    memset(&attributes, 0, sizeof(attributes));
    attributes.event_mask = ButtonPressMask | KeyPressMask;
    attributes.do_not_propagate_mask = ButtonReleaseMask;
    attributes.override_redirect = True;
    inputOnlyWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 2, 3, 4, 5, 0, CopyFromParent,
	    InputOnly, (Visual *)CopyFromParent,
	    CWEventMask | CWDontPropagate | CWOverrideRedirect, &attributes);
    if ((inputOnlyWindow == None)
	    || !XGetWindowAttributes(&x11wasm_browserDisplay.display, inputOnlyWindow,
		    &inputOnlyAttributesReturn)
	    || (inputOnlyAttributesReturn.c_class != InputOnly)
	    || (inputOnlyAttributesReturn.depth != 0)
	    || (inputOnlyAttributesReturn.border_width != 0)
	    || (inputOnlyAttributesReturn.visual != NULL)
	    || (inputOnlyAttributesReturn.colormap != None)
	    || (inputOnlyAttributesReturn.your_event_mask
		    != (ButtonPressMask | KeyPressMask))
	    || (inputOnlyAttributesReturn.do_not_propagate_mask
		    != ButtonReleaseMask)
	    || (inputOnlyAttributesReturn.override_redirect != True)) {
	goto cleanup;
    }
    inputOnlyGC = XCreateGC(&x11wasm_browserDisplay.display,
	    (Drawable)inputOnlyWindow, 0, NULL);
    if (inputOnlyGC != NULL) {
	goto cleanup;
    }
    invalidInputOnlyWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 1, 1, 1, CopyFromParent,
	    InputOnly, (Visual *)CopyFromParent, 0, NULL);
    if (invalidInputOnlyWindow != None) {
	goto cleanup;
    }
    (void)XDestroyWindow(&x11wasm_browserDisplay.display, inputOnlyWindow);
    inputOnlyWindow = None;

    lookupEvent.type = KeyPress;
    lookupEvent.display = &x11wasm_browserDisplay.display;
    lookupEvent.window = window;
    lookupEvent.keycode = BrowserKeycodeFromKeySym(unicodeSnowman);
    lookupLength = XmbLookupString(NULL, &lookupEvent, lookupBuffer, 2,
	    &lookupSym, &lookupStatus);
    if ((lookupLength != 3) || (lookupStatus != XBufferOverflow)
	    || (lookupSym != unicodeSnowman)) {
	goto cleanup;
    }
    memset(lookupBuffer, 0, sizeof(lookupBuffer));
    lookupSym = NoSymbol;
    lookupStatus = 0;
    lookupLength = Xutf8LookupString(NULL, &lookupEvent, lookupBuffer,
	    (int)sizeof(lookupBuffer), &lookupSym, &lookupStatus);
    if ((lookupLength != 3) || (lookupStatus != XLookupBoth)
	    || (lookupSym != unicodeSnowman)
	    || (memcmp(lookupBuffer, "\xe2\x98\x83", 3) != 0)) {
	goto cleanup;
    }
    memset(lookupBuffer, 0, sizeof(lookupBuffer));
    lookupSym = NoSymbol;
    lookupStatus = 0;
    lookupEvent.keycode = BrowserKeycodeFromKeySym((KeySym)0x00e9U);
    lookupLength = Xutf8LookupString(NULL, &lookupEvent, lookupBuffer, 1,
	    &lookupSym, &lookupStatus);
    if ((lookupLength != 2) || (lookupStatus != XBufferOverflow)
	    || (lookupSym != (KeySym)0x00e9U)) {
	goto cleanup;
    }
    memset(lookupBuffer, 0, sizeof(lookupBuffer));
    lookupSym = NoSymbol;
    lookupStatus = 0;
    lookupLength = Xutf8LookupString(NULL, &lookupEvent, lookupBuffer,
	    (int)sizeof(lookupBuffer), &lookupSym, &lookupStatus);
    if ((lookupLength != 2) || (lookupStatus != XLookupBoth)
	    || (lookupSym != (KeySym)0x00e9U)
	    || (memcmp(lookupBuffer, "\xc3\xa9", 2) != 0)) {
	goto cleanup;
    }
    utf8CodepointLength = X11WasmUtfToCodepoint("\360\237\230\200",
	    &utf8Codepoint);
    if ((utf8CodepointLength != 4) || (utf8Codepoint != 0x1f600U)) {
	goto cleanup;
    }
    utf8CodepointLength = X11WasmUtfToCodepoint("\360(", &utf8Codepoint);
    if ((utf8CodepointLength != 1) || (utf8Codepoint != 0xfffdU)) {
	goto cleanup;
    }

    listValues[0] = (char *)"alpha";
    listValues[1] = (char *)"beta";
    if (!XStringListToTextProperty(listValues, 2, &listProp)
	    || !XTextPropertyToStringList(&listProp, &stringList,
		    &stringCount)
	    || (stringCount != 2) || (strcmp(stringList[0], "alpha") != 0)
	    || (strcmp(stringList[1], "beta") != 0)) {
	goto cleanup;
    }
    XFreeStringList(stringList);
    stringList = NULL;
    stringCount = -1;
    if ((XmbTextPropertyToTextList(&x11wasm_browserDisplay.display, &listProp,
	    &stringList, &stringCount) != Success)
	    || (stringCount != 2) || (strcmp(stringList[0], "alpha") != 0)
	    || (strcmp(stringList[1], "beta") != 0)) {
	goto cleanup;
    }
    XFreeStringList(stringList);
    stringList = NULL;
    stringCount = -1;
    if ((Xutf8TextPropertyToTextList(&x11wasm_browserDisplay.display, &listProp,
	    &stringList, &stringCount) != Success)
	    || (stringCount != 2) || (strcmp(stringList[0], "alpha") != 0)
	    || (strcmp(stringList[1], "beta") != 0)) {
	goto cleanup;
    }
    XFreeStringList(stringList);
    stringList = NULL;
    stringCount = -1;

    XFree(listProp.value);
    memset(&listProp, 0, sizeof(listProp));
    if (!XStringListToTextProperty(NULL, 0, &listProp)
	    || (listProp.encoding != XA_STRING) || (listProp.format != 8)
	    || (listProp.nitems != 0) || (listProp.value == NULL)
	    || (listProp.value[0] != '\0')
	    || !XTextPropertyToStringList(&listProp, &stringList,
		    &stringCount)
	    || (stringCount != 0) || (stringList != NULL)) {
	goto cleanup;
    }
    XFree(listProp.value);
    memset(&listProp, 0, sizeof(listProp));

    emptyListValues[0] = (char *)"";
    emptyListValues[1] = (char *)"middle";
    emptyListValues[2] = (char *)"";
    if (!XStringListToTextProperty(emptyListValues, 3, &listProp)
	    || (listProp.encoding != XA_STRING) || (listProp.format != 8)
	    || (listProp.nitems != 8)
	    || (memcmp(listProp.value, "\0middle\0", 8) != 0)
	    || !XTextPropertyToStringList(&listProp, &stringList,
		    &stringCount)
	    || (stringCount != 3)
	    || (strcmp(stringList[0], "") != 0)
	    || (strcmp(stringList[1], "middle") != 0)
	    || (strcmp(stringList[2], "") != 0)) {
	goto cleanup;
    }
    XFreeStringList(stringList);
    stringList = NULL;
    stringCount = -1;

    mbValues[0] = (char *)"compound";
    utf8Values[0] = (char *)"utf8";
    stdValues[0] = (char *)"caf\303\251";
    if ((XmbTextListToTextProperty(&x11wasm_browserDisplay.display, mbValues, 1,
	    XCompoundTextStyle, &mbProp) != Success)
	    || (mbProp.encoding != BrowserCompoundTextAtom())
	    || (XmbTextPropertyToTextList(&x11wasm_browserDisplay.display, &mbProp,
		    &stringList, &stringCount) != Success)
	    || (stringCount != 1) || (strcmp(stringList[0], "compound") != 0)) {
	goto cleanup;
    }
    XFreeStringList(stringList);
    stringList = NULL;
    stringCount = -1;
    if ((Xutf8TextListToTextProperty(&x11wasm_browserDisplay.display, stdValues, 1,
	    XStdICCTextStyle, &stdProp) != Success)
	    || (stdProp.encoding != XA_STRING)
	    || (stdProp.nitems != 4)
	    || (memcmp(stdProp.value, "caf\351", 4) != 0)
	    || (Xutf8TextPropertyToTextList(&x11wasm_browserDisplay.display, &stdProp,
		    &stringList, &stringCount) != Success)
	    || (stringCount != 1)
	    || (strcmp(stringList[0], "caf\303\251") != 0)) {
	goto cleanup;
    }
    XFreeStringList(stringList);
    stringList = NULL;
    stringCount = -1;
    XFree(stdProp.value);
    memset(&stdProp, 0, sizeof(stdProp));
    stdValues[0] = (char *)"\346\227\245\346\234\254";
    if ((Xutf8TextListToTextProperty(&x11wasm_browserDisplay.display, stdValues, 1,
	    XStdICCTextStyle, &stdProp) != Success)
	    || (stdProp.encoding != BrowserCompoundTextAtom())
	    || (Xutf8TextPropertyToTextList(&x11wasm_browserDisplay.display, &stdProp,
		    &stringList, &stringCount) != Success)
	    || (stringCount != 1)
	    || (strcmp(stringList[0], "\346\227\245\346\234\254") != 0)) {
	goto cleanup;
    }
    XFreeStringList(stringList);
    stringList = NULL;
    stringCount = -1;
    XFree(stdProp.value);
    memset(&stdProp, 0, sizeof(stdProp));
    stdValues[0] = (char *)"\360\237\230\200";
    if ((Xutf8TextListToTextProperty(&x11wasm_browserDisplay.display, stdValues, 1,
	    XStdICCTextStyle, &stdProp) != Success)
	    || (stdProp.encoding != BrowserCompoundTextAtom())
	    || (Xutf8TextPropertyToTextList(&x11wasm_browserDisplay.display, &stdProp,
		    &stringList, &stringCount) != Success)
	    || (stringCount != 1)
	    || (strcmp(stringList[0], "\360\237\230\200") != 0)) {
	goto cleanup;
    }
    XFreeStringList(stringList);
    stringList = NULL;
    stringCount = -1;
    XFree(stdProp.value);
    memset(&stdProp, 0, sizeof(stdProp));
    if ((Xutf8TextListToTextProperty(&x11wasm_browserDisplay.display, utf8Values, 1,
	    XUTF8StringStyle, &utf8Prop) != Success)
	    || (utf8Prop.encoding != BrowserUtf8StringAtom())
	    || (Xutf8TextPropertyToTextList(&x11wasm_browserDisplay.display, &utf8Prop,
		    &stringList, &stringCount) != Success)
	    || (stringCount != 1) || (strcmp(stringList[0], "utf8") != 0)) {
	goto cleanup;
    }
    XFreeStringList(stringList);
    stringList = NULL;

    wideValues[0] = wideValue;
    if ((XwcTextListToTextProperty(&x11wasm_browserDisplay.display, wideValues, 1,
	    XUTF8StringStyle, &wideProp) != Success)
	    || (wideProp.encoding != BrowserUtf8StringAtom())
	    || (XwcTextPropertyToTextList(&x11wasm_browserDisplay.display, &wideProp,
		    &wideList, &wideCount) != Success)
	    || (wideCount != 1) || (wcscmp(wideList[0], wideValue) != 0)) {
	goto cleanup;
    }
    XwcFreeStringList(wideList);
    wideList = NULL;
    wideCount = -1;
    XFree(wideProp.value);
    memset(&wideProp, 0, sizeof(wideProp));
    wideValues[0] = astralWideValue;
    if ((XwcTextListToTextProperty(&x11wasm_browserDisplay.display, wideValues, 1,
	    XUTF8StringStyle, &wideProp) != Success)
	    || (wideProp.encoding != BrowserUtf8StringAtom())
	    || (XwcTextPropertyToTextList(&x11wasm_browserDisplay.display, &wideProp,
		    &wideList, &wideCount) != Success)
	    || (wideCount != 1)
	    || (wcscmp(wideList[0], astralWideValue) != 0)) {
	goto cleanup;
    }
    XwcFreeStringList(wideList);
    wideList = NULL;
    wideCount = -1;

    listedFontNames = XListFonts(&x11wasm_browserDisplay.display,
	    "-*-Courier-*-*-*-*-*-*-*-*-*-*-*-*", 10, &listedFontCount);
    if ((listedFontNames == NULL) || (listedFontCount < 1)
	    || (strstr(listedFontNames[0], "Courier") == NULL)) {
	goto cleanup;
    }
    XFreeFontNames(listedFontNames);
    listedFontNames = NULL;
    listedFontCount = -1;
    listedFontNames = XListFonts(&x11wasm_browserDisplay.display,
	    "-*-NoSuchFamily-*-*-*-*-*-*-*-*-*-*-*-*", 10,
	    &listedFontCount);
    if ((listedFontNames != NULL) || (listedFontCount != 0)) {
	goto cleanup;
    }
    listedFontCount = -1;
    listedFontNames = XListFonts(&x11wasm_browserDisplay.display, "*", 1,
	    &listedFontCount);
    if ((listedFontNames == NULL) || (listedFontCount != 1)
	    || (listedFontNames[0] == NULL) || (listedFontNames[1] != NULL)) {
	goto cleanup;
    }
    XFreeFontNames(listedFontNames);
    listedFontNames = NULL;
    listedFontCount = -1;
    listedFontNames = XListFonts(&x11wasm_browserDisplay.display,
	    "CustomBrowserFamily", 10, &listedFontCount);
    if ((listedFontNames == NULL) || (listedFontCount != 1)
	    || (strstr(listedFontNames[0], "CustomBrowserFamily") == NULL)) {
	goto cleanup;
    }
    XFreeFontNames(listedFontNames);
    listedFontNames = NULL;

    listedFontInfoNames = XListFontsWithInfo(&x11wasm_browserDisplay.display,
	    "-*-Courier-*-*-*-*-*-*-*-*-*-*-*-*", 10,
	    &listedFontInfoCount, &listedFontInfo);
    if ((listedFontInfoNames == NULL) || (listedFontInfo == NULL)
	    || (listedFontInfoCount < 1)
	    || (strstr(listedFontInfoNames[0], "Courier") == NULL)
	    || (listedFontInfo[0].ascent <= 0)
	    || (listedFontInfo[0].descent <= 0)
	    || (listedFontInfo[0].n_properties <= 0)
	    || !XGetFontProperty(&listedFontInfo[0], XA_FONT,
		    &fontPropertyValue)
	    || (fontPropertyValue == None)) {
	goto cleanup;
    }
    XFreeFontInfo(listedFontInfoNames, listedFontInfo,
	    listedFontInfoCount);
    listedFontInfoNames = NULL;
    listedFontInfo = NULL;
    listedFontInfoCount = -1;
    listedFontInfoNames = XListFontsWithInfo(&x11wasm_browserDisplay.display,
	    "-*-NoSuchFamily-*-*-*-*-*-*-*-*-*-*-*-*", 10,
	    &listedFontInfoCount, &listedFontInfo);
    if ((listedFontInfoNames != NULL) || (listedFontInfo != NULL)
	    || (listedFontInfoCount != 0)) {
	goto cleanup;
    }
    listedFontInfoCount = -1;

    fontPathList = XGetFontPath(&x11wasm_browserDisplay.display, &fontPathCount);
    if ((fontPathList == NULL) || (fontPathCount < 1)
	    || (fontPathList[0] == NULL)) {
	goto cleanup;
    }
    XFreeFontPath(fontPathList);
    fontPathList = NULL;
    fontPathCount = -1;
    if (XSetFontPath(&x11wasm_browserDisplay.display, customFontPath, 2)
	    != Success) {
	goto cleanup;
    }
    fontPathList = XGetFontPath(&x11wasm_browserDisplay.display, &fontPathCount);
    if ((fontPathList == NULL) || (fontPathCount != 2)
	    || (strcmp(fontPathList[0], customFontPath[0]) != 0)
	    || (strcmp(fontPathList[1], customFontPath[1]) != 0)
	    || (fontPathList[2] != NULL)) {
	goto cleanup;
    }
    XFreeFontPath(fontPathList);
    fontPathList = NULL;
    fontPathCount = -1;
    if (XSetFontPath(&x11wasm_browserDisplay.display, NULL, 0) != Success) {
	goto cleanup;
    }
    fontPathList = XGetFontPath(&x11wasm_browserDisplay.display, &fontPathCount);
    if ((fontPathList == NULL) || (fontPathCount < 1)
	    || (fontPathList[0] == NULL)) {
	goto cleanup;
    }
    XFreeFontPath(fontPathList);
    fontPathList = NULL;
    fontPathCount = -1;
    BrowserClearFontPath();

    fontSet = XCreateFontSet(&x11wasm_browserDisplay.display, "fixed, Courier",
	    &missingCharsets, &missingCharsetCount, &defaultString);
    fontSetExtents = XExtentsOfFontSet(fontSet);
    fontSetFontCount = XFontsOfFontSet(fontSet, &fontStructList,
	    &fontNameList);
    if ((fontSet == NULL) || (missingCharsets != NULL)
	    || (missingCharsetCount != 0) || (defaultString == NULL)
	    || (strcmp(defaultString, "") != 0)
	    || (fontSetExtents == NULL)
	    || (fontSetExtents->max_logical_extent.width == 0)
	    || (XBaseFontNameListOfFontSet(fontSet) == NULL)
	    || (strcmp(XBaseFontNameListOfFontSet(fontSet), "fixed, Courier")
		    != 0)
	    || (XLocaleOfFontSet(fontSet) == NULL)
	    || (XLocaleOfFontSet(fontSet)[0] == '\0')
	    || XContextDependentDrawing(fontSet)
	    || XDirectionalDependentDrawing(fontSet)
	    || XContextualDrawing(fontSet)
	    || (fontSetFontCount != 2)
	    || (fontStructList == NULL) || (fontStructList[0] == NULL)
	    || (fontStructList[1] == NULL)
	    || (fontNameList == NULL) || (fontNameList[0] == NULL)
	    || (fontNameList[1] == NULL)
	    || (fontNameList[0][0] == '\0')
	    || (strstr(fontNameList[1], "Courier") == NULL)
	    || (fontStructList[0]->max_bounds.width
		    != (short)fontSetExtents->max_logical_extent.width)
	    || (XTextWidth(fontStructList[0], "abc", 3) <= 0)
	    || (XTextWidth(fontStructList[1], "abc", 3) <= 0)) {
	goto cleanup;
    }
    fontUtf8Width = Xutf8TextEscapement(fontSet, "abc", 3);
    fontWideWidth = XwcTextEscapement(fontSet, fontWideText, 2);
    if ((fontUtf8Width <= 0) || (fontWideWidth <= 0)
	    || (XmbTextEscapement(fontSet, "abc", 3) != fontUtf8Width)
	    || (Xutf8TextExtents(fontSet, "abc", 3, &fontInkExtent,
		    &fontLogicalExtent) != fontUtf8Width)
	    || (fontLogicalExtent.width != (unsigned short)fontUtf8Width)
	    || (fontLogicalExtent.height == 0)
	    || (fontInkExtent.width != fontLogicalExtent.width)
	    || (XmbTextExtents(fontSet, "abc", 3, NULL,
		    &fontOverallLogicalExtent) != fontUtf8Width)
	    || (fontOverallLogicalExtent.width
		    != (unsigned short)fontUtf8Width)
	    || (XwcTextExtents(fontSet, fontWideText, 2, NULL,
		    &fontOverallLogicalExtent) != fontWideWidth)
	    || (fontOverallLogicalExtent.width
		    != (unsigned short)fontWideWidth)
	    || (Xutf8TextPerCharExtents(fontSet, "abc", 3, fontPerCharInk,
		    fontPerCharLogical, 2, &fontCharCount,
		    &fontOverallInkExtent, &fontOverallLogicalExtent) != False)
	    || (fontCharCount != 3)
	    || (fontOverallLogicalExtent.width
		    != (unsigned short)fontUtf8Width)
	    || (Xutf8TextPerCharExtents(fontSet, "abc", 3, fontPerCharInk,
		    fontPerCharLogical, 4, &fontCharCount,
		    &fontOverallInkExtent, &fontOverallLogicalExtent) != True)
	    || (fontCharCount != 3)
	    || (fontPerCharLogical[0].width == 0)
	    || (fontPerCharLogical[1].x
		    != (short)fontPerCharLogical[0].width)
	    || (fontPerCharInk[2].height != fontPerCharLogical[2].height)
	    || (XmbTextPerCharExtents(fontSet, "abc", 3, fontPerCharInk,
		    fontPerCharLogical, 4, &fontCharCount,
		    &fontOverallInkExtent, &fontOverallLogicalExtent) != True)
	    || (fontCharCount != 3)
	    || (fontOverallLogicalExtent.width
		    != (unsigned short)fontUtf8Width)
	    || (fontPerCharLogical[2].x
		    != (short)(fontPerCharLogical[0].width
			    + fontPerCharLogical[1].width))
	    || (XwcTextPerCharExtents(fontSet, fontWideText, 2,
		    fontPerCharInk, fontPerCharLogical, 4, &fontCharCount,
		    NULL, &fontOverallLogicalExtent) != True)
	    || (fontCharCount != 2)
	    || (fontOverallLogicalExtent.width
		    != (unsigned short)fontWideWidth)) {
	goto cleanup;
    }
    memset(longText, 'W', sizeof(longText));
    fontLongPerCharLogical = (XRectangle *)ckalloc(sizeof(XRectangle)
	    * sizeof(longText));
    memset(fontLongPerCharLogical, 0, sizeof(XRectangle) * sizeof(longText));
    fontLongWidth = Xutf8TextEscapement(fontSet, longText,
	    (int)sizeof(longText));
    fontLongClampedWidth = (fontLongWidth > (int)USHRT_MAX)
	    ? USHRT_MAX : (unsigned short)fontLongWidth;
    if ((fontLongWidth <= SHRT_MAX)
	    || (Xutf8TextExtents(fontSet, longText, (int)sizeof(longText),
		    &fontInkExtent, &fontLogicalExtent) != fontLongWidth)
	    || (fontLogicalExtent.width != fontLongClampedWidth)
	    || (Xutf8TextPerCharExtents(fontSet, longText,
		    (int)sizeof(longText), NULL, fontLongPerCharLogical,
		    (int)sizeof(longText), &fontCharCount,
		    &fontOverallInkExtent, &fontOverallLogicalExtent) != True)
	    || (fontCharCount != (int)sizeof(longText))
	    || (fontOverallLogicalExtent.width != fontLongClampedWidth)
	    || (fontLongPerCharLogical[sizeof(longText) - 1U].x
		    != SHRT_MAX)) {
	goto cleanup;
    }
    textPixmap = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 96, 32,
	    (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display, screen));
    textGC = (textPixmap != None)
	    ? XCreateGC(&x11wasm_browserDisplay.display, textPixmap, 0, NULL)
	    : NULL;
    if ((textPixmap == None) || (textGC == NULL)
	    || (XSetForeground(&x11wasm_browserDisplay.display, textGC, 0x00ff0000UL)
		    != Success)
	    || (XSetBackground(&x11wasm_browserDisplay.display, textGC, 0x00334455UL)
		    != Success)) {
	goto cleanup;
    }
    Xutf8DrawString(&x11wasm_browserDisplay.display, (Drawable)textPixmap, fontSet,
	    textGC, 1, 12, "utf8", 4);
    XmbDrawString(&x11wasm_browserDisplay.display, (Drawable)textPixmap, fontSet,
	    textGC, 1, 20, "mb", 2);
    XwcDrawString(&x11wasm_browserDisplay.display, (Drawable)textPixmap, fontSet,
	    textGC, 28, 20, fontDrawWideText, 1);
    {
	XmbTextItem utf8Items[2];
	XwcTextItem wideItems[1];

	memset(utf8Items, 0, sizeof(utf8Items));
	memset(wideItems, 0, sizeof(wideItems));
	utf8Items[0].chars = (char *)"A";
	utf8Items[0].nchars = 1;
	utf8Items[0].delta = 1;
	utf8Items[0].font_set = fontSet;
	utf8Items[1].chars = (char *)"B";
	utf8Items[1].nchars = 1;
	utf8Items[1].font_set = fontSet;
	Xutf8DrawText(&x11wasm_browserDisplay.display, (Drawable)textPixmap, textGC,
		1, 28, utf8Items, 2);
	XmbDrawText(&x11wasm_browserDisplay.display, (Drawable)textPixmap, textGC,
		32, 28, utf8Items, 2);
	wideItems[0].chars = fontDrawWideText;
	wideItems[0].nchars = 1;
	wideItems[0].font_set = fontSet;
	XwcDrawText(&x11wasm_browserDisplay.display, (Drawable)textPixmap, textGC,
		64, 28, wideItems, 1);
    }
    Xutf8DrawImageString(&x11wasm_browserDisplay.display, (Drawable)textPixmap,
	    fontSet, textGC, 4, 24, " ", 1);
    XmbDrawImageString(&x11wasm_browserDisplay.display, (Drawable)textPixmap,
	    fontSet, textGC, 20, 24, " ", 1);
    XwcDrawImageString(&x11wasm_browserDisplay.display, (Drawable)textPixmap,
	    fontSet, textGC, 36, 24, fontDrawWideSpace, 1);
    (void)XFlush(&x11wasm_browserDisplay.display);
    textReadback = XGetImage(&x11wasm_browserDisplay.display, textPixmap, 4,
	    24 + fontLogicalExtent.y, 40, 1, AllPlanes, ZPixmap);
    if ((textReadback == NULL)
	    || ((XGetPixel(textReadback, 0, 0) & 0x00ffffffUL)
		    != 0x00334455UL)
	    || ((XGetPixel(textReadback, 16, 0) & 0x00ffffffUL)
		    != 0x00334455UL)
	    || ((XGetPixel(textReadback, 32, 0) & 0x00ffffffUL)
		    != 0x00334455UL)) {
	goto cleanup;
    }
    (void)XDestroyImage(textReadback);
    textReadback = NULL;
    (void)XFreeGC(&x11wasm_browserDisplay.display, textGC);
    textGC = NULL;
    (void)XFreePixmap(&x11wasm_browserDisplay.display, textPixmap);
    textPixmap = None;

    inputMethod = XOpenIM(&x11wasm_browserDisplay.display, NULL, NULL, NULL);
    testCursor = XCreateFontCursor(&x11wasm_browserDisplay.display, XC_watch);
    if (testCursor == None) {
	goto cleanup;
    }
    preeditArea.x = 1;
    preeditArea.y = 2;
    preeditArea.width = 80;
    preeditArea.height = 20;
    preeditAreaNeeded.x = 3;
    preeditAreaNeeded.y = 4;
    preeditAreaNeeded.width = 90;
    preeditAreaNeeded.height = 30;
    statusArea.x = 5;
    statusArea.y = 6;
    statusArea.width = 70;
    statusArea.height = 16;
    preeditSpot.x = 9;
    preeditSpot.y = 13;
    preeditAttributes = XVaCreateNestedList(0,
	    XNArea, &preeditArea,
	    XNAreaNeeded, &preeditAreaNeeded,
	    XNSpotLocation, &preeditSpot,
	    XNForeground, preeditForeground,
	    XNBackground, preeditBackground,
	    XNFontSet, fontSet,
	    XNLineSpace, preeditLineSpace,
	    XNCursor, testCursor,
	    NULL);
    statusAttributes = XVaCreateNestedList(0,
	    XNArea, &statusArea,
	    XNBackground, statusBackground,
	    NULL);
    inputContext = XCreateIC(inputMethod,
	    XNInputStyle, XIMPreeditPosition | XIMStatusNothing,
	    XNClientWindow, x11wasm_browserDisplay.rootWindow,
	    XNFocusWindow, x11wasm_browserDisplay.rootWindow,
	    XNPreeditAttributes, preeditAttributes,
	    XNStatusAttributes, statusAttributes,
	    NULL);
    XFree(preeditAttributes);
    preeditAttributes = NULL;
    XFree(statusAttributes);
    statusAttributes = NULL;
    preeditFontSetReturn = NULL;
    preeditForegroundReturn = 0;
    preeditBackgroundReturn = 0;
    preeditLineSpaceReturn = 0;
    preeditCursorReturn = None;
    statusBackgroundReturn = 0;
    preeditAttributes = XVaCreateNestedList(0,
	    XNArea, &preeditAreaReturn,
	    XNAreaNeeded, &preeditAreaNeededReturn,
	    XNSpotLocation, &preeditSpotReturn,
	    XNForeground, &preeditForegroundReturn,
	    XNBackground, &preeditBackgroundReturn,
	    XNFontSet, &preeditFontSetReturn,
	    XNLineSpace, &preeditLineSpaceReturn,
	    XNCursor, &preeditCursorReturn,
	    NULL);
    statusAttributes = XVaCreateNestedList(0,
	    XNArea, &statusAreaReturn,
	    XNBackground, &statusBackgroundReturn,
	    NULL);
    if ((inputMethod == NULL) || (inputContext == NULL)
	    || (XGetICValues(inputContext, XNInputStyle, &icInputStyleReturn,
		    XNPreeditAttributes, preeditAttributes,
		    XNStatusAttributes, statusAttributes, NULL) != NULL)
	    || (icInputStyleReturn
		    != (XIMPreeditPosition | XIMStatusNothing))
	    || !preeditAreaReturn || (preeditAreaReturn->x != 1) || (preeditAreaReturn->y != 2)
	    || (preeditAreaReturn->width != 80)
	    || (preeditAreaReturn->height != 20)
	    || !preeditAreaNeededReturn || (preeditAreaNeededReturn->x != 3)
	    || (preeditAreaNeededReturn->y != 4)
	    || (preeditAreaNeededReturn->width != 90)
	    || (preeditAreaNeededReturn->height != 30)
	    || !preeditSpotReturn || (preeditSpotReturn->x != 9) || (preeditSpotReturn->y != 13)
	    || (preeditForegroundReturn != preeditForeground)
	    || (preeditBackgroundReturn != preeditBackground)
	    || (preeditFontSetReturn != fontSet)
	    || (preeditLineSpaceReturn != preeditLineSpace)
	    || (preeditCursorReturn != testCursor)
	    || !statusAreaReturn || (statusAreaReturn->x != 5) || (statusAreaReturn->y != 6)
	    || (statusAreaReturn->width != 70)
	    || (statusAreaReturn->height != 16)
	    || (statusBackgroundReturn != statusBackground)) {
	goto cleanup;
    }
    XFree(preeditAttributes);
    preeditAttributes = NULL;
    XFree(statusAttributes);
    statusAttributes = NULL;
    (void)XFreeCursor(&x11wasm_browserDisplay.display, testCursor);
    testCursor = None;

    XFree(preeditSpotReturn);
    preeditSpotReturn = NULL;
    preeditSpot.x = 21;
    preeditSpot.y = 34;
    preeditAttributes = XVaCreateNestedList(0, XNSpotLocation, &preeditSpot,
	    NULL);
    if (XSetICValues(inputContext, XNPreeditAttributes, preeditAttributes,
	    NULL) != NULL) {
	goto cleanup;
    }
    XFree(preeditAttributes);
    preeditAttributes = NULL;
    preeditFontSetReturn = NULL;
    preeditAttributes = XVaCreateNestedList(0,
	    XNSpotLocation, &preeditSpotReturn,
	    XNFontSet, &preeditFontSetReturn,
	    NULL);
    if ((XGetICValues(inputContext, XNPreeditAttributes, preeditAttributes,
		    NULL) != NULL)
	    || !preeditSpotReturn || (preeditSpotReturn->x != 21) || (preeditSpotReturn->y != 34)
	    || (preeditFontSetReturn != fontSet)) {
	goto cleanup;
    }
    XFree(preeditAttributes);
    preeditAttributes = NULL;
    XDestroyIC(inputContext);
    inputContext = XCreateIC(inputMethod,
	    XNInputStyle, XIMPreeditPosition | XIMStatusNothing,
	    XNClientWindow, x11wasm_browserDisplay.rootWindow,
	    XNFocusWindow, x11wasm_browserDisplay.rootWindow,
	    NULL);
    preeditFontSetReturn = fontSet;
    preeditAttributes = XVaCreateNestedList(0, XNFontSet,
	    &preeditFontSetReturn, NULL);
    if ((inputContext == NULL)
	    || (XGetICValues(inputContext, XNPreeditAttributes,
		    preeditAttributes, NULL) != NULL)
	    || (preeditFontSetReturn != NULL)) {
	goto cleanup;
    }
    XFree(preeditAttributes);
    preeditAttributes = NULL;
    XDestroyIC(inputContext);
    inputContext = NULL;
    (void)XCloseIM(inputMethod);
    inputMethod = NULL;

    titleValues[0] = (char *)"Roundtrip Title";
    iconValues[0] = (char *)"Roundtrip Icon";
    machineValues[0] = (char *)"browser-host";
    customValues[0] = (char *)"custom text";
    commandArgv[0] = (char *)"x11wasm-test";
    commandArgv[1] = (char *)"x11-app";
    if (!XStringListToTextProperty(titleValues, 1, &titleProp)
	    || !XStringListToTextProperty(iconValues, 1, &iconProp)
	    || !XStringListToTextProperty(machineValues, 1, &machineProp)
	    || !XStringListToTextProperty(customValues, 1, &customProp)) {
	goto cleanup;
    }
    classHint.res_name = (char *)"x11wasm";
    classHint.res_class = (char *)"X11WasmTest";
    normalHints.flags = PMinSize | PMaxSize | PResizeInc | PBaseSize;
    normalHints.min_width = 12;
    normalHints.min_height = 13;
    normalHints.max_width = 240;
    normalHints.max_height = 241;
    normalHints.width_inc = 2;
    normalHints.height_inc = 3;
    normalHints.base_width = 10;
    normalHints.base_height = 11;
    wmHints.flags = InputHint | StateHint;
    wmHints.input = True;
    wmHints.initial_state = NormalState;
    XSetWMProperties(&x11wasm_browserDisplay.display, window, &titleProp, &iconProp,
	    commandArgv, 2, &normalHints, &wmHints, &classHint);
    if (!XGetWMName(&x11wasm_browserDisplay.display, window, &readProp)
	    || !BrowserTestTextPropertyEquals(&readProp, "Roundtrip Title")) {
	goto cleanup;
    }
    XFree(readProp.value);
    memset(&readProp, 0, sizeof(readProp));
    if (!XGetWMIconName(&x11wasm_browserDisplay.display, window, &readProp)
	    || !BrowserTestTextPropertyEquals(&readProp, "Roundtrip Icon")) {
	goto cleanup;
    }
    XFree(readProp.value);
    memset(&readProp, 0, sizeof(readProp));
    if (!XGetClassHint(&x11wasm_browserDisplay.display, window, &classHintReturn)
	    || (strcmp(classHintReturn.res_name, "x11wasm") != 0)
	    || (strcmp(classHintReturn.res_class, "X11WasmTest") != 0)) {
	goto cleanup;
    }
    XFree(classHintReturn.res_name);
    XFree(classHintReturn.res_class);
    memset(&classHintReturn, 0, sizeof(classHintReturn));
    malformedPropertyData[0] = (unsigned int)XA_WM_CLASS;
    malformedPropertyData[1] = (unsigned int)XA_WM_COMMAND;
    malformedPropertyData[2] = (unsigned int)XA_WM_HINTS;
    malformedPropertyData[3] = (unsigned int)XA_WM_NORMAL_HINTS;
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window, XA_WM_CLASS,
		    XA_ATOM, 32, PropModeReplace,
		    (const unsigned char *)malformedPropertyData, 1)
	    != Success)
	    || XGetClassHint(&x11wasm_browserDisplay.display, window,
		    &classHintReturn)
	    || (classHintReturn.res_name != NULL)
	    || (classHintReturn.res_class != NULL)) {
	goto cleanup;
    }
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window, XA_WM_CLASS,
		    XA_STRING, 32, PropModeReplace,
		    (const unsigned char *)malformedPropertyData, 1)
	    != Success)
	    || XGetClassHint(&x11wasm_browserDisplay.display, window,
		    &classHintReturn)
	    || (classHintReturn.res_name != NULL)
	    || (classHintReturn.res_class != NULL)) {
	goto cleanup;
    }
    if (!XGetCommand(&x11wasm_browserDisplay.display, window, &commandArgvReturn,
	    &commandArgcReturn)
	    || (commandArgcReturn != 2)
	    || (strcmp(commandArgvReturn[0], "x11wasm-test") != 0)
	    || (strcmp(commandArgvReturn[1], "x11-app") != 0)) {
	goto cleanup;
    }
    XFreeStringList(commandArgvReturn);
    commandArgvReturn = NULL;
    commandArgcReturn = -1;
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window, XA_WM_COMMAND,
		    XA_ATOM, 32, PropModeReplace,
		    (const unsigned char *)malformedPropertyData, 1)
	    != Success)
	    || XGetCommand(&x11wasm_browserDisplay.display, window,
		    &commandArgvReturn, &commandArgcReturn)
	    || (commandArgcReturn != 0) || (commandArgvReturn != NULL)) {
	goto cleanup;
    }
    commandArgcReturn = -1;
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window, XA_WM_COMMAND,
		    XA_STRING, 32, PropModeReplace,
		    (const unsigned char *)malformedPropertyData, 1)
	    != Success)
	    || XGetCommand(&x11wasm_browserDisplay.display, window,
		    &commandArgvReturn, &commandArgcReturn)
	    || (commandArgcReturn != 0) || (commandArgvReturn != NULL)) {
	goto cleanup;
    }
    if (XSetCommand(&x11wasm_browserDisplay.display, window, commandArgv, 2)
	    != Success) {
	goto cleanup;
    }
    commandArgcReturn = -1;
    wmHintsReturn = XGetWMHints(&x11wasm_browserDisplay.display, window);
    if ((wmHintsReturn == NULL)
	    || (wmHintsReturn->flags != wmHints.flags)
	    || (wmHintsReturn->input != True)
	    || (wmHintsReturn->initial_state != NormalState)) {
	goto cleanup;
    }
    XFree(wmHintsReturn);
    wmHintsReturn = NULL;
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window, XA_WM_HINTS,
		    XA_ATOM, 32, PropModeReplace,
		    (const unsigned char *)malformedPropertyData, 1)
	    != Success)
	    || (XGetWMHints(&x11wasm_browserDisplay.display, window) != NULL)) {
	goto cleanup;
    }
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window, XA_WM_HINTS,
		    XA_WM_HINTS, 8, PropModeReplace,
		    (const unsigned char *)"bad", 3) != Success)
	    || (XGetWMHints(&x11wasm_browserDisplay.display, window) != NULL)) {
	goto cleanup;
    }
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window, XA_WM_HINTS,
		    XA_WM_HINTS, 32, PropModeReplace,
		    (const unsigned char *)malformedPropertyData, 1)
	    != Success)
	    || (XGetWMHints(&x11wasm_browserDisplay.display, window) != NULL)) {
	goto cleanup;
    }
    if (XSetWMHints(&x11wasm_browserDisplay.display, window, &wmHints) != Success) {
	goto cleanup;
    }
    if (XSetWMHints(&x11wasm_browserDisplay.display, window, NULL) != Success) {
	goto cleanup;
    }
    wmHintsReturn = XGetWMHints(&x11wasm_browserDisplay.display, window);
    if (wmHintsReturn != NULL) {
	goto cleanup;
    }
    if (XSetWMHints(&x11wasm_browserDisplay.display, window, &wmHints) != Success) {
	goto cleanup;
    }
    wmHintsReturn = XGetWMHints(&x11wasm_browserDisplay.display, window);
    if ((wmHintsReturn == NULL)
	    || (wmHintsReturn->flags != wmHints.flags)
	    || (wmHintsReturn->input != True)
	    || (wmHintsReturn->initial_state != NormalState)) {
	goto cleanup;
    }
    XFree(wmHintsReturn);
    wmHintsReturn = NULL;
    if (!XGetWMNormalHints(&x11wasm_browserDisplay.display, window,
	    &normalHintsReturn, &suppliedHints)
	    || (suppliedHints != allSizeHintsSupplied)
	    || (normalHintsReturn.flags != normalHints.flags)
	    || (normalHintsReturn.min_width != 12)
	    || (normalHintsReturn.min_height != 13)
	    || (normalHintsReturn.max_width != 240)
	    || (normalHintsReturn.max_height != 241)
	    || (normalHintsReturn.width_inc != 2)
	    || (normalHintsReturn.height_inc != 3)
	    || (normalHintsReturn.base_width != 10)
	    || (normalHintsReturn.base_height != 11)) {
	goto cleanup;
    }
    suppliedHints = -1;
    memset(&normalHintsReturn, 0xff, sizeof(normalHintsReturn));
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window, XA_WM_NORMAL_HINTS,
		    XA_ATOM, 32, PropModeReplace,
		    (const unsigned char *)malformedPropertyData, 1)
	    != Success)
	    || XGetWMNormalHints(&x11wasm_browserDisplay.display, window,
		    &normalHintsReturn, &suppliedHints)
	    || (suppliedHints != 0) || (normalHintsReturn.flags != 0)) {
	goto cleanup;
    }
    suppliedHints = -1;
    memset(&normalHintsReturn, 0xff, sizeof(normalHintsReturn));
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window, XA_WM_NORMAL_HINTS,
		    XA_WM_SIZE_HINTS, 8, PropModeReplace,
		    (const unsigned char *)"bad", 3) != Success)
	    || XGetWMNormalHints(&x11wasm_browserDisplay.display, window,
		    &normalHintsReturn, &suppliedHints)
	    || (suppliedHints != 0) || (normalHintsReturn.flags != 0)) {
	goto cleanup;
    }
    suppliedHints = -1;
    memset(&normalHintsReturn, 0xff, sizeof(normalHintsReturn));
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window, XA_WM_NORMAL_HINTS,
		    XA_WM_SIZE_HINTS, 32, PropModeReplace,
		    (const unsigned char *)malformedPropertyData, 1)
	    != Success)
	    || XGetWMNormalHints(&x11wasm_browserDisplay.display, window,
		    &normalHintsReturn, &suppliedHints)
	    || (suppliedHints != 0) || (normalHintsReturn.flags != 0)) {
	goto cleanup;
    }
    XSetWMNormalHints(&x11wasm_browserDisplay.display, window, &normalHints);
    memset(oldSizeHints, 0, sizeof(oldSizeHints));
    oldSizeHintsFlags = USPosition | USSize | PMinSize | PMaxSize
	    | PResizeInc | PAspect | PBaseSize | PWinGravity | (1L << 30);
    oldSizeHints[0] = (unsigned int)oldSizeHintsFlags;
    oldSizeHints[5] = 21;
    oldSizeHints[6] = 22;
    oldSizeHints[7] = 421;
    oldSizeHints[8] = 422;
    oldSizeHints[9] = 4;
    oldSizeHints[10] = 5;
    oldSizeHints[11] = 3;
    oldSizeHints[12] = 2;
    oldSizeHints[13] = 16;
    oldSizeHints[14] = 9;
    suppliedHints = -1;
    memset(&normalHintsReturn, 0xff, sizeof(normalHintsReturn));
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window, XA_WM_NORMAL_HINTS,
	    XA_WM_SIZE_HINTS, 32, PropModeReplace,
	    (const unsigned char *)oldSizeHints, 15) != Success)
	    || !XGetWMSizeHints(&x11wasm_browserDisplay.display, window,
		    &normalHintsReturn, &suppliedHints, XA_WM_NORMAL_HINTS)
	    || (suppliedHints != oldSizeHintsSupplied)
	    || (normalHintsReturn.flags != (oldSizeHintsFlags
		    & oldSizeHintsSupplied))
	    || (normalHintsReturn.min_width != 21)
	    || (normalHintsReturn.min_height != 22)
	    || (normalHintsReturn.max_width != 421)
	    || (normalHintsReturn.max_height != 422)
	    || (normalHintsReturn.width_inc != 4)
	    || (normalHintsReturn.height_inc != 5)
	    || (normalHintsReturn.min_aspect.x != 3)
	    || (normalHintsReturn.min_aspect.y != 2)
	    || (normalHintsReturn.max_aspect.x != 16)
	    || (normalHintsReturn.max_aspect.y != 9)
	    || (normalHintsReturn.base_width != 0)
	    || (normalHintsReturn.base_height != 0)
	    || (normalHintsReturn.win_gravity != 0)) {
	goto cleanup;
    }
    XSetWMSizeHints(&x11wasm_browserDisplay.display, window, NULL,
	    XA_WM_NORMAL_HINTS);
    suppliedHints = -1;
    memset(&normalHintsReturn, 0, sizeof(normalHintsReturn));
    if (XGetWMNormalHints(&x11wasm_browserDisplay.display, window,
	    &normalHintsReturn, &suppliedHints) || (suppliedHints != 0)) {
	goto cleanup;
    }
    XSetWMNormalHints(&x11wasm_browserDisplay.display, window, &normalHints);
    memset(&normalHintsReturn, 0, sizeof(normalHintsReturn));
    suppliedHints = 0;
    if (!XGetWMNormalHints(&x11wasm_browserDisplay.display, window,
	    &normalHintsReturn, &suppliedHints)
	    || (suppliedHints != allSizeHintsSupplied)
	    || (normalHintsReturn.flags != normalHints.flags)
	    || (normalHintsReturn.min_width != 12)
	    || (normalHintsReturn.min_height != 13)
	    || (normalHintsReturn.max_width != 240)
	    || (normalHintsReturn.max_height != 241)
	    || (normalHintsReturn.width_inc != 2)
	    || (normalHintsReturn.height_inc != 3)
	    || (normalHintsReturn.base_width != 10)
	    || (normalHintsReturn.base_height != 11)) {
	goto cleanup;
    }
    XSetWMClientMachine(&x11wasm_browserDisplay.display, window, &machineProp);
    if (!XGetWMClientMachine(&x11wasm_browserDisplay.display, window, &readProp)
	    || !BrowserTestTextPropertyEquals(&readProp, "browser-host")) {
	goto cleanup;
    }
    XFree(readProp.value);
    memset(&readProp, 0, sizeof(readProp));
    customTextAtom = XInternAtom(&x11wasm_browserDisplay.display,
	    "X11_WASM_TEST_TEXT_PROPERTY", False);
    XSetTextProperty(&x11wasm_browserDisplay.display, window, &customProp,
	    customTextAtom);
    if (!XGetTextProperty(&x11wasm_browserDisplay.display, window, &readProp,
	    customTextAtom)
	    || !BrowserTestTextPropertyEquals(&readProp, "custom text")) {
	goto cleanup;
    }
    XFree(readProp.value);
    memset(&readProp, 0, sizeof(readProp));

    normalHints.min_width = 31;
    normalHints.min_height = 32;
    (void)XSetNormalHints(&x11wasm_browserDisplay.display, window, &normalHints);
    memset(&normalHintsReturn, 0, sizeof(normalHintsReturn));
    if (!XGetNormalHints(&x11wasm_browserDisplay.display, window, &normalHintsReturn)
	    || (normalHintsReturn.min_width != 31)
	    || (normalHintsReturn.min_height != 32)) {
	goto cleanup;
    }
    customHintsAtom = XInternAtom(&x11wasm_browserDisplay.display,
	    "X11_WASM_TEST_SIZE_HINTS", False);
    customHints.flags = PPosition | PSize;
    customHints.x = 5;
    customHints.y = 6;
    customHints.width = 70;
    customHints.height = 80;
    (void)XSetSizeHints(&x11wasm_browserDisplay.display, window, &customHints,
	    customHintsAtom);
    if (!XGetSizeHints(&x11wasm_browserDisplay.display, window, &customHintsReturn,
	    customHintsAtom)
	    || (customHintsReturn.flags != customHints.flags)
	    || (customHintsReturn.x != 5)
	    || (customHintsReturn.y != 6)
	    || (customHintsReturn.width != 70)
	    || (customHintsReturn.height != 80)) {
	goto cleanup;
    }
    memset(&customHintsReturn, 0, sizeof(customHintsReturn));
    if (XGetZoomHints(&x11wasm_browserDisplay.display, window, &customHintsReturn)) {
	goto cleanup;
    }
    memset(&customHints, 0, sizeof(customHints));
    customHints.flags = PMinSize | PMaxSize | PResizeInc;
    customHints.min_width = 41;
    customHints.min_height = 42;
    customHints.max_width = 410;
    customHints.max_height = 420;
    customHints.width_inc = 4;
    customHints.height_inc = 5;
    (void)XSetZoomHints(&x11wasm_browserDisplay.display, window, &customHints);
    memset(&customHintsReturn, 0, sizeof(customHintsReturn));
    if (!XGetZoomHints(&x11wasm_browserDisplay.display, window, &customHintsReturn)
	    || (customHintsReturn.flags != customHints.flags)
	    || (customHintsReturn.min_width != 41)
	    || (customHintsReturn.min_height != 42)
	    || (customHintsReturn.max_width != 410)
	    || (customHintsReturn.max_height != 420)
	    || (customHintsReturn.width_inc != 4)
	    || (customHintsReturn.height_inc != 5)) {
	goto cleanup;
    }
    iconSizes[0].min_width = 8;
    iconSizes[0].min_height = 8;
    iconSizes[0].max_width = 16;
    iconSizes[0].max_height = 16;
    iconSizes[0].width_inc = 1;
    iconSizes[0].height_inc = 1;
    iconSizes[1].min_width = 32;
    iconSizes[1].min_height = 32;
    iconSizes[1].max_width = 64;
    iconSizes[1].max_height = 64;
    iconSizes[1].width_inc = 2;
    iconSizes[1].height_inc = 2;
    if ((XSetIconSizes(&x11wasm_browserDisplay.display, window, iconSizes, 2)
	    != Success)
	    || !XGetIconSizes(&x11wasm_browserDisplay.display, window,
		    &iconSizesReturn, &iconSizeCount)
	    || (iconSizeCount != 2)
	    || (iconSizesReturn[0].min_width != 8)
	    || (iconSizesReturn[1].max_height != 64)
	    || (iconSizesReturn[1].width_inc != 2)) {
	goto cleanup;
    }
    XFree(iconSizesReturn);
    iconSizesReturn = NULL;
    result = 50;
    standardColormapAtom = XInternAtom(&x11wasm_browserDisplay.display,
	    "X11_WASM_TEST_RGB_COLORMAP", False);
    if (XGetRGBColormaps(&x11wasm_browserDisplay.display, window,
	    &standardColormapsReturn, &standardColormapCount,
	    standardColormapAtom)
	    || (standardColormapCount != -1)
	    || (standardColormapsReturn != NULL)) {
	goto cleanup;
    }
    standardColormaps[0].colormap = firstColormap;
    standardColormaps[0].red_max = 255;
    standardColormaps[0].red_mult = 1;
    standardColormaps[0].green_max = 127;
    standardColormaps[0].green_mult = 2;
    standardColormaps[0].blue_max = 63;
    standardColormaps[0].blue_mult = 4;
    standardColormaps[0].base_pixel = 5;
    standardColormaps[0].visualid =
	    XVisualIDFromVisual(DefaultVisual(&x11wasm_browserDisplay.display, screen));
    standardColormaps[0].killid = ReleaseByFreeingColormap;
    standardColormaps[1].colormap = secondColormap;
    standardColormaps[1].red_max = 31;
    standardColormaps[1].red_mult = 8;
    standardColormaps[1].green_max = 15;
    standardColormaps[1].green_mult = 16;
    standardColormaps[1].blue_max = 7;
    standardColormaps[1].blue_mult = 32;
    standardColormaps[1].base_pixel = 9;
    standardColormaps[1].visualid = standardColormaps[0].visualid;
    standardColormaps[1].killid = None;
    XSetRGBColormaps(&x11wasm_browserDisplay.display, window, standardColormaps, 2,
	    standardColormapAtom);
    if (!XGetRGBColormaps(&x11wasm_browserDisplay.display, window,
	    &standardColormapsReturn, &standardColormapCount,
	    standardColormapAtom)
	    || (standardColormapCount != 2)
	    || (standardColormapsReturn == NULL)
	    || (standardColormapsReturn[0].colormap != firstColormap)
	    || (standardColormapsReturn[0].red_max != 255)
	    || (standardColormapsReturn[0].green_mult != 2)
	    || (standardColormapsReturn[0].blue_mult != 4)
	    || (standardColormapsReturn[0].base_pixel != 5)
	    || (standardColormapsReturn[0].visualid
		    != standardColormaps[0].visualid)
	    || (standardColormapsReturn[0].killid
		    != ReleaseByFreeingColormap)
	    || (standardColormapsReturn[1].colormap != secondColormap)
	    || (standardColormapsReturn[1].red_mult != 8)
	    || (standardColormapsReturn[1].green_max != 15)
	    || (standardColormapsReturn[1].blue_max != 7)
	    || (standardColormapsReturn[1].base_pixel != 9)) {
	goto cleanup;
    }
    XFree(standardColormapsReturn);
    standardColormapsReturn = NULL;
    standardColormapCount = -1;
    memset(&standardColormapReturn, 0, sizeof(standardColormapReturn));
    if (!XGetStandardColormap(&x11wasm_browserDisplay.display, window,
	    &standardColormapReturn, standardColormapAtom)
	    || (standardColormapReturn.colormap != firstColormap)
	    || (standardColormapReturn.green_max != 127)
	    || (standardColormapReturn.blue_max != 63)
	    || (standardColormapReturn.killid != ReleaseByFreeingColormap)) {
	goto cleanup;
    }
    XSetStandardColormap(&x11wasm_browserDisplay.display, window,
	    &standardColormaps[1], XA_RGB_DEFAULT_MAP);
    memset(&standardColormapReturn, 0, sizeof(standardColormapReturn));
    if (!XGetStandardColormap(&x11wasm_browserDisplay.display, window,
	    &standardColormapReturn, XA_RGB_DEFAULT_MAP)
	    || (standardColormapReturn.colormap != secondColormap)
	    || (standardColormapReturn.red_max != 31)
	    || (standardColormapReturn.green_mult != 16)
	    || (standardColormapReturn.blue_mult != 32)
	    || (standardColormapReturn.killid != None)) {
	goto cleanup;
    }
    XSetRGBColormaps(&x11wasm_browserDisplay.display, window, NULL, 0,
	    standardColormapAtom);
    standardColormapCount = -1;
    if (XGetRGBColormaps(&x11wasm_browserDisplay.display, window,
	    &standardColormapsReturn, &standardColormapCount,
	    standardColormapAtom)
	    || (standardColormapCount != -1)
	    || (standardColormapsReturn != NULL)
	    || XGetStandardColormap(&x11wasm_browserDisplay.display, window,
		    &standardColormapReturn, standardColormapAtom)) {
	goto cleanup;
    }
    colormapWindowList[0] = window;
    colormapWindowList[1] = x11wasm_browserDisplay.rootWindow;
    if ((XSetWMColormapWindows(&x11wasm_browserDisplay.display, window,
	    colormapWindowList, 2) != True)
	    || !XGetWMColormapWindows(&x11wasm_browserDisplay.display, window,
		    &colormapWindowsReturn, &colormapWindowCount)
	    || (colormapWindowCount != 2)
	    || (colormapWindowsReturn == NULL)
	    || (colormapWindowsReturn[0] != colormapWindowList[0])
	    || (colormapWindowsReturn[1] != colormapWindowList[1])) {
	goto cleanup;
    }
    XFree(colormapWindowsReturn);
    colormapWindowsReturn = NULL;
    colormapWindowCount = -1;
    if ((XSetWMColormapWindows(&x11wasm_browserDisplay.display, window, NULL, 0)
	    != True)
	    || !XGetWMColormapWindows(&x11wasm_browserDisplay.display, window,
		    &colormapWindowsReturn, &colormapWindowCount)
	    || (colormapWindowCount != 0)
	    || (colormapWindowsReturn != NULL)) {
	goto cleanup;
    }
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window,
		    BrowserWmColormapWindowsAtom(), XA_ATOM, 32,
		    PropModeReplace, (const unsigned char *)colormapWindowList, 1)
	    != Success)) {
	goto cleanup;
    }
    colormapWindowCount = -1;
    if (XGetWMColormapWindows(&x11wasm_browserDisplay.display, window,
	    &colormapWindowsReturn, &colormapWindowCount)
	    || (colormapWindowCount != -1) || (colormapWindowsReturn != NULL)) {
	goto cleanup;
    }
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window,
		    BrowserWmColormapWindowsAtom(), XA_WINDOW, 8,
		    PropModeReplace, (const unsigned char *)"bad", 3)
	    != Success)) {
	goto cleanup;
    }
    colormapWindowCount = -1;
    if (XGetWMColormapWindows(&x11wasm_browserDisplay.display, window,
	    &colormapWindowsReturn, &colormapWindowCount)
	    || (colormapWindowCount != -1) || (colormapWindowsReturn != NULL)) {
	goto cleanup;
    }

    protocolAtoms[0] = XInternAtom(&x11wasm_browserDisplay.display,
	    "X11_WASM_TEST_PROTOCOL_ONE", False);
    protocolAtoms[1] = XInternAtom(&x11wasm_browserDisplay.display,
	    "X11_WASM_TEST_PROTOCOL_TWO", False);
    if ((XSetWMProtocols(&x11wasm_browserDisplay.display, window, protocolAtoms, 2)
	    != True)
	    || !XGetWMProtocols(&x11wasm_browserDisplay.display, window,
		    &protocolAtomsReturn, &protocolAtomCount)
	    || (protocolAtomCount != 2)
	    || (protocolAtomsReturn == NULL)
	    || (protocolAtomsReturn[0] != protocolAtoms[0])
	    || (protocolAtomsReturn[1] != protocolAtoms[1])) {
	goto cleanup;
    }
    XFree(protocolAtomsReturn);
    protocolAtomsReturn = NULL;
    protocolAtomCount = -1;
    if ((XSetWMProtocols(&x11wasm_browserDisplay.display, window, NULL, 0)
	    != True)
	    || !XGetWMProtocols(&x11wasm_browserDisplay.display, window,
		    &protocolAtomsReturn, &protocolAtomCount)
	    || (protocolAtomCount != 0)
	    || (protocolAtomsReturn != NULL)) {
	goto cleanup;
    }
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window,
		    BrowserWmProtocolsAtom(), XA_STRING, 8, PropModeReplace,
		    (const unsigned char *)"bad", 3) != Success)) {
	goto cleanup;
    }
    protocolAtomCount = -1;
    if (XGetWMProtocols(&x11wasm_browserDisplay.display, window,
	    &protocolAtomsReturn, &protocolAtomCount)
	    || (protocolAtomCount != -1) || (protocolAtomsReturn != NULL)) {
	goto cleanup;
    }
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window,
		    BrowserWmProtocolsAtom(), XA_ATOM, 8, PropModeReplace,
		    (const unsigned char *)"bad", 3) != Success)) {
	goto cleanup;
    }
    protocolAtomCount = -1;
    if (XGetWMProtocols(&x11wasm_browserDisplay.display, window,
	    &protocolAtomsReturn, &protocolAtomCount)
	    || (protocolAtomCount != -1) || (protocolAtomsReturn != NULL)) {
	goto cleanup;
    }

    if ((XSetTransientForHint(&x11wasm_browserDisplay.display, window,
	    x11wasm_browserDisplay.rootWindow) != Success)
	    || !XGetTransientForHint(&x11wasm_browserDisplay.display, window,
		    &transientForReturn)
	    || (transientForReturn != x11wasm_browserDisplay.rootWindow)) {
	goto cleanup;
    }
    if ((XGetWindowProperty(&x11wasm_browserDisplay.display, window,
		    XA_WM_TRANSIENT_FOR, 0, 1, False, XA_WINDOW,
		    &transientForActualType, &transientForActualFormat,
		    &transientForItemCount, &transientForBytesAfter,
		    &transientForData) != Success)
	    || (transientForActualType != XA_WINDOW)
	    || (transientForActualFormat != 32)
	    || (transientForItemCount != 1)
	    || (transientForBytesAfter != 0)
	    || (transientForData == NULL)
	    || ((Window)BrowserPropertyAtomAt(transientForData, 0)
		    != x11wasm_browserDisplay.rootWindow)) {
	goto cleanup;
    }
    XFree(transientForData);
    transientForData = NULL;
    (void)XDeleteProperty(&x11wasm_browserDisplay.display, window,
	    XA_WM_TRANSIENT_FOR);
    transientForReturn = None;
    if (XGetTransientForHint(&x11wasm_browserDisplay.display, window,
	    &transientForReturn) || (transientForReturn != None)) {
	goto cleanup;
    }

    (void)XSetStandardProperties(&x11wasm_browserDisplay.display, window,
	    "Standard Title", "Standard Icon", pixmap, commandArgv, 2,
	    &normalHints);
    if (!XGetWMName(&x11wasm_browserDisplay.display, window, &readProp)
	    || !BrowserTestTextPropertyEquals(&readProp, "Standard Title")) {
	goto cleanup;
    }
    XFree(readProp.value);
    memset(&readProp, 0, sizeof(readProp));
    if (!XGetWMIconName(&x11wasm_browserDisplay.display, window, &readProp)
	    || !BrowserTestTextPropertyEquals(&readProp, "Standard Icon")) {
	goto cleanup;
    }
    XFree(readProp.value);
    memset(&readProp, 0, sizeof(readProp));
    wmHintsReturn = XGetWMHints(&x11wasm_browserDisplay.display, window);
    if ((wmHintsReturn == NULL)
	    || ((wmHintsReturn->flags & IconPixmapHint) == 0)
	    || (wmHintsReturn->icon_pixmap != pixmap)) {
	goto cleanup;
    }
    XFree(wmHintsReturn);
    wmHintsReturn = NULL;

    XmbSetWMProperties(&x11wasm_browserDisplay.display, window, "MB Title",
	    "MB Icon", commandArgv, 2, &normalHints, &wmHints, &classHint);
    if (!XGetWMName(&x11wasm_browserDisplay.display, window, &readProp)
	    || !BrowserTestTextPropertyEquals(&readProp, "MB Title")) {
	goto cleanup;
    }
    XFree(readProp.value);
    memset(&readProp, 0, sizeof(readProp));
    Xutf8SetWMProperties(&x11wasm_browserDisplay.display, window, "UTF8 Title",
	    "UTF8 Icon", commandArgv, 2, &normalHints, &wmHints, &classHint);
    if (!XGetWMName(&x11wasm_browserDisplay.display, window, &readProp)
	    || (readProp.encoding != BrowserUtf8StringAtom())
	    || !BrowserTestTextPropertyEquals(&readProp, "UTF8 Title")) {
	goto cleanup;
    }
    XFree(readProp.value);
    memset(&readProp, 0, sizeof(readProp));

    propertyAtoms = XListProperties(&x11wasm_browserDisplay.display, window,
	    &propertyAtomCount);
    if ((propertyAtoms == NULL) || (propertyAtomCount < 4)
	    || !BrowserTestAtomListContains(propertyAtoms, propertyAtomCount,
		    XA_WM_NAME)
	    || !BrowserTestAtomListContains(propertyAtoms, propertyAtomCount,
		    XA_WM_ICON_NAME)
	    || !BrowserTestAtomListContains(propertyAtoms, propertyAtomCount,
		    XA_WM_NORMAL_HINTS)
	    || !BrowserTestAtomListContains(propertyAtoms, propertyAtomCount,
		    customTextAtom)) {
	goto cleanup;
    }
    XFree(propertyAtoms);
    propertyAtoms = NULL;

    rotatePropertyAtoms[0] = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_TEST_ROTATE_A", False);
    rotatePropertyAtoms[1] = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_TEST_ROTATE_B", False);
    rotatePropertyAtoms[2] = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_TEST_ROTATE_C", False);
    if ((rotatePropertyAtoms[0] == None) || (rotatePropertyAtoms[1] == None)
	    || (rotatePropertyAtoms[2] == None)
	    || (XChangeProperty(&x11wasm_browserDisplay.display, window,
		    rotatePropertyAtoms[0], XA_STRING, 8, PropModeReplace,
		    (const unsigned char *)"a", 1) != Success)
	    || (XChangeProperty(&x11wasm_browserDisplay.display, window,
		    rotatePropertyAtoms[1], XA_STRING, 8, PropModeReplace,
		    (const unsigned char *)"b", 1) != Success)
	    || (XChangeProperty(&x11wasm_browserDisplay.display, window,
		    rotatePropertyAtoms[2], XA_STRING, 8, PropModeReplace,
		    (const unsigned char *)"c", 1) != Success)
	    || (XRotateWindowProperties(&x11wasm_browserDisplay.display, window,
		    rotatePropertyAtoms, 3, 1) != Success)
	    || (XGetWindowProperty(&x11wasm_browserDisplay.display, window,
		    rotatePropertyAtoms[0], 0, 1, False, XA_STRING,
		    &rotateActualType, &rotateActualFormat, &rotateNitems,
		    &rotateBytesAfter, &rotatePropertyData) != Success)
	    || (rotateActualType != XA_STRING) || (rotateActualFormat != 8)
	    || (rotateNitems != 1) || (rotateBytesAfter != 0)
	    || (rotatePropertyData == NULL) || (rotatePropertyData[0] != 'c')) {
	goto cleanup;
    }
    XFree(rotatePropertyData);
    rotatePropertyData = NULL;
    if ((XGetWindowProperty(&x11wasm_browserDisplay.display, window,
		    rotatePropertyAtoms[1], 0, 1, False, XA_STRING,
		    &rotateActualType, &rotateActualFormat, &rotateNitems,
		    &rotateBytesAfter, &rotatePropertyData) != Success)
	    || (rotateActualType != XA_STRING) || (rotateActualFormat != 8)
	    || (rotateNitems != 1) || (rotateBytesAfter != 0)
	    || (rotatePropertyData == NULL) || (rotatePropertyData[0] != 'a')) {
	goto cleanup;
    }
    XFree(rotatePropertyData);
    rotatePropertyData = NULL;

    if (XStoreBytes(&x11wasm_browserDisplay.display, "alpha", 5) != Success) {
	goto cleanup;
    }
    fetchedCutBuffer = XFetchBytes(&x11wasm_browserDisplay.display,
	    &cutBufferLength);
    if ((fetchedCutBuffer == NULL) || (cutBufferLength != 5)
	    || (memcmp(fetchedCutBuffer, "alpha", 5) != 0)) {
	goto cleanup;
    }
    XFree(fetchedCutBuffer);
    fetchedCutBuffer = NULL;
    for (cutBufferIndex = 0; cutBufferIndex < 8; cutBufferIndex++) {
	if (XStoreBuffer(&x11wasm_browserDisplay.display,
		cutBufferValues + cutBufferIndex, 1, cutBufferIndex)
		!= Success) {
	    goto cleanup;
	}
    }
    if (XRotateBuffers(&x11wasm_browserDisplay.display, 2) != Success) {
	goto cleanup;
    }
    fetchedCutBuffer = XFetchBuffer(&x11wasm_browserDisplay.display,
	    &cutBufferLength, 0);
    if ((fetchedCutBuffer == NULL) || (cutBufferLength != 1)
	    || (fetchedCutBuffer[0] != '6')) {
	goto cleanup;
    }
    XFree(fetchedCutBuffer);
    fetchedCutBuffer = NULL;
    fetchedCutBuffer = XFetchBuffer(&x11wasm_browserDisplay.display,
	    &cutBufferLength, 2);
    if ((fetchedCutBuffer == NULL) || (cutBufferLength != 1)
	    || (fetchedCutBuffer[0] != '0')) {
	goto cleanup;
    }
    XFree(fetchedCutBuffer);
    fetchedCutBuffer = NULL;

    stateWindowPtr = X11WasmFindResource(window);
    netWmStateAtom = BrowserNetWmStateAtom();
    maxVertAtom = XInternAtom(&x11wasm_browserDisplay.display,
	    "_NET_WM_STATE_MAXIMIZED_VERT", False);
    maxHorzAtom = XInternAtom(&x11wasm_browserDisplay.display,
	    "_NET_WM_STATE_MAXIMIZED_HORZ", False);
    netWmStateEvent.xclient.type = ClientMessage;
    netWmStateEvent.xclient.display = &x11wasm_browserDisplay.display;
    netWmStateEvent.xclient.window = window;
    netWmStateEvent.xclient.message_type = netWmStateAtom;
    netWmStateEvent.xclient.format = 32;
    netWmStateEvent.xclient.data.l[0] = 1;
    netWmStateEvent.xclient.data.l[1] = (long)maxVertAtom;
    netWmStateEvent.xclient.data.l[2] = (long)maxHorzAtom;
    netWmStateAddResult = XSendEvent(&x11wasm_browserDisplay.display, window, False,
	    NoEventMask, &netWmStateEvent);
    netWmStateProperty = BrowserFindProperty(stateWindowPtr, netWmStateAtom);
    if ((stateWindowPtr == NULL) || (netWmStateAddResult != True)
	    || !BrowserWindowHasStateAtom(netWmStateProperty, maxVertAtom)
	    || !BrowserWindowHasStateAtom(netWmStateProperty, maxHorzAtom)) {
	goto cleanup;
    }
    netWmStateEvent.xclient.data.l[0] = 0;
    netWmStateRemoveResult = XSendEvent(&x11wasm_browserDisplay.display, window,
	    False, NoEventMask, &netWmStateEvent);
    netWmStateProperty = BrowserFindProperty(stateWindowPtr, netWmStateAtom);
    if ((netWmStateRemoveResult != True)
	    || BrowserWindowHasStateAtom(netWmStateProperty, maxVertAtom)
	    || BrowserWindowHasStateAtom(netWmStateProperty, maxHorzAtom)) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    if (!XFetchName(&x11wasm_browserDisplay.display, window, &fetchedName)
	    || (fetchedName == NULL)
	    || (strcmp(fetchedName, "UTF8 Title") != 0)) {
	goto cleanup;
    }
    XFree(fetchedName);
    fetchedName = NULL;
    if (!XGetIconName(&x11wasm_browserDisplay.display, window, &fetchedIconName)
	    || (fetchedIconName == NULL)
	    || (strcmp(fetchedIconName, "UTF8 Icon") != 0)) {
	goto cleanup;
    }
    XFree(fetchedIconName);
    fetchedIconName = NULL;
    XSetWMName(&x11wasm_browserDisplay.display, window, NULL);
    XSetWMIconName(&x11wasm_browserDisplay.display, window, NULL);
    if (XGetWMName(&x11wasm_browserDisplay.display, window, &readProp)
	    || (readProp.value != NULL)
	    || XGetWMIconName(&x11wasm_browserDisplay.display, window, &readProp)
	    || (readProp.value != NULL)
	    || XFetchName(&x11wasm_browserDisplay.display, window, &fetchedName)
	    || (fetchedName != NULL)
	    || XGetIconName(&x11wasm_browserDisplay.display, window, &fetchedIconName)
	    || (fetchedIconName != NULL)) {
	goto cleanup;
    }

    fontAtomName = XGetAtomName(&x11wasm_browserDisplay.display, XA_FONT_NAME);
    if ((XInternAtom(&x11wasm_browserDisplay.display, "FONT_NAME", True)
	    != XA_FONT_NAME) || (fontAtomName == NULL)
	    || (strcmp(fontAtomName, "FONT_NAME") != 0)) {
	goto cleanup;
    }
    XFree(fontAtomName);
    fontAtomName = NULL;
    batchAtomNames[0] = "FONT_NAME";
    batchAtomNames[1] = "_X11_WASM_BATCH_ATOM";
    batchAtomNames[2] = "_X11_WASM_BATCH_ATOM_DOES_NOT_EXIST";
    if ((XInternAtoms(&x11wasm_browserDisplay.display, batchAtomNames, 2, False,
		    batchAtoms) != True)
	    || (batchAtoms[0] != XA_FONT_NAME)
	    || (batchAtoms[1] == None)
	    || (XInternAtom(&x11wasm_browserDisplay.display, batchAtomNames[1], True)
		    != batchAtoms[1])
	    || (XInternAtoms(&x11wasm_browserDisplay.display, &batchAtomNames[2], 1,
		    True, &missingBatchAtom) != False)
	    || (missingBatchAtom != None)
	    || (XGetAtomNames(&x11wasm_browserDisplay.display, batchAtoms, 2,
		    batchAtomNameReturns) != True)
	    || (batchAtomNameReturns[0] == NULL)
	    || (strcmp(batchAtomNameReturns[0], "FONT_NAME") != 0)
	    || (batchAtomNameReturns[1] == NULL)
	    || (strcmp(batchAtomNameReturns[1], batchAtomNames[1]) != 0)) {
	goto cleanup;
    }
    for (atomNameIndex = 0; atomNameIndex < 2; atomNameIndex++) {
	XFree(batchAtomNameReturns[atomNameIndex]);
	batchAtomNameReturns[atomNameIndex] = NULL;
    }
    pixelSizeAtom = XInternAtom(&x11wasm_browserDisplay.display, "PIXEL_SIZE", False);
    queryFontStruct = XLoadQueryFont(&x11wasm_browserDisplay.display,
	    "-browser-Helvetica-medium-r-normal--18-180-96-96-p-90-iso8859-1");
    if ((queryFontStruct == NULL)
	    || !XGetFontProperty(queryFontStruct, pixelSizeAtom,
		    &fontPropertyValue)
	    || (fontPropertyValue != 18UL)
	    || !XGetFontProperty(queryFontStruct, XA_POINT_SIZE,
		    &fontPropertyValue)
	    || (fontPropertyValue != 180UL)
	    || !XGetFontProperty(queryFontStruct, XA_RESOLUTION,
		    &fontPropertyValue)
	    || (fontPropertyValue != 96UL)
	    || !XGetFontProperty(queryFontStruct, XA_UNDERLINE_POSITION,
		    &fontPropertyValue)
	    || (fontPropertyValue != 2UL)
	    || !XGetFontProperty(queryFontStruct, XA_UNDERLINE_THICKNESS,
		    &fontPropertyValue)
	    || (fontPropertyValue != 3UL)
	    || !XGetFontProperty(queryFontStruct, XA_CAP_HEIGHT,
		    &fontPropertyValue)
	    || (fontPropertyValue != 14UL)
	    || XGetFontProperty(queryFontStruct,
		    XInternAtom(&x11wasm_browserDisplay.display,
			    "X11_WASM_UNKNOWN_FONT_PROPERTY", False),
		    &fontPropertyValue)) {
	goto cleanup;
    }
    if (!XGetFontProperty(queryFontStruct, XA_FAMILY_NAME,
	    &fontPropertyValue)) {
	goto cleanup;
    }
    fontAtomName = XGetAtomName(&x11wasm_browserDisplay.display,
	    (Atom)fontPropertyValue);
    if ((fontAtomName == NULL) || (strcmp(fontAtomName, "Helvetica") != 0)) {
	goto cleanup;
    }
    XFree(fontAtomName);
    fontAtomName = NULL;
    latin1TextWidth = XTextWidth(queryFontStruct, latin1Text, 4);
    latin1TextWidth16 = XTextWidth16(queryFontStruct, latin1Text16, 4);
    memset(&latin1TextExtents, 0, sizeof(latin1TextExtents));
    memset(&latin1TextExtents16, 0, sizeof(latin1TextExtents16));
    memset(&fontStructTextExtents, 0, sizeof(fontStructTextExtents));
    textDirection = 0;
    textAscent = 0;
    textDescent = 0;
    if ((latin1TextWidth <= 0)
	    || (latin1TextWidth != latin1TextWidth16)
	    || (XQueryTextExtents(&x11wasm_browserDisplay.display,
		    queryFontStruct->fid, latin1Text, 4, &textDirection,
		    &textAscent, &textDescent, &latin1TextExtents) != True)
	    || (textDirection != FontLeftToRight)
	    || (latin1TextExtents.width != latin1TextWidth)
	    || (latin1TextExtents.rbearing != latin1TextWidth)
	    || (latin1TextExtents.ascent != textAscent)
	    || (latin1TextExtents.descent != textDescent)) {
	goto cleanup;
    }
    if ((XTextExtents(queryFontStruct, latin1Text, 4, &textDirection,
		    &textAscent, &textDescent, &fontStructTextExtents)
		    != Success)
	    || (textDirection != FontLeftToRight)
	    || (fontStructTextExtents.width != latin1TextWidth)
	    || (fontStructTextExtents.rbearing != latin1TextWidth)
	    || (fontStructTextExtents.ascent != textAscent)
	    || (fontStructTextExtents.descent != textDescent)
	    || (XTextExtents16(queryFontStruct, latin1Text16, 4,
		    &textDirection, &textAscent, &textDescent,
		    &latin1TextExtents16) != Success)
	    || (textDirection != FontLeftToRight)
	    || (latin1TextExtents16.width != latin1TextWidth16)
	    || (latin1TextExtents16.rbearing != latin1TextWidth16)
	    || (latin1TextExtents16.ascent != textAscent)
	    || (latin1TextExtents16.descent != textDescent)
	    || (XQueryTextExtents16(&x11wasm_browserDisplay.display,
		    queryFontStruct->fid, latin1Text16, 4, &textDirection,
		    &textAscent, &textDescent, &latin1TextExtents16)
		    != True)
	    || (textDirection != FontLeftToRight)
	    || (latin1TextExtents16.width != latin1TextWidth16)
	    || (latin1TextExtents16.rbearing != latin1TextWidth16)
	    || (latin1TextExtents16.ascent != textAscent)
	    || (latin1TextExtents16.descent != textDescent)) {
	goto cleanup;
    }
    queryFontInfo = XQueryFont(&x11wasm_browserDisplay.display, queryFontStruct->fid);
    if ((queryFontInfo == NULL)
	    || (queryFontInfo->fid != queryFontStruct->fid)
	    || (queryFontInfo->ascent != queryFontStruct->ascent)
	    || (queryFontInfo->descent != queryFontStruct->descent)
	    || !XGetFontProperty(queryFontInfo, pixelSizeAtom,
		    &fontPropertyValue)
	    || (fontPropertyValue != 18UL)
	    || !XGetFontProperty(queryFontInfo, XA_POINT_SIZE,
		    &fontPropertyValue)
	    || (fontPropertyValue != 180UL)
	    || (XTextWidth(queryFontInfo, latin1Text, 4) != latin1TextWidth)) {
	goto cleanup;
    }
    /* Local XFontStruct metrics take precedence even if its fid is live. */
    XFontStruct clientMetrics = {
        .fid = queryFontStruct->fid, .min_char_or_byte2 = 'A', .max_char_or_byte2 = 'A',
        .min_bounds = { .width = -3, .lbearing = -5, .rbearing = 1 }
    };
    XCharStruct clientExtents;
    XTextExtents(&clientMetrics, "AA", 2, NULL, NULL, NULL, &clientExtents);
    if (clientExtents.width != -6 || clientExtents.lbearing != -8 || clientExtents.rbearing != 1)
        goto cleanup;
    XFreeFontInfo(NULL, queryFontInfo, 1);
    queryFontInfo = NULL;
    if (XQueryTextExtents(&x11wasm_browserDisplay.display, queryFontStruct->fid,
	    latin1Text, 4, &textDirection, &textAscent, &textDescent,
	    &textExtents) != True) {
	goto cleanup;
    }
    memset(longText, 'W', sizeof(longText));
    memset(&textExtents, 0, sizeof(textExtents));
    if ((XQueryTextExtents(&x11wasm_browserDisplay.display, queryFontStruct->fid,
		    longText, (int)sizeof(longText), &textDirection,
		    &textAscent, &textDescent, &textExtents) != True)
	    || (textExtents.width != SHRT_MAX)
	    || (textExtents.rbearing != SHRT_MAX)
	    || (textExtents.ascent != textAscent)
	    || (textExtents.descent != textDescent)) {
	goto cleanup;
    }
    XFreeFont(&x11wasm_browserDisplay.display, queryFontStruct);
    queryFontStruct = NULL;

    queryFont = XLoadFont(&x11wasm_browserDisplay.display, "Helvetica 18");
    if ((queryFont == None)
	    || (XQueryTextExtents(&x11wasm_browserDisplay.display, queryFont,
		    "extent", 6, &textDirection, &textAscent, &textDescent,
		    &textExtents) != True)
	    || (textDirection != FontLeftToRight)
	    || (textAscent <= 0) || (textDescent < 0)
	    || (textExtents.width <= 0)
	    || (textExtents.rbearing != textExtents.width)
	    || (textExtents.ascent != textAscent)
	    || (textExtents.descent != textDescent)) {
	goto cleanup;
    }
    queryGC = XCreateGC(&x11wasm_browserDisplay.display, (Drawable)pixmap, 0, NULL);
    if ((queryGC == NULL)
	    || (XGetGCValues(&x11wasm_browserDisplay.display, queryGC, GCLineWidth,
		    &stateGCValues) != True)
	    || (stateGCValues.line_width != 0)
	    || (XSetFont(&x11wasm_browserDisplay.display, queryGC, queryFont)
		    != Success)) {
	goto cleanup;
    }
    queryGContext = XGContextFromGC(queryGC);
    if (XDrawString(&x11wasm_browserDisplay.display, (Drawable)pixmap, queryGC, 0, 0,
	    latin1Text, 4) != Success) {
	goto cleanup;
    }
    if ((XDrawImageString(&x11wasm_browserDisplay.display, (Drawable)pixmap, queryGC,
		    0, textAscent, latin1Text, 4) != Success)
	    || (XDrawImageString16(&x11wasm_browserDisplay.display, (Drawable)pixmap,
		    queryGC, 0, textAscent * 2, latin1Text16, 4) != Success)) {
	goto cleanup;
    }
    textItemFont = XLoadFont(&x11wasm_browserDisplay.display, "Helvetica 12");
    if (textItemFont == None) {
	goto cleanup;
    }
    memset(textItems, 0, sizeof(textItems));
    textItems[0].chars = (char *)latin1Text;
    textItems[0].nchars = 2;
    textItems[0].delta = 0;
    textItems[0].font = None;
    textItems[1].chars = NULL;
    textItems[1].nchars = 0;
    textItems[1].delta = 3;
    textItems[1].font = textItemFont;
    textItems[2].chars = (char *)latin1Text + 2;
    textItems[2].nchars = 2;
    textItems[2].delta = 4;
    textItems[2].font = None;
    memset(textItems16, 0, sizeof(textItems16));
    textItems16[0].chars = latin1Text16;
    textItems16[0].nchars = 2;
    textItems16[0].delta = 0;
    textItems16[0].font = textItemFont;
    textItems16[1].chars = latin1Text16 + 2;
    textItems16[1].nchars = 2;
    textItems16[1].delta = 2;
    textItems16[1].font = None;
    if ((XDrawText(&x11wasm_browserDisplay.display, (Drawable)pixmap, queryGC,
		    0, textAscent * 3, textItems, 3) != Success)
	    || (queryGC->font != textItemFont)
	    || (XDrawText16(&x11wasm_browserDisplay.display, (Drawable)pixmap, queryGC,
		    0, textAscent * 4, textItems16, 2) != Success)
	    || (queryGC->font != textItemFont)) {
	goto cleanup;
    }
    XSetFont(&x11wasm_browserDisplay.display, queryGC, queryFont);
    (void)XUnloadFont(&x11wasm_browserDisplay.display, textItemFont);
    textItemFont = None;
    memset(&textExtents, 0, sizeof(textExtents));
    textDirection = 0;
    textAscent = 0;
    textDescent = 0;
    if ((XQueryTextExtents(&x11wasm_browserDisplay.display,
		    (XID)(uintptr_t)queryGC, "gc", 2, &textDirection,
		    &textAscent, &textDescent, &textExtents) != True)
	    || (textDirection != FontLeftToRight)
	    || (textAscent <= 0) || (textDescent < 0)
	    || (textExtents.width <= 0)
	    || (textExtents.ascent != textAscent)
	    || (textExtents.descent != textDescent)) {
	goto cleanup;
    }
    queryGCFontInfo = XQueryFont(&x11wasm_browserDisplay.display,
	    (XID)(uintptr_t)queryGC);
    if ((queryGCFontInfo == NULL)
	    || (queryGCFontInfo->fid != (Font)queryGContext)
	    || (queryGCFontInfo->ascent != textAscent)
	    || (queryGCFontInfo->descent != textDescent)
	    || (XTextWidth(queryGCFontInfo, "gc", 2) != textExtents.width)) {
	goto cleanup;
    }
    XFreeFontInfo(NULL, queryGCFontInfo, 1);
    queryGCFontInfo = NULL;
    if ((XQueryTextExtents(&x11wasm_browserDisplay.display, queryFont, "gc", 2,
		    &textDirection, &textAscent, &textDescent, &textExtents)
		    != True)
	    || (XDrawString(&x11wasm_browserDisplay.display, (Drawable)pixmap,
		    queryGC, 0, textAscent * 5, "gc", 2) != Success)) {
	goto cleanup;
    }
    if (XCopyArea(&x11wasm_browserDisplay.display, (Drawable)pixmap,
	    (Drawable)pixmap, queryGC, 0, 0, 1, 1, 0, 0) != Success) {
	goto cleanup;
    }
    XWindowEvent(&x11wasm_browserDisplay.display, (Window)pixmap, ExposureMask,
	    &exposureEvent);
    if ((exposureEvent.type != NoExpose)
	    || (exposureEvent.xnoexpose.drawable != (Drawable)pixmap)
	    || (exposureEvent.xnoexpose.major_code
		    != X11_WASM_XREQ_COPY_AREA)) {
	goto cleanup;
    }
    memset(&exposureEvent, 0, sizeof(exposureEvent));
    BrowserClearEventQueue();
    if (XCopyArea(&x11wasm_browserDisplay.display, (Drawable)copyExposurePixmap,
	    (Drawable)copyExposurePixmap, queryGC, -1, 1, 3, 2, 0, 0)
	    != Success) {
	goto cleanup;
    }
    XWindowEvent(&x11wasm_browserDisplay.display, (Window)copyExposurePixmap,
	    ExposureMask, &exposureEvent);
    if ((exposureEvent.type != GraphicsExpose)
	    || (exposureEvent.xgraphicsexpose.drawable
		    != (Drawable)copyExposurePixmap)
	    || (exposureEvent.xgraphicsexpose.x != 0)
	    || (exposureEvent.xgraphicsexpose.y != 0)
	    || (exposureEvent.xgraphicsexpose.width != 1)
	    || (exposureEvent.xgraphicsexpose.height != 2)
	    || (exposureEvent.xgraphicsexpose.count != 0)
	    || (exposureEvent.xgraphicsexpose.major_code
		    != X11_WASM_XREQ_COPY_AREA)
	    || (XEventsQueued(&x11wasm_browserDisplay.display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    memset(&exposureEvent, 0, sizeof(exposureEvent));
    BrowserClearEventQueue();
    if (XCopyPlane(&x11wasm_browserDisplay.display, (Drawable)pixmap,
	    (Drawable)pixmap, queryGC, 0, 0, 1, 1, 0, 0, 1) != Success) {
	goto cleanup;
    }
    XWindowEvent(&x11wasm_browserDisplay.display, (Window)pixmap, ExposureMask,
	    &exposureEvent);
    if ((exposureEvent.type != NoExpose)
	    || (exposureEvent.xnoexpose.drawable != (Drawable)pixmap)
	    || (exposureEvent.xnoexpose.major_code
		    != X11_WASM_XREQ_COPY_PLANE)) {
	goto cleanup;
    }
    memset(&exposureEvent, 0, sizeof(exposureEvent));
    BrowserClearEventQueue();
    if (XCopyPlane(&x11wasm_browserDisplay.display, (Drawable)copyExposurePixmap,
	    (Drawable)copyExposurePixmap, queryGC, 0, -1, 2, 3, 0, 0, 1)
	    != Success) {
	goto cleanup;
    }
    XWindowEvent(&x11wasm_browserDisplay.display, (Window)copyExposurePixmap,
	    ExposureMask, &exposureEvent);
    if ((exposureEvent.type != GraphicsExpose)
	    || (exposureEvent.xgraphicsexpose.drawable
		    != (Drawable)copyExposurePixmap)
	    || (exposureEvent.xgraphicsexpose.x != 0)
	    || (exposureEvent.xgraphicsexpose.y != 0)
	    || (exposureEvent.xgraphicsexpose.width != 2)
	    || (exposureEvent.xgraphicsexpose.height != 1)
	    || (exposureEvent.xgraphicsexpose.count != 0)
	    || (exposureEvent.xgraphicsexpose.major_code
		    != X11_WASM_XREQ_COPY_PLANE)
	    || (XEventsQueued(&x11wasm_browserDisplay.display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    (void)XFreeGC(&x11wasm_browserDisplay.display, queryGC);
    queryGC = NULL;
    (void)XMapRaised(&x11wasm_browserDisplay.display, window);
    testCursor = XCreateGlyphCursor(&x11wasm_browserDisplay.display, queryFont, None,
	    XC_watch, XC_watch, NULL, NULL);
    if ((testCursor == None)
	    || (XDefineCursor(&x11wasm_browserDisplay.display, window, testCursor)
		    != Success)
	    || (XUndefineCursor(&x11wasm_browserDisplay.display, window) != Success)
	    || (X11WasmFindResource(window)->atts.cursor != None)) {
	goto cleanup;
    }
    (void)XFreeCursor(&x11wasm_browserDisplay.display, testCursor);
    testCursor = None;
    testCursor = XCreateFontCursor(&x11wasm_browserDisplay.display, XC_watch);
    if ((testCursor == None)
	    || (BrowserCursorShape(testCursor) != XC_watch)
	    || (XDefineCursor(&x11wasm_browserDisplay.display, window, testCursor)
		    != Success)
	    || (X11WasmFindResource(window)->atts.cursor != testCursor)) {
	goto cleanup;
    }
    parsedColor.red = 0xffff;
    parsedColor.green = 0;
    parsedColor.blue = 0;
    exactColor.red = 0;
    exactColor.green = 0;
    exactColor.blue = 0xffff;
    if ((XRecolorCursor(&x11wasm_browserDisplay.display, testCursor, &parsedColor,
		    &exactColor) != Success)
	    || !X11WasmFindResource(testCursor)->hasCursorImage
	    || (BrowserCursorShape(testCursor) != BrowserJsXId(testCursor))
	    || (X11WasmFindResource(window)->atts.cursor != testCursor)) {
	goto cleanup;
    }
    memset(&parsedColor, 0, sizeof(parsedColor));
    memset(&exactColor, 0, sizeof(exactColor));
    exactColor.red = 0xffff;
    exactColor.green = 0xffff;
    exactColor.blue = 0xffff;
    if ((XRecolorCursor(&x11wasm_browserDisplay.display, testCursor, &parsedColor,
		    &exactColor) != Success)
	    || X11WasmFindResource(testCursor)->hasCursorImage
	    || (BrowserCursorShape(testCursor) != XC_watch)
	    || (X11WasmFindResource(window)->atts.cursor != testCursor)) {
	goto cleanup;
    }
    if ((XFreeCursor(&x11wasm_browserDisplay.display, testCursor) != Success)
	    || (X11WasmFindResource(testCursor) == NULL)
	    || (BrowserCursorShape(testCursor) != XC_watch)
	    || (X11WasmFindResource(window)->atts.cursor != testCursor)) {
	goto cleanup;
    }
    if ((XUndefineCursor(&x11wasm_browserDisplay.display, window) != Success)
	    || (X11WasmFindResource(window)->atts.cursor != None)
	    || (X11WasmFindResource(testCursor) != NULL)) {
	goto cleanup;
    }
    testCursor = None;
    cursorWindow = XCreateSimpleWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 1, 1, 0, 0, 0);
    testCursor = XCreateFontCursor(&x11wasm_browserDisplay.display, XC_watch);
    if ((cursorWindow == None) || (testCursor == None)
	    || (XDefineCursor(&x11wasm_browserDisplay.display, cursorWindow,
		    testCursor) != Success)
	    || (X11WasmFindResource(cursorWindow)->atts.cursor != testCursor)) {
	goto cleanup;
    }
    releasedCursor = testCursor;
    if ((XFreeCursor(&x11wasm_browserDisplay.display, releasedCursor) != Success)
	    || (X11WasmFindResource(releasedCursor) == NULL)) {
	goto cleanup;
    }
    testCursor = None;
    destroyedWindow = cursorWindow;
    if (XDestroyWindow(&x11wasm_browserDisplay.display, cursorWindow) != Success) {
	goto cleanup;
    }
    cursorWindow = None;
    if ((X11WasmFindResource(destroyedWindow) != NULL)
	    || (X11WasmFindResource(releasedCursor) != NULL)) {
	goto cleanup;
    }
    destroyedWindow = None;
    releasedCursor = None;
    cursorFont = XLoadFont(&x11wasm_browserDisplay.display, "cursor");
    cursorMaskFont = XLoadFont(&x11wasm_browserDisplay.display, "cursor");
    parsedColor.red = 0xffff;
    parsedColor.green = 0;
    parsedColor.blue = 0;
    exactColor.red = 0;
    exactColor.green = 0;
    exactColor.blue = 0xffff;
    testCursor = XCreateGlyphCursor(&x11wasm_browserDisplay.display, cursorFont,
	    cursorMaskFont, XC_watch, XC_watch + 1U, &parsedColor,
	    &exactColor);
    if ((cursorFont == None) || (cursorMaskFont == None)
	    || (testCursor == None)
	    || (X11WasmFindResource(testCursor) == NULL)
	    || !X11WasmFindResource(testCursor)->hasCursorImage
	    || (BrowserCursorShape(testCursor) != BrowserJsXId(testCursor))) {
	goto cleanup;
    }
    (void)XFreeCursor(&x11wasm_browserDisplay.display, testCursor);
    testCursor = None;
    cursorSourcePixmap = XCreateBitmapFromData(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, cursorSourceData, 1, 1);
    cursorMaskPixmap = XCreateBitmapFromData(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, cursorMaskData, 1, 1);
    parsedColor.red = 0xffff;
    parsedColor.green = 0;
    parsedColor.blue = 0;
    exactColor.red = 0;
    exactColor.green = 0xffff;
    exactColor.blue = 0;
    testCursor = XCreatePixmapCursor(&x11wasm_browserDisplay.display,
	    cursorSourcePixmap, cursorMaskPixmap, &parsedColor, &exactColor,
	    0, 0);
    if ((cursorSourcePixmap == None) || (cursorMaskPixmap == None)
	    || (testCursor == None)
	    || (X11WasmFindResource(testCursor) == NULL)
	    || !X11WasmFindResource(testCursor)->hasCursorImage
	    || (BrowserCursorShape(testCursor) != BrowserJsXId(testCursor))) {
	goto cleanup;
    }
    (void)XFreePixmap(&x11wasm_browserDisplay.display, cursorSourcePixmap);
    cursorSourcePixmap = None;
    (void)XFreePixmap(&x11wasm_browserDisplay.display, cursorMaskPixmap);
    cursorMaskPixmap = None;
    parsedColor.red = 0;
    parsedColor.green = 0;
    parsedColor.blue = 0xffff;
    exactColor.red = 0xffff;
    exactColor.green = 0xffff;
    exactColor.blue = 0;
    if ((XRecolorCursor(&x11wasm_browserDisplay.display, testCursor, &parsedColor,
		    &exactColor) != Success)
	    || (X11WasmFindResource(testCursor) == NULL)
	    || !X11WasmFindResource(testCursor)->hasCursorImage
	    || (BrowserCursorShape(testCursor) != BrowserJsXId(testCursor))) {
	goto cleanup;
    }
    (void)XFreeCursor(&x11wasm_browserDisplay.display, testCursor);
    testCursor = None;
    (void)XUnloadFont(&x11wasm_browserDisplay.display, cursorFont);
    cursorFont = None;
    (void)XUnloadFont(&x11wasm_browserDisplay.display, cursorMaskFont);
    cursorMaskFont = None;
    (void)XUnloadFont(&x11wasm_browserDisplay.display, queryFont);
    queryFont = None;

    result = 60;
    if (!XParseColor(&x11wasm_browserDisplay.display, firstColormap,
	    "rgb:1/22/333", &parsedColor)
	    || (parsedColor.red != 0x1111)
	    || (parsedColor.green != 0x2222)
	    || (parsedColor.blue != 0x3333)
	    || (parsedColor.pixel != 0x112233UL)) {
	goto cleanup;
    }
    if (!XAllocNamedColor(&x11wasm_browserDisplay.display, firstColormap,
	    "rgbi:0.5/1/0", &screenColor, &exactColor)
	    || (exactColor.red != 0x8000)
	    || (exactColor.green != 0xffff)
	    || (exactColor.blue != 0)
	    || (screenColor.red != 0x8080)
	    || (screenColor.pixel != 0x80ff00UL)) {
	goto cleanup;
    }
    if (!XParseColor(&x11wasm_browserDisplay.display, firstColormap,
	    "gray75", &parsedColor)
	    || (parsedColor.red != 0xbfbf)
	    || (parsedColor.green != 0xbfbf)
	    || (parsedColor.blue != 0xbfbf)
	    || (parsedColor.pixel != 0xbfbfbfUL)) {
	goto cleanup;
    }
    if (!XLookupColor(&x11wasm_browserDisplay.display, firstColormap,
	    "Dark Slate Gray", &exactColor, &screenColor)
	    || (exactColor.red != 0x2f2f)
	    || (exactColor.green != 0x4f4f)
	    || (exactColor.blue != 0x4f4f)
	    || (screenColor.pixel != 0x2f4f4fUL)) {
	goto cleanup;
    }
    if (!XLookupColor(&x11wasm_browserDisplay.display, firstColormap,
	    "alice blue", &exactColor, &screenColor)
	    || (exactColor.red != 0xf0f0)
	    || (exactColor.green != 0xf8f8)
	    || (exactColor.blue != 0xffff)
	    || (screenColor.pixel != 0xf0f8ffUL)) {
	goto cleanup;
    }
    if (!XLookupColor(&x11wasm_browserDisplay.display, firstColormap,
	    "DodgerBlue", &exactColor, &screenColor)
	    || (exactColor.red != 0x1e1e)
	    || (exactColor.green != 0x9090)
	    || (exactColor.blue != 0xffff)
	    || (screenColor.pixel != 0x1e90ffUL)) {
	goto cleanup;
    }
    if (!XLookupColor(&x11wasm_browserDisplay.display, firstColormap,
	    "green", &exactColor, &screenColor)
	    || (exactColor.red != 0x0000)
	    || (exactColor.green != 0x8080)
	    || (exactColor.blue != 0x0000)
	    || (screenColor.pixel != 0x008000UL)) {
	goto cleanup;
    }
    if (!XLookupColor(&x11wasm_browserDisplay.display, firstColormap,
	    "lime", &exactColor, &screenColor)
	    || (exactColor.red != 0x0000)
	    || (exactColor.green != 0xffff)
	    || (exactColor.blue != 0x0000)
	    || (screenColor.pixel != 0x00ff00UL)) {
	goto cleanup;
    }
    if ((XParseColor(&x11wasm_browserDisplay.display, firstColormap,
	    "rgb:12345/0/0", &parsedColor) != False)
	    || (XParseColor(&x11wasm_browserDisplay.display, firstColormap,
		    "rgbi:1.1/0/0", &parsedColor) != False)
	    || (XParseColor(&x11wasm_browserDisplay.display, firstColormap,
		    "gray101", &parsedColor) != False)) {
	goto cleanup;
    }

    if (XParseColor(&x11wasm_browserDisplay.display, (Colormap)0x7fffffebUL, "red",
	    NULL) != False) {
	goto cleanup;
    }
    result = 70;
    XSetAuthorization(NULL, 0, NULL, 0);
    if ((XChangeSaveSet(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
		    SetModeInsert) != Success)
	    || (XAddToSaveSet(&x11wasm_browserDisplay.display,
		    x11wasm_browserDisplay.rootWindow) != Success)
	    || (XRemoveFromSaveSet(&x11wasm_browserDisplay.display,
		    x11wasm_browserDisplay.rootWindow) != Success)
	    || (XSetCloseDownMode(&x11wasm_browserDisplay.display, DestroyAll)
		    != Success)
	    || (XSetCloseDownMode(&x11wasm_browserDisplay.display, RetainPermanent)
		    != Success)
	    || (XSetCloseDownMode(&x11wasm_browserDisplay.display, RetainTemporary)
		    != Success)
	    || (XKillClient(&x11wasm_browserDisplay.display, AllTemporary)
		    != Success)
	    || (XKillClient(&x11wasm_browserDisplay.display,
		    x11wasm_browserDisplay.rootWindow) != Success)
	    || (XActivateScreenSaver(&x11wasm_browserDisplay.display) != Success)
	    || (XResetScreenSaver(&x11wasm_browserDisplay.display) != Success)) {
	goto cleanup;
    }
    result = 71;
    if ((XGrabButton(&x11wasm_browserDisplay.display, Button1, AnyModifier,
		    x11wasm_browserDisplay.rootWindow, False, ButtonPressMask,
		    GrabModeAsync, GrabModeAsync, None, None) != Success)
	    || (XUngrabButton(&x11wasm_browserDisplay.display, AnyButton,
		    AnyModifier, x11wasm_browserDisplay.rootWindow) != Success)
	    || (XGrabKey(&x11wasm_browserDisplay.display, AnyKey, AnyModifier,
		    x11wasm_browserDisplay.rootWindow, False, GrabModeAsync,
		    GrabModeAsync) != Success)
		    || (XUngrabKey(&x11wasm_browserDisplay.display, AnyKey, AnyModifier,
			    x11wasm_browserDisplay.rootWindow) != Success)) {
		goto cleanup;
	    }
	    passiveGrabKeycode = XKeysymToKeycode(&x11wasm_browserDisplay.display, XK_a);
	    if ((passiveGrabKeycode == 0)
		    || (XGrabButton(&x11wasm_browserDisplay.display, Button1, ShiftMask,
			    x11wasm_browserDisplay.rootWindow, False,
			    ButtonPressMask | ButtonReleaseMask, GrabModeSync,
			    GrabModeAsync, None, None) != Success)
		    || !X11WasmQueuePointerEvent(ButtonPress,
			    x11wasm_browserDisplay.rootWindow, Button1, ShiftMask, 7, 9,
			    1200)
		    || (x11wasm_browserDisplay.pointerGrabWindow
			    != x11wasm_browserDisplay.rootWindow)
		    || !x11wasm_browserDisplay.pointerGrabPassive
		    || (x11wasm_browserDisplay.pointerGrabPointerMode != GrabModeSync)
		    || (x11wasm_browserDisplay.pointerGrabKeyboardMode != GrabModeAsync)
		    || !X11WasmQueuePointerEvent(ButtonRelease,
			    x11wasm_browserDisplay.rootWindow, Button1,
			    ShiftMask | Button1Mask, 7, 9, 1201)
		    || !x11wasm_browserDisplay.pointerGrabPassive
		    || (XAllowEvents(&x11wasm_browserDisplay.display, AsyncPointer,
			    CurrentTime) != Success)
		    || (x11wasm_browserDisplay.pointerGrabWindow != None)
		    || x11wasm_browserDisplay.pointerGrabPassive
		    || (XUngrabButton(&x11wasm_browserDisplay.display, Button1,
			    ShiftMask, x11wasm_browserDisplay.rootWindow) != Success)
		    || (XGrabKey(&x11wasm_browserDisplay.display, passiveGrabKeycode,
			    ShiftMask, x11wasm_browserDisplay.rootWindow, False,
			    GrabModeAsync, GrabModeSync) != Success)
		    || !BrowserQueueKeyEventFields(KeyPress,
			    x11wasm_browserDisplay.rootWindow, passiveGrabKeycode, XK_a,
			    ShiftMask, 7, 9, 1210, 0)
		    || (x11wasm_browserDisplay.keyboardGrabWindow
			    != x11wasm_browserDisplay.rootWindow)
		    || !x11wasm_browserDisplay.keyboardGrabPassive
		    || (x11wasm_browserDisplay.keyboardGrabPointerMode != GrabModeAsync)
		    || (x11wasm_browserDisplay.keyboardGrabKeyboardMode != GrabModeSync)
		    || !BrowserQueueKeyEventFields(KeyRelease,
			    x11wasm_browserDisplay.rootWindow, passiveGrabKeycode, XK_a,
			    ShiftMask, 7, 9, 1211, 0)
		    || !x11wasm_browserDisplay.keyboardGrabPassive
		    || (XAllowEvents(&x11wasm_browserDisplay.display, AsyncKeyboard,
			    CurrentTime) != Success)
		    || (x11wasm_browserDisplay.keyboardGrabWindow != None)
		    || x11wasm_browserDisplay.keyboardGrabPassive
		    || (XUngrabKey(&x11wasm_browserDisplay.display, passiveGrabKeycode,
			    ShiftMask, x11wasm_browserDisplay.rootWindow) != Success)) {
		goto cleanup;
	    }
	    BrowserClearEventQueue();
	    result = 72;
    if ((XGrabPointer(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
		    False, ButtonPressMask, GrabModeSync, GrabModeSync,
		    None, None, CurrentTime) != GrabSuccess)
	    || (XChangeActivePointerGrab(&x11wasm_browserDisplay.display,
		    PointerMotionMask, None, CurrentTime) != Success)
	    || (x11wasm_browserDisplay.pointerGrabEventMask != PointerMotionMask)
	    || (XAllowEvents(&x11wasm_browserDisplay.display, AsyncBoth, CurrentTime)
		    != Success)
	    || (x11wasm_browserDisplay.pointerGrabPointerMode != GrabModeAsync)
	    || (x11wasm_browserDisplay.pointerGrabKeyboardMode != GrabModeAsync)
	    || (XUngrabPointer(&x11wasm_browserDisplay.display, CurrentTime)
		    != Success)) {
	goto cleanup;
    }
    result = 73;
    if ((XGrabKeyboard(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
		    False, GrabModeSync, GrabModeSync, CurrentTime)
		    != GrabSuccess)
	    || (XAllowEvents(&x11wasm_browserDisplay.display, AsyncBoth, CurrentTime)
		    != Success)
	    || (x11wasm_browserDisplay.keyboardGrabPointerMode != GrabModeAsync)
	    || (x11wasm_browserDisplay.keyboardGrabKeyboardMode != GrabModeAsync)
	    || (XUngrabKeyboard(&x11wasm_browserDisplay.display, CurrentTime)
		    != Success)) {
	goto cleanup;
    }
    result = 74;

    if ((x11wasm_browserDisplay.serverGrabDepth != 0)
	    || (x11wasm_primaryClient.synchronize != 0)
	    || (x11wasm_primaryClient.afterFunction != NULL)) {
	goto cleanup;
    }
    if ((XGetScreenSaver(&x11wasm_browserDisplay.display, &screenSaverTimeout,
	    &screenSaverInterval, &screenSaverPreferBlanking,
	    &screenSaverAllowExposures) != Success)
	    || (screenSaverTimeout != X11_WASM_DEFAULT_SCREEN_SAVER_TIMEOUT)
	    || (screenSaverInterval != X11_WASM_DEFAULT_SCREEN_SAVER_INTERVAL)
	    || (screenSaverPreferBlanking != DefaultBlanking)
	    || (screenSaverAllowExposures != DefaultExposures)) {
	goto cleanup;
    }
    (void)XSetScreenSaver(&x11wasm_browserDisplay.display, 120, 30,
	    PreferBlanking, AllowExposures);
    if ((XGetScreenSaver(&x11wasm_browserDisplay.display, &screenSaverTimeout,
	    &screenSaverInterval, &screenSaverPreferBlanking,
	    &screenSaverAllowExposures) != Success)
	    || (screenSaverTimeout != 120)
	    || (screenSaverInterval != 30)
	    || (screenSaverPreferBlanking != PreferBlanking)
	    || (screenSaverAllowExposures != AllowExposures)) {
	goto cleanup;
    }
    if ((XSetScreenSaver(&x11wasm_browserDisplay.display, -1, -1,
		    DefaultBlanking, DefaultExposures) != Success)
	    || (XGetScreenSaver(&x11wasm_browserDisplay.display, &screenSaverTimeout,
		    &screenSaverInterval, &screenSaverPreferBlanking,
		    &screenSaverAllowExposures) != Success)
	    || (screenSaverTimeout != X11_WASM_DEFAULT_SCREEN_SAVER_TIMEOUT)
	    || (screenSaverInterval != X11_WASM_DEFAULT_SCREEN_SAVER_INTERVAL)
	    || (screenSaverPreferBlanking != DefaultBlanking)
	    || (screenSaverAllowExposures != DefaultExposures)) {
	goto cleanup;
    }
    (void)XSetScreenSaver(&x11wasm_browserDisplay.display, 120, 30,
	    PreferBlanking, AllowExposures);
    result = 75;
    screenSaverInfo = XScreenSaverAllocInfo();
    if (screenSaverInfo == NULL) {
	goto cleanup;
    }
    result = 751;
    if (XScreenSaverQueryInfo(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, screenSaverInfo) != True) {
	goto cleanup;
    }
    result = 752;
    if (screenSaverInfo->window != x11wasm_browserDisplay.rootWindow) {
	goto cleanup;
    }
    result = 753;
    if (screenSaverInfo->state != ScreenSaverOff) {
	goto cleanup;
    }
    result = 754;
    if (screenSaverInfo->kind != ScreenSaverInternal) {
	goto cleanup;
    }
    result = 755;
    if (screenSaverInfo->til_or_since > 120000UL) {
	goto cleanup;
    }
    result = 76;
    (void)XGrabServer(&x11wasm_browserDisplay.display);
    if (x11wasm_browserDisplay.serverGrabDepth != 1) {
	goto cleanup;
    }
    (void)XGrabServer(&x11wasm_browserDisplay.display);
    if (x11wasm_browserDisplay.serverGrabDepth != 2) {
	goto cleanup;
    }
    (void)XUngrabServer(&x11wasm_browserDisplay.display);
    if (x11wasm_browserDisplay.serverGrabDepth != 1) {
	goto cleanup;
    }
    (void)XUngrabServer(&x11wasm_browserDisplay.display);
    if (x11wasm_browserDisplay.serverGrabDepth != 0) {
	goto cleanup;
    }
    (void)XUngrabServer(&x11wasm_browserDisplay.display);
    if (x11wasm_browserDisplay.serverGrabDepth != 0) {
	goto cleanup;
    }
    result = 77;
    oldFlushSerial = x11wasm_browserDisplay.flushSerial;
    oldSyncSerial = x11wasm_browserDisplay.syncSerial;
    oldAfterFunction = XSynchronize(&x11wasm_browserDisplay.display, True);
    if ((oldAfterFunction != NULL)
	    || (x11wasm_primaryClient.synchronize != 1)
	    || (x11wasm_primaryClient.afterFunction != BrowserSynchronizedAfterFunction)
	    || (x11wasm_browserDisplay.flushSerial <= oldFlushSerial)
	    || (x11wasm_browserDisplay.syncSerial <= oldSyncSerial)) {
	goto cleanup;
    }
    oldFlushSerial = x11wasm_browserDisplay.flushSerial;
    oldSyncSerial = x11wasm_browserDisplay.syncSerial;
    oldAfterFunction = XSynchronize(&x11wasm_browserDisplay.display, True);
    if ((oldAfterFunction != BrowserSynchronizedAfterFunction)
	    || (x11wasm_primaryClient.synchronize != 1)
	    || (x11wasm_primaryClient.afterFunction != BrowserSynchronizedAfterFunction)
	    || (x11wasm_browserDisplay.flushSerial <= oldFlushSerial)
	    || (x11wasm_browserDisplay.syncSerial <= oldSyncSerial)) {
	goto cleanup;
    }
    oldAfterFunction = XSynchronize(&x11wasm_browserDisplay.display, False);
    if ((oldAfterFunction != BrowserSynchronizedAfterFunction)
	    || (x11wasm_primaryClient.synchronize != 0)
	    || (x11wasm_primaryClient.afterFunction != NULL)
	    || (XSynchronize(&x11wasm_browserDisplay.display, False) != NULL)) {
	goto cleanup;
    }
    browserTestAfterFunctionCount = 0;
    oldAfterFunction = XSetAfterFunction(&x11wasm_browserDisplay.display,
	    BrowserTestAfterFunction);
    if ((oldAfterFunction != NULL) || (x11wasm_primaryClient.synchronize != 0)
	    || (x11wasm_primaryClient.afterFunction != BrowserTestAfterFunction)
	    || (XNoOp(&x11wasm_browserDisplay.display) != Success)
	    || (browserTestAfterFunctionCount != 1)) {
	goto cleanup;
    }
    oldAfterFunction = XSetAfterFunction(&x11wasm_browserDisplay.display, NULL);
    if ((oldAfterFunction != BrowserTestAfterFunction)
	    || (x11wasm_primaryClient.synchronize != 0)
	    || (x11wasm_primaryClient.afterFunction != NULL)
	    || (browserTestAfterFunctionCount != 1)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    if (modifierBusyKeyPressed) {
	(void)BrowserQueueKeyEventFields(KeyRelease, x11wasm_browserDisplay.rootWindow,
		(KeyCode)X11_WASM_KEYCODE_EQUAL, XK_equal, 0, 0, 0,
		CurrentTime, 0);
	BrowserClearEventQueue();
    }
    (void)XDeleteContext(&x11wasm_browserDisplay.display, contextRidOne, contextOne);
    (void)XDeleteContext(&x11wasm_browserDisplay.display, contextRidOne, contextTwo);
    (void)XDeleteContext(&x11wasm_browserDisplay.display, contextRidTwo, contextOne);
    if (extensionList != NULL) {
	XFreeExtensionList(extensionList);
    }
    if (screenSaverInfo != NULL) {
	XFree(screenSaverInfo);
    }
    if (stringList != NULL) {
	XFreeStringList(stringList);
    }
    if (listedFontNames != NULL) {
	XFreeFontNames(listedFontNames);
    }
    if ((listedFontInfoNames != NULL) || (listedFontInfo != NULL)) {
	XFreeFontInfo(listedFontInfoNames, listedFontInfo,
		listedFontInfoCount);
    }
    if (fontPathList != NULL) {
	XFreeFontPath(fontPathList);
    }
    BrowserClearFontPath();
    if (hostList != NULL) {
	XFree(hostList);
    }
    if (wideList != NULL) {
	XwcFreeStringList(wideList);
    }
    if (missingCharsets != NULL) {
	XFreeStringList(missingCharsets);
    }
    if (fontSet != NULL) {
	XFreeFontSet(&x11wasm_browserDisplay.display, fontSet);
    }
    if (listProp.value != NULL) {
	XFree(listProp.value);
    }
    if (titleProp.value != NULL) {
	XFree(titleProp.value);
    }
    if (iconProp.value != NULL) {
	XFree(iconProp.value);
    }
    if (machineProp.value != NULL) {
	XFree(machineProp.value);
    }
    if (customProp.value != NULL) {
	XFree(customProp.value);
    }
    if (mbProp.value != NULL) {
	XFree(mbProp.value);
    }
    if (utf8Prop.value != NULL) {
	XFree(utf8Prop.value);
    }
    if (stdProp.value != NULL) {
	XFree(stdProp.value);
    }
    if (wideProp.value != NULL) {
	XFree(wideProp.value);
    }
    if (readProp.value != NULL) {
	XFree(readProp.value);
    }
    if (propertyAtoms != NULL) {
	XFree(propertyAtoms);
    }
    if (rotatePropertyData != NULL) {
	XFree(rotatePropertyData);
    }
    if (fetchedCutBuffer != NULL) {
	XFree(fetchedCutBuffer);
    }
    if (fetchedName != NULL) {
	XFree(fetchedName);
    }
    if (fetchedIconName != NULL) {
	XFree(fetchedIconName);
    }
    if (fontAtomName != NULL) {
	XFree(fontAtomName);
    }
    for (atomNameIndex = 0; atomNameIndex < 3; atomNameIndex++) {
	if (batchAtomNameReturns[atomNameIndex] != NULL) {
	    XFree(batchAtomNameReturns[atomNameIndex]);
	}
    }
    if (fontLongPerCharLogical != NULL) {
	ckfree(fontLongPerCharLogical);
    }
    if (queryFontStruct != NULL) {
	XFreeFont(&x11wasm_browserDisplay.display, queryFontStruct);
    }
    if (queryFontInfo != NULL) {
	XFreeFontInfo(NULL, queryFontInfo, 1);
    }
    if (queryGCFontInfo != NULL) {
	XFreeFontInfo(NULL, queryGCFontInfo, 1);
    }
    if (keyboardMapping != NULL) {
	XFree(keyboardMapping);
    }
    if (modifierMap != NULL) {
	XFreeModifiermap(modifierMap);
    }
    if (testCursor != None) {
	(void)XFreeCursor(&x11wasm_browserDisplay.display, testCursor);
    }
    if (inputOnlyGC != NULL) {
	(void)XFreeGC(&x11wasm_browserDisplay.display, inputOnlyGC);
    }
    if (queryGC != NULL) {
	(void)XFreeGC(&x11wasm_browserDisplay.display, queryGC);
    }
    if (queryFont != None) {
	(void)XUnloadFont(&x11wasm_browserDisplay.display, queryFont);
    }
    if (textItemFont != None) {
	(void)XUnloadFont(&x11wasm_browserDisplay.display, textItemFont);
    }
    if (cursorFont != None) {
	(void)XUnloadFont(&x11wasm_browserDisplay.display, cursorFont);
    }
    if (cursorMaskFont != None) {
	(void)XUnloadFont(&x11wasm_browserDisplay.display, cursorMaskFont);
    }
    if (classHintReturn.res_name != NULL) {
	XFree(classHintReturn.res_name);
    }
    if (classHintReturn.res_class != NULL) {
	XFree(classHintReturn.res_class);
    }
    if (commandArgvReturn != NULL) {
	XFreeStringList(commandArgvReturn);
    }
    if (wmHintsReturn != NULL) {
	XFree(wmHintsReturn);
    }
    if (iconSizesReturn != NULL) {
	XFree(iconSizesReturn);
    }
    if (allocatedIconSize != NULL) {
	XFree(allocatedIconSize);
    }
    if (allocatedStandardColormap != NULL) {
	XFree(allocatedStandardColormap);
    }
    if (standardColormapsReturn != NULL) {
	XFree(standardColormapsReturn);
    }
    if (pixmapFormats != NULL) {
	XFree(pixmapFormats);
    }
    if (depthList != NULL) {
	XFree(depthList);
    }
    if (visualInfoList != NULL) {
	XFree(visualInfoList);
    }
    if (colormapWindowsReturn != NULL) {
	XFree(colormapWindowsReturn);
    }
    if (protocolAtomsReturn != NULL) {
	XFree(protocolAtomsReturn);
    }
    if (transientForData != NULL) {
	XFree(transientForData);
    }
    if (reparentChildrenReturn != NULL) {
	XFree(reparentChildrenReturn);
    }
    if (image16 != NULL) {
	(void)XDestroyImage(image16);
    }
    if (invalidFormatImage != NULL) {
	(void)XDestroyImage(invalidFormatImage);
    }
    if (invalidDepthImage != NULL) {
	(void)XDestroyImage(invalidDepthImage);
    }
    if (invalidXYBitmapDepthImage != NULL) {
	(void)XDestroyImage(invalidXYBitmapDepthImage);
    }
    if (invalidOffsetImage != NULL) {
	(void)XDestroyImage(invalidOffsetImage);
    }
    if (invalidBitmapPadImage != NULL) {
	(void)XDestroyImage(invalidBitmapPadImage);
    }
    if (shortStrideImage != NULL) {
	(void)XDestroyImage(shortStrideImage);
    }
    if (bitmapImage != NULL) {
	(void)XDestroyImage(bitmapImage);
    }
    if (subImage16 != NULL) {
	(void)XDestroyImage(subImage16);
    }
    if (subBitmapImage != NULL) {
	(void)XDestroyImage(subBitmapImage);
    }
    if (xyPixmapImage != NULL) {
	(void)XDestroyImage(xyPixmapImage);
    }
    if (subXYPixmapImage != NULL) {
	(void)XDestroyImage(subXYPixmapImage);
    }
    if (xyBitmapReadback != NULL) {
	(void)XDestroyImage(xyBitmapReadback);
    }
    if (xyPixmapReadback != NULL) {
	(void)XDestroyImage(xyPixmapReadback);
    }
    if (xyPixmapWindowReadback != NULL) {
	(void)XDestroyImage(xyPixmapWindowReadback);
    }
    if (xyBitmapSubImage != NULL) {
	(void)XDestroyImage(xyBitmapSubImage);
    }
    if (bitmapDataReadback != NULL) {
	(void)XDestroyImage(bitmapDataReadback);
    }
    if (stackImageReadback != NULL) {
	(void)XDestroyImage(stackImageReadback);
    }
    if (xyBitmapImage != NULL) {
	(void)XDestroyImage(xyBitmapImage);
    }
    if (textReadback != NULL) {
	(void)XDestroyImage(textReadback);
    }
    if (xyBitmapGC != NULL) {
	(void)XFreeGC(&x11wasm_browserDisplay.display, xyBitmapGC);
    }
    if (xyPixmapWindowGC != NULL) {
	(void)XFreeGC(&x11wasm_browserDisplay.display, xyPixmapWindowGC);
    }
    if (textGC != NULL) {
	(void)XFreeGC(&x11wasm_browserDisplay.display, textGC);
    }
    if (xyPixmapWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, xyPixmapWindow);
    }
    if (xyBitmapPixmap != None) {
	(void)XFreePixmap(&x11wasm_browserDisplay.display, xyBitmapPixmap);
    }
    if (bitmapDataPixmap != None) {
	(void)XFreePixmap(&x11wasm_browserDisplay.display, bitmapDataPixmap);
    }
    if (stackImagePixmap != None) {
	(void)XFreePixmap(&x11wasm_browserDisplay.display, stackImagePixmap);
    }
    if (cursorSourcePixmap != None) {
	(void)XFreePixmap(&x11wasm_browserDisplay.display, cursorSourcePixmap);
    }
    if (cursorMaskPixmap != None) {
	(void)XFreePixmap(&x11wasm_browserDisplay.display, cursorMaskPixmap);
    }
    if (textPixmap != None) {
	(void)XFreePixmap(&x11wasm_browserDisplay.display, textPixmap);
    }
    if (regionA != NULL) {
	XDestroyRegion(regionA);
    }
    if (regionB != NULL) {
	XDestroyRegion(regionB);
    }
    if (regionC != NULL) {
	XDestroyRegion(regionC);
    }
    if (polygonRegion != NULL) {
	XDestroyRegion(polygonRegion);
    }
    XFree(preeditSpotReturn);
    XFree(preeditAreaReturn);
    XFree(preeditAreaNeededReturn);
    XFree(statusAreaReturn);
    if (preeditAttributes != NULL) {
	XFree(preeditAttributes);
    }
    if (statusAttributes != NULL) {
	XFree(statusAttributes);
    }
    if (inputContext != NULL) {
	XDestroyIC(inputContext);
    }
    if (inputMethod != NULL) {
	(void)XCloseIM(inputMethod);
    }
    x11wasm_ioErrorHandler = savedIOErrorHandler;
    if (x11wasm_localeModifiers != NULL) {
	ckfree(x11wasm_localeModifiers);
    }
    x11wasm_localeModifiers = savedLocaleModifiers;
    x11wasm_browserDisplay.serverGrabDepth = 0;
    BrowserSyncServerGrabState();
    x11wasm_primaryClient.synchronize = 0;
    x11wasm_primaryClient.afterFunction = NULL;
    x11wasm_primaryClient.runningAfterFunction = 0;
    BrowserSyncSynchronizeState(&x11wasm_browserDisplay.display);
    x11wasm_browserDisplay.screenSaverTimeout = X11_WASM_DEFAULT_SCREEN_SAVER_TIMEOUT;
    x11wasm_browserDisplay.screenSaverInterval = X11_WASM_DEFAULT_SCREEN_SAVER_INTERVAL;
    x11wasm_browserDisplay.screenSaverPreferBlanking = DefaultBlanking;
    x11wasm_browserDisplay.screenSaverAllowExposures = DefaultExposures;
    (void)X11WasmJsSetScreenSaverSettings(
	    X11_WASM_DEFAULT_SCREEN_SAVER_TIMEOUT,
	    X11_WASM_DEFAULT_SCREEN_SAVER_INTERVAL, DefaultBlanking,
	    DefaultExposures);
    BrowserResetHostAccessControl();
    if (copyExposurePixmap != None) {
	(void)XFreePixmap(&x11wasm_browserDisplay.display, copyExposurePixmap);
    }
    if (widePixmap != None) {
	(void)XFreePixmap(&x11wasm_browserDisplay.display, widePixmap);
    }
    if (pixmap != None) {
	(void)XFreePixmap(&x11wasm_browserDisplay.display, pixmap);
    }
    if (window != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, window);
    }
    if (notifyWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, notifyWindow);
    }
    if (destroyGrandchildWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, destroyGrandchildWindow);
    }
    if (destroyChildWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, destroyChildWindow);
    }
    if (destroyParentWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, destroyParentWindow);
    }
    if (simpleWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, simpleWindow);
    }
    if (inputOnlyWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, inputOnlyWindow);
    }
    if (cursorWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, cursorWindow);
    }
    if (invalidInputOnlyWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, invalidInputOnlyWindow);
    }
    if (gravitySouthEastWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, gravitySouthEastWindow);
    }
    if (gravityCenterWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, gravityCenterWindow);
    }
    if (gravityUnmapWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, gravityUnmapWindow);
    }
    if (gravityParentWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, gravityParentWindow);
    }
    if (mapSubTopWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, mapSubTopWindow);
    }
    if (mapSubMiddleWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, mapSubMiddleWindow);
    }
    if (mapSubBottomWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, mapSubBottomWindow);
    }
    if (mapSubParentWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, mapSubParentWindow);
    }
    if (reparentChildWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, reparentChildWindow);
    }
    if (reparentNewParentWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, reparentNewParentWindow);
    }
    if (reparentOldParentWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, reparentOldParentWindow);
    }
    if (firstColormap != None) {
	(void)XFreeColormap(&x11wasm_browserDisplay.display, firstColormap);
    }
    if (secondColormap != None) {
	(void)XFreeColormap(&x11wasm_browserDisplay.display, secondColormap);
    }
    return result;
}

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
    if ((pixmapFormats == NULL) || (pixmapFormatCount != 2)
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
    if ((depthList == NULL) || (depthCount != 2) || (depthList[0] != 24)
            || (depthList[1] != 1)) {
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
    if ((visualList == NULL) || (visualCount != 1)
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
    if ((visualList == NULL) || (visualCount != 1)) {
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
    Colormap copiedColormap = None;
    Colormap *installedColormaps = NULL;
    int installedColormapCount = -1;
    XColor storedColor;
    XColor storedColors[2];
    unsigned long allocatedPixels[2];
    unsigned long extraAllocatedPixel;
    unsigned long allocatedPlaneMask;
    unsigned long planeFreePixel;
    unsigned long planeMasks[2];
    unsigned long contigPlaneMasks[3];
    unsigned long contigPlaneMask;
    unsigned long contigPixels[2];
    unsigned long colorPlanePixels[2];
    unsigned long colorPlaneMask;
    unsigned long colorPlaneCombination;
    unsigned long contigColorPlanePixels[2];
    unsigned long contigColorPlaneMask;
    unsigned long contigColorPlaneCombination;
    unsigned long redMaskReturn = 0;
    unsigned long greenMaskReturn = 0;
    unsigned long blueMaskReturn = 0;
    unsigned long contigRedMaskReturn = 0;
    unsigned long contigGreenMaskReturn = 0;
    unsigned long contigBlueMaskReturn = 0;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    memset(&attributes, 0, sizeof(attributes));
    memset(&windowAttributes, 0, sizeof(windowAttributes));
    memset(&storedColor, 0, sizeof(storedColor));
    memset(storedColors, 0, sizeof(storedColors));
    memset(allocatedPixels, 0, sizeof(allocatedPixels));
    extraAllocatedPixel = 0;
    allocatedPlaneMask = 0;
    memset(planeMasks, 0, sizeof(planeMasks));
    memset(contigPlaneMasks, 0, sizeof(contigPlaneMasks));
    contigPlaneMask = 0;
    memset(contigPixels, 0, sizeof(contigPixels));
    memset(colorPlanePixels, 0, sizeof(colorPlanePixels));
    colorPlaneMask = 0;
    colorPlaneCombination = 0;
    memset(contigColorPlanePixels, 0, sizeof(contigColorPlanePixels));
    contigColorPlaneMask = 0;
    contigColorPlaneCombination = 0;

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

    storedColor.pixel = 0x010203UL;
    storedColor.red = 0x1111;
    storedColor.green = 0x2222;
    storedColor.blue = 0x3333;
    storedColor.flags = DoRed | DoGreen | DoBlue;
    if (XStoreColor(display, colormap, &storedColor) != Success) {
	goto cleanup;
    }
    storedColor.pixel = 0x010203UL;
    if ((XQueryColor(display, colormap, &storedColor) != Success)
	    || (storedColor.red != 0x1111)
	    || (storedColor.green != 0x2222)
	    || (storedColor.blue != 0x3333)
	    || (storedColor.flags != (DoRed | DoGreen | DoBlue))) {
	goto cleanup;
    }

    storedColors[0].pixel = 0x010204UL;
    storedColors[0].red = 0xaaaa;
    storedColors[0].green = 0xbbbb;
    storedColors[0].blue = 0xcccc;
    storedColors[0].flags = DoRed | DoGreen | DoBlue;
    storedColors[1].pixel = 0x010205UL;
    storedColors[1].red = 0xdddd;
    storedColors[1].green = 0xeeee;
    storedColors[1].blue = 0xffff;
    storedColors[1].flags = DoRed | DoGreen | DoBlue;
    if ((XStoreColors(display, colormap, storedColors, 2) != Success)
	    || (XQueryColors(display, colormap, storedColors, 2) != Success)
	    || (storedColors[0].red != 0xaaaa)
	    || (storedColors[0].green != 0xbbbb)
	    || (storedColors[0].blue != 0xcccc)
	    || (storedColors[1].red != 0xdddd)
	    || (storedColors[1].green != 0xeeee)
	    || (storedColors[1].blue != 0xffff)) {
	goto cleanup;
    }

    if (XStoreNamedColor(display, colormap, "red", 0x010206UL,
	    DoRed | DoGreen | DoBlue) != Success) {
	goto cleanup;
    }
    storedColor.pixel = 0x010206UL;
    if ((XQueryColor(display, colormap, &storedColor) != Success)
	    || (storedColor.red != 0xffff)
	    || (storedColor.green != 0)
	    || (storedColor.blue != 0)) {
	goto cleanup;
    }
    storedColor.pixel = 0x010207UL;
    storedColor.red = 0x1111;
    storedColor.green = 0x2222;
    storedColor.blue = 0x3333;
    storedColor.flags = DoRed | DoGreen | DoBlue;
    if ((XStoreColor(display, colormap, &storedColor) != Success)
	    || (XStoreNamedColor(display, colormap, "red", storedColor.pixel,
		    DoRed) != Success)) {
	goto cleanup;
    }
    storedColor.pixel = 0x010207UL;
    if ((XQueryColor(display, colormap, &storedColor) != Success)
	    || (storedColor.red != 0xffff)
	    || (storedColor.green != 0x2222)
	    || (storedColor.blue != 0x3333)) {
	goto cleanup;
    }

    if (!XAllocColorCells(display, colormap, False, planeMasks, 2,
	    allocatedPixels, 2)
	    || (allocatedPixels[0] == allocatedPixels[1])
	    || (planeMasks[0] != 1UL)
	    || (planeMasks[1] != 2UL)) {
	goto cleanup;
    }
    allocatedPlaneMask = planeMasks[0] | planeMasks[1];
    if (((allocatedPixels[0] & allocatedPlaneMask) != 0)
	    || ((allocatedPixels[1] & allocatedPlaneMask) != 0)
	    || !XAllocColorCells(display, colormap, False, NULL, 0,
		    &extraAllocatedPixel, 1)
	    || (extraAllocatedPixel <= (allocatedPixels[1]
		    | allocatedPlaneMask))) {
	goto cleanup;
    }
    storedColor.pixel = allocatedPixels[0];
    if ((XQueryColor(display, colormap, &storedColor) != Success)
	    || (storedColor.red != 0)
	    || (storedColor.green != 0)
	    || (storedColor.blue != 0)) {
	goto cleanup;
    }
    if (!XAllocColorCells(display, colormap, True, contigPlaneMasks, 3,
	    contigPixels, 2)
	    || (contigPixels[0] == contigPixels[1])
	    || (contigPlaneMasks[0] == 0UL)
	    || (contigPlaneMasks[1] == 0UL)
	    || (contigPlaneMasks[2] == 0UL)
	    || ((contigPlaneMasks[0] & contigPlaneMasks[1]) != 0UL)
	    || ((contigPlaneMasks[0] & contigPlaneMasks[2]) != 0UL)
	    || ((contigPlaneMasks[1] & contigPlaneMasks[2]) != 0UL)) {
	goto cleanup;
    }
    contigPlaneMask = contigPlaneMasks[0] | contigPlaneMasks[1]
	    | contigPlaneMasks[2];
    if (!BrowserTestMaskHasContiguousBits(contigPlaneMask)
	    || ((contigPixels[0] & contigPlaneMask) != 0UL)
	    || ((contigPixels[1] & contigPlaneMask) != 0UL)) {
	goto cleanup;
    }

    if (!XAllocColorPlanes(display, colormap, False, colorPlanePixels, 2, 1,
	    1, 1, &redMaskReturn, &greenMaskReturn, &blueMaskReturn)
	    || (colorPlanePixels[0] == colorPlanePixels[1])
	    || (redMaskReturn != 0x00010000UL)
	    || (greenMaskReturn != 0x00000100UL)
	    || (blueMaskReturn != 0x00000001UL)) {
	goto cleanup;
    }
    colorPlaneMask = redMaskReturn | greenMaskReturn | blueMaskReturn;
    colorPlaneCombination = colorPlanePixels[0] | colorPlaneMask;
    storedColor.pixel = colorPlaneCombination;
    if (((colorPlanePixels[0] & colorPlaneMask) != 0)
	    || ((colorPlanePixels[1] & colorPlaneMask) != 0)
	    || (XQueryColor(display, colormap, &storedColor) != Success)
	    || (storedColor.red != 0)
	    || (storedColor.green != 0)
	    || (storedColor.blue != 0)) {
	goto cleanup;
    }
    if (!XAllocColorPlanes(display, colormap, True, contigColorPlanePixels,
	    2, 2, 2, 2, &contigRedMaskReturn, &contigGreenMaskReturn,
	    &contigBlueMaskReturn)
	    || (contigColorPlanePixels[0] == contigColorPlanePixels[1])
	    || (contigRedMaskReturn == 0UL)
	    || (contigGreenMaskReturn == 0UL)
	    || (contigBlueMaskReturn == 0UL)
	    || ((contigRedMaskReturn & contigGreenMaskReturn) != 0UL)
	    || ((contigRedMaskReturn & contigBlueMaskReturn) != 0UL)
	    || ((contigGreenMaskReturn & contigBlueMaskReturn) != 0UL)
	    || !BrowserTestMaskHasContiguousBits(contigRedMaskReturn)
	    || !BrowserTestMaskHasContiguousBits(contigGreenMaskReturn)
	    || !BrowserTestMaskHasContiguousBits(contigBlueMaskReturn)) {
	goto cleanup;
    }
    contigColorPlaneMask = contigRedMaskReturn | contigGreenMaskReturn
	    | contigBlueMaskReturn;
    contigColorPlaneCombination = contigColorPlanePixels[0]
	    | contigColorPlaneMask;
    storedColor.pixel = contigColorPlaneCombination;
    if (((contigColorPlanePixels[0] & contigColorPlaneMask) != 0UL)
	    || ((contigColorPlanePixels[1] & contigColorPlaneMask) != 0UL)
	    || (XQueryColor(display, colormap, &storedColor) != Success)
	    || (storedColor.red != 0)
	    || (storedColor.green != 0)
	    || (storedColor.blue != 0)) {
	goto cleanup;
    }

    storedColors[0].pixel = 0x010220UL;
    storedColors[0].red = 0x1111;
    storedColors[0].green = 0x2222;
    storedColors[0].blue = 0x3333;
    storedColors[0].flags = DoRed | DoGreen | DoBlue;
    storedColors[1].pixel = 0x010221UL;
    storedColors[1].red = 0x4444;
    storedColors[1].green = 0x5555;
    storedColors[1].blue = 0x6666;
    storedColors[1].flags = DoRed | DoGreen | DoBlue;
    planeFreePixel = 0x010220UL;
    storedColor.pixel = 0x010221UL;
    if ((XStoreColors(display, colormap, storedColors, 2) != Success)
	    || (XFreeColors(display, colormap, &planeFreePixel, 1, 0x1UL)
		    != Success)
	    || (XQueryColor(display, colormap, &storedColor) != Success)
	    || (storedColor.red != 0x0101)
	    || (storedColor.green != 0x0202)
	    || (storedColor.blue != 0x2121)) {
	goto cleanup;
    }

    copiedColormap = XCopyColormapAndFree(display, colormap);
    storedColor.pixel = 0x010206UL;
    if ((copiedColormap == None)
	    || (XQueryColor(display, copiedColormap, &storedColor) != Success)
	    || (storedColor.red != 0xffff)
	    || (storedColor.green != 0)
	    || (storedColor.blue != 0)) {
	goto cleanup;
    }
    storedColor.pixel = 0x010206UL;
    if ((XQueryColor(display, colormap, &storedColor) != Success)
	    || (storedColor.red != 0x0101)
	    || (storedColor.green != 0x0202)
	    || (storedColor.blue != 0x0606)) {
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
    if (copiedColormap != None) {
	(void)XFreeColormap(display, copiedColormap);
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

EMSCRIPTEN_KEEPALIVE int
X11WasmTestBitmapFileApis(void)
{
    Display *display;
    const char *readPath = "x11wasm-bitmap-read.xbm";
    const char *writePath = "x11wasm-bitmap-write.xbm";
    const char *shortPath = "x11wasm-bitmap-short.xbm";
    const char *invalidPath = "x11wasm-bitmap-invalid.xbm";
    const char *missingPath = "x11wasm-bitmap-missing.xbm";
    const char fixture[] =
	    "#define sample_width 3\n"
	    "#define sample_height 2\n"
	    "#define sample_x_hot 1\n"
	    "#define sample_y_hot 0\n"
	    "static unsigned char sample_bits[] = { 0x05, 0x02 };\n";
    const char shortFixture[] =
	    "#define old_width 9\n"
	    "#define old_height 1\n"
	    "static short old_bits[] = { 0x0101 };\n";
    const char invalidFixture[] = "not a bitmap\n";
    FILE *file = NULL;
    unsigned int width = 0U;
    unsigned int height = 0U;
    unsigned char *data = NULL;
    Pixmap pixmap = None;
    XImage *readback = NULL;
    int xHot = -2;
    int yHot = -2;
    int result = 0;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    (void)remove(readPath);
    (void)remove(writePath);
    (void)remove(shortPath);
    (void)remove(invalidPath);
    (void)remove(missingPath);

    file = fopen(readPath, "wb");
    if ((file == NULL)
	    || (fwrite(fixture, 1U, sizeof(fixture) - 1U, file)
		    != sizeof(fixture) - 1U)
	    || (fclose(file) != 0)) {
	file = NULL;
	goto cleanup;
    }
    file = NULL;
    if (XReadBitmapFileData(missingPath, &width, &height, &data, &xHot,
	    &yHot) != BitmapOpenFailed) {
	goto cleanup;
    }
    if ((XReadBitmapFileData(readPath, &width, &height, &data, &xHot,
	    &yHot) != BitmapSuccess)
	    || (width != 3U) || (height != 2U) || (xHot != 1)
	    || (yHot != 0) || (data == NULL) || (data[0] != 0x05U)
	    || (data[1] != 0x02U)) {
	goto cleanup;
    }
    XFree(data);
    data = NULL;
    xHot = -2;
    yHot = -2;
    if ((XReadBitmapFile(display, (Drawable)x11wasm_browserDisplay.rootWindow,
	    readPath, &width, &height, &pixmap, &xHot, &yHot)
	    != BitmapSuccess)
	    || (width != 3U) || (height != 2U) || (xHot != 1)
	    || (yHot != 0) || (pixmap == None)) {
	goto cleanup;
    }
    readback = XGetImage(display, pixmap, 0, 0, width, height, AllPlanes,
	    ZPixmap);
    if ((readback == NULL)
	    || (XGetPixel(readback, 0, 0) != 1UL)
	    || (XGetPixel(readback, 1, 0) != 0UL)
	    || (XGetPixel(readback, 2, 0) != 1UL)
	    || (XGetPixel(readback, 0, 1) != 0UL)
	    || (XGetPixel(readback, 1, 1) != 1UL)
	    || (XGetPixel(readback, 2, 1) != 0UL)) {
	goto cleanup;
    }
    if (XWriteBitmapFile(display, writePath, pixmap, width, height, 2, 1)
	    != BitmapSuccess) {
	goto cleanup;
    }
    if ((XReadBitmapFileData(writePath, &width, &height, &data, &xHot,
	    &yHot) != BitmapSuccess)
	    || (width != 3U) || (height != 2U) || (xHot != 2)
	    || (yHot != 1) || (data == NULL) || (data[0] != 0x05U)
	    || (data[1] != 0x02U)) {
	goto cleanup;
    }
    XFree(data);
    data = NULL;

    file = fopen(shortPath, "wb");
    if ((file == NULL)
	    || (fwrite(shortFixture, 1U, sizeof(shortFixture) - 1U, file)
		    != sizeof(shortFixture) - 1U)
	    || (fclose(file) != 0)) {
	file = NULL;
	goto cleanup;
    }
    file = NULL;
    if ((XReadBitmapFileData(shortPath, &width, &height, &data, NULL, NULL)
	    != BitmapSuccess)
	    || (width != 9U) || (height != 1U) || (data == NULL)
	    || (data[0] != 0x01U) || (data[1] != 0x01U)) {
	goto cleanup;
    }
    XFree(data);
    data = NULL;

    file = fopen(invalidPath, "wb");
    if ((file == NULL)
	    || (fwrite(invalidFixture, 1U, sizeof(invalidFixture) - 1U, file)
		    != sizeof(invalidFixture) - 1U)
	    || (fclose(file) != 0)) {
	file = NULL;
	goto cleanup;
    }
    file = NULL;
    if (XReadBitmapFileData(invalidPath, &width, &height, &data, NULL, NULL)
	    != BitmapFileInvalid) {
	goto cleanup;
    }

    result = 1;

cleanup:
    if (file != NULL) {
	(void)fclose(file);
    }
    if (data != NULL) {
	XFree(data);
    }
    if (readback != NULL) {
	(void)XDestroyImage(readback);
    }
    if (pixmap != None) {
	(void)XFreePixmap(display, pixmap);
    }
    (void)remove(readPath);
    (void)remove(writePath);
    (void)remove(shortPath);
    (void)remove(invalidPath);
    BrowserClearEventQueue();
    return result;
}

static int
BrowserTestXrmResourceEquals(
    XrmDatabase database,
    const char *resourceName,
    const char *resourceClass,
    const char *expectedValue)
{
    XrmValue value;
    char *resourceType = NULL;

    value.size = 0U;
    value.addr = NULL;
    if (!XrmGetResource(database, resourceName, resourceClass,
	    &resourceType, &value)) {
	return 0;
    }
    return (resourceType != NULL) && (strcmp(resourceType, "String") == 0)
	    && (value.addr != NULL)
	    && (strcmp((const char *)value.addr, expectedValue) == 0)
	    && (value.size == ((unsigned int)strlen(expectedValue) + 1U));
}

typedef struct BrowserTestXrmEnumerateState {
    int count;
    int invalid;
    int sawGlobalGeometry;
    int sawWildcardGeometry;
    int sawGeometry;
    int sawForeground;
    int sawBackground;
    int sawEmpty;
    int sawPrefixRoot;
    int sawOneLevel;
    int sawQuestionAccent;
    int sawLooseBacktrack;
    int stopOnGeometry;
    int stopped;
} BrowserTestXrmEnumerateState;

static int
BrowserTestXrmValueEquals(
    XrmRepresentation *type,
    XrmValue *value,
    const char *expectedValue)
{
    return (type != NULL) && (*type == XrmStringToRepresentation("String"))
	    && (value != NULL) && (value->addr != NULL)
	    && (strcmp((const char *)value->addr, expectedValue) == 0)
	    && (value->size == ((unsigned int)strlen(expectedValue) + 1U));
}

static Bool
BrowserTestXrmEnumerateProc(
    XrmDatabase *databasePtr,
    XrmBindingList bindings,
    XrmQuarkList quarks,
    XrmRepresentation *type,
    XrmValue *value,
    XPointer closure)
{
    BrowserTestXrmEnumerateState *statePtr =
	    (BrowserTestXrmEnumerateState *)closure;
    const char *first = (quarks != NULL) ? XrmQuarkToString(quarks[0]) : NULL;
    const char *second = ((quarks != NULL) && (quarks[0] != NULLQUARK))
	    ? XrmQuarkToString(quarks[1]) : NULL;
    const char *third = ((quarks != NULL) && (quarks[0] != NULLQUARK)
	    && (quarks[1] != NULLQUARK)) ? XrmQuarkToString(quarks[2]) : NULL;

    if ((statePtr == NULL) || (databasePtr == NULL) || (*databasePtr == NULL)
	    || (bindings == NULL) || (quarks == NULL)
	    || (first == NULL)) {
	return False;
    }
    statePtr->count++;
    if ((strcmp(first, "geometry") == 0) && (second == NULL)
	    && (bindings[0] == XrmBindLoosely)
	    && BrowserTestXrmValueEquals(type, value, "global-geometry")) {
	statePtr->sawGlobalGeometry = 1;
    } else if ((strcmp(first, "wish") == 0)
	    && (second != NULL) && (strcmp(second, "geometry") == 0)
	    && (quarks[2] == NULLQUARK)
	    && (bindings[0] == XrmBindTightly)
	    && (bindings[1] == XrmBindLoosely)
	    && BrowserTestXrmValueEquals(type, value,
		    "wildcard-geometry")) {
	statePtr->sawWildcardGeometry = 1;
    } else if ((strcmp(first, "wish") == 0)
	    && (second != NULL) && (strcmp(second, "geometry") == 0)
	    && (quarks[2] == NULLQUARK)
	    && (bindings[0] == XrmBindTightly)
	    && (bindings[1] == XrmBindTightly)
	    && BrowserTestXrmValueEquals(type, value, "last-geometry")) {
	statePtr->sawGeometry = 1;
	if (statePtr->stopOnGeometry) {
	    statePtr->stopped = 1;
	    return True;
	}
    } else if ((strcmp(first, "wish") == 0)
	    && (second != NULL) && (strcmp(second, "foreground") == 0)
	    && (quarks[2] == NULLQUARK)
	    && (bindings[0] == XrmBindTightly)
	    && (bindings[1] == XrmBindLoosely)
	    && BrowserTestXrmValueEquals(type, value,
		    "wildcard-foreground")) {
	statePtr->sawForeground = 1;
    } else if ((strcmp(first, "Background") == 0) && (second == NULL)
	    && (bindings[0] == XrmBindLoosely)
	    && BrowserTestXrmValueEquals(type, value,
		    "class-background")) {
	statePtr->sawBackground = 1;
    } else if ((strcmp(first, "wish") == 0) && (second == NULL)
	    && (bindings[0] == XrmBindTightly)
	    && BrowserTestXrmValueEquals(type, value, "prefix-root")) {
	statePtr->sawPrefixRoot = 1;
    } else if ((strcmp(first, "wish") == 0)
	    && (second != NULL) && (strcmp(second, "empty") == 0)
	    && (quarks[2] == NULLQUARK)
	    && BrowserTestXrmValueEquals(type, value, "")) {
	statePtr->sawEmpty = 1;
    } else if ((strcmp(first, "wish") == 0)
	    && (second != NULL) && (strcmp(second, "geometry") == 0)
	    && (quarks[2] == NULLQUARK)
	    && (bindings[0] == XrmBindTightly)
	    && (bindings[1] == XrmBindTightly)
	    && BrowserTestXrmValueEquals(type, value, "one-level")) {
	statePtr->sawOneLevel = 1;
    } else if ((strcmp(first, "wish") == 0)
	    && (second != NULL) && (strcmp(second, "?") == 0)
	    && (third != NULL) && (strcmp(third, "accent") == 0)
	    && (quarks[3] == NULLQUARK)
	    && (bindings[0] == XrmBindTightly)
	    && (bindings[1] == XrmBindTightly)
	    && (bindings[2] == XrmBindTightly)
	    && BrowserTestXrmValueEquals(type, value, "question-accent")) {
	statePtr->sawQuestionAccent = 1;
    } else if ((strcmp(first, "a") == 0)
	    && (second != NULL) && (strcmp(second, "b") == 0)
	    && (quarks[2] == NULLQUARK)
	    && (bindings[0] == XrmBindLoosely)
	    && (bindings[1] == XrmBindTightly)
	    && BrowserTestXrmValueEquals(type, value, "loose-backtrack")) {
	statePtr->sawLooseBacktrack = 1;
    } else {
	statePtr->invalid = 1;
    }
    return False;
}

static int
BrowserTestWriteTextFile(
    const char *path,
    const char *text)
{
    FILE *file;
    size_t length;
    int ok;

    if ((path == NULL) || (text == NULL)) {
	return 0;
    }
    file = fopen(path, "wb");
    if (file == NULL) {
	return 0;
    }
    length = strlen(text);
    ok = (fwrite(text, 1U, length, file) == length);
    if (fclose(file) != 0) {
	ok = 0;
    }
    return ok;
}

static int
BrowserTestXrmDatabaseApis(void)
{
    Display *display;
    const char binaryData[] = { 'A', '\0', 'B', 'C' };
    const char resourceText[] =
	    "! ignored comment\n"
	    "# ignored: hash-comment\n"
	    "*geometry: global-geometry\n"
	    "wish*geometry: wildcard-geometry\n"
	    "wish.geometry: exact-geometry\n"
	    "wish*foreground: wildcard-foreground\n"
	    "*Background: class-background\n"
	    "wish.geometry: last-geometry\n"
	    "wish.empty:\n";
    const char xrmFileText[] =
	    "# file.comment: ignored\n"
	    "# include x11wasm-xrm-include/included.txt\n"
	    "# include x11wasm-xrm-include/missing.txt\n"
	    "wish.geometry: file-geometry\n"
	    "wish.file: file-value\n"
	    "wish.continued: first\\\n"
	    " second\\\n"
	    " third\n"
	    "wish.crlfContinued: crlf\\\r\n"
	    " value\r\n"
	    "wish.escaped:\\ leading\\\\path\\nline\n"
	    "wish.unknownEscape: keep\\qslash\n"
	    "wish.octalShort: a\\1b\n"
	    "wish.octalPair: a\\12b\n"
	    "wish.octalFull: a\\123b\n"
	    "wish.embeddedSpace: a\\ b\n"
	    "wish.trailing: value   \n";
    const char xrmIncludedFileText[] =
	    "wish.included: include-value\n"
	    "# include nested.txt\n";
    const char xrmNestedIncludedFileText[] =
	    "wish.nested: nested-value\n"
	    "wish.geometry: nested-geometry\n";
    const char xrmFilePath[] = "x11wasm-xrm-input.txt";
    const char xrmIncludeDir[] = "x11wasm-xrm-include";
    const char xrmIncludeFilePath[] = "x11wasm-xrm-include/included.txt";
    const char xrmNestedIncludeFilePath[] =
	    "x11wasm-xrm-include/nested.txt";
    const char xrmMissingIncludeFilePath[] =
	    "x11wasm-xrm-include/missing.txt";
    const char xrmOutputPath[] = "x11wasm-xrm-output.txt";
    const char xrmMissingPath[] = "x11wasm-xrm-missing.txt";
    XrmDatabase database = NULL;
    XrmDatabase precedenceDatabase = NULL;
    XrmDatabase finalQuestionDatabase = NULL;
    XrmDatabase trailingStarDatabase = NULL;
    XrmDatabase terminalDotDatabase = NULL;
    XrmDatabase dotStarDatabase = NULL;
    XrmDatabase separatorDatabase = NULL;
    XrmDatabase enumeratePrefixDatabase = NULL;
    XrmDatabase enumerateQuestionDatabase = NULL;
    XrmDatabase enumerateBacktrackDatabase = NULL;
    XrmDatabase emptyDatabase = NULL;
    XrmDatabase localeDatabase = NULL;
    XrmDatabase alternateLocaleDatabase = NULL;
    XrmDatabase restoredLocaleDatabase = NULL;
    XrmDatabase putDatabase = NULL;
    XrmDatabase mergeDatabase = NULL;
    XrmDatabase fileDatabase = NULL;
    XrmDatabase outputDatabase = NULL;
    XrmDatabase roundTripDatabase = NULL;
    XrmDatabase parseDatabase = NULL;
    XrmDatabase dottedNameDatabase = NULL;
    XrmValue binaryValue;
    XrmValue readValue;
    char *permanentAllocation = NULL;
    XrmBinding qBindings[8];
    XrmQuark qQuarks[8];
    XrmName qNames[8];
    XrmClass qClasses[8];
    XrmName emptyNames[1];
    XrmClass emptyClasses[1];
    XrmHashTable searchList[8];
    XrmHashTable shortSearchList[1];
    XrmHashTable emptySearchList[2];
    XrmRepresentation qType = NULLQUARK;
    char *resourceType = NULL;
    char *savedLocaleName = NULL;
    char *alternateLocaleName = NULL;
    char *restoredLocaleName = NULL;
    const char *localeResult = NULL;
    const char *localeCandidates[] = { "C.UTF-8", "en_US.UTF-8", "C", NULL };
    XrmOptionDescRec parseOptions[] = {
	{ "-rv", ".reverse", XrmoptionNoArg, (XPointer)"on" },
	{ "-title", ".title", XrmoptionSepArg, NULL },
	{ "-geom", ".geometry", XrmoptionStickyArg, NULL },
	{ "-self", ".self", XrmoptionIsArg, NULL },
	{ "-xrm", NULL, XrmoptionResArg, NULL },
	{ "-skip", NULL, XrmoptionSkipArg, NULL },
	{ "-skipline", NULL, XrmoptionSkipLine, NULL },
	{ "-skipn", NULL, XrmoptionSkipNArgs, (XPointer)2 }
    };
    char *parseArgv[] = {
	"wish", "-rv", "-tit", "Window Title", "-geom120x40+1+2",
	"-selfValue", "-xrm", "wish.extra: extra-value",
	"-skip", "skip-value", "-skipn", "n1", "n2", "left",
	"-skipline", "tail1", "tail2", NULL
    };
    char *dottedNameArgv[] = {
	"app.name", "-title", "Dotted Title", NULL
    };
    BrowserTestXrmEnumerateState enumAllState = { 0 };
    BrowserTestXrmEnumerateState enumPrefixState = { 0 };
    BrowserTestXrmEnumerateState enumOneLevelState = { 0 };
    BrowserTestXrmEnumerateState enumStopState = { 0 };
    BrowserTestXrmEnumerateState enumExactPrefixAllState = { 0 };
    BrowserTestXrmEnumerateState enumExactPrefixOneState = { 0 };
    BrowserTestXrmEnumerateState enumQuestionState = { 0 };
    BrowserTestXrmEnumerateState enumBacktrackState = { 0 };
    int localeIndex = 0;
    int parseArgc = 17;
    int dottedNameArgc = 3;
    int result = 0;

    emptyNames[0] = NULLQUARK;
    emptyClasses[0] = NULLQUARK;
    (void)remove(xrmFilePath);
    (void)remove(xrmNestedIncludeFilePath);
    (void)remove(xrmIncludeFilePath);
    (void)remove(xrmMissingIncludeFilePath);
    (void)remove(xrmIncludeDir);
    (void)remove(xrmOutputPath);
    (void)remove(xrmMissingPath);
    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    XrmSetDatabase(display, NULL);
    if (XrmGetDatabase(display) != NULL) {
	goto cleanup;
    }
    database = XrmGetStringDatabase(resourceText);
    if (database == NULL) {
	goto cleanup;
    }
    XrmSetDatabase(display, database);
    if ((XrmGetDatabase(display) != database)
	    || !BrowserTestXrmResourceEquals(XrmGetDatabase(display),
		    "wish.geometry", "Wish.Geometry", "last-geometry")) {
	goto cleanup;
    }
    XrmSetDatabase(display, NULL);
    if (XrmGetDatabase(display) != NULL) {
	goto cleanup;
    }
    if (!BrowserTestXrmResourceEquals(database, "wish.geometry",
	    "Wish.Geometry", "last-geometry")
	    || !BrowserTestXrmResourceEquals(database, "wish.main.foreground",
		    "Wish.Main.Foreground", "wildcard-foreground")
	    || !BrowserTestXrmResourceEquals(database, "other.background",
		    "Other.Background", "class-background")
	    || !BrowserTestXrmResourceEquals(database, "wish.empty",
		    "Wish.Empty", "")) {
	goto cleanup;
    }
    if (XrmGetResource(database, "wish.missing", "Wish.Missing",
	    NULL, NULL) != False) {
	goto cleanup;
    }
    if (XrmGetResource(database, "# ignored", "# Ignored", NULL, NULL)
	    != False) {
	goto cleanup;
    }
    precedenceDatabase = XrmGetStringDatabase(
	    "*main.foreground: elided-foreground\n"
	    "wish*foreground: component-foreground\n"
	    "wish*color: name-color\n"
	    "wish*Color: class-color\n"
	    "wish*?.accent: question-accent\n");
    if ((precedenceDatabase == NULL)
	    || !BrowserTestXrmResourceEquals(precedenceDatabase,
		    "wish.main.foreground", "Wish.Main.Foreground",
		    "component-foreground")
	    || !BrowserTestXrmResourceEquals(precedenceDatabase,
		    "wish.main.color", "Wish.Main.Color", "name-color")
	    || !BrowserTestXrmResourceEquals(precedenceDatabase,
		    "wish.main.panel.accent", "Wish.Main.Panel.Accent",
		    "question-accent")) {
	goto cleanup;
    }
    finalQuestionDatabase = XrmGetStringDatabase(
	    "wish.?: literal-question\n"
	    "wish.?.accent: question-accent\n");
    if ((finalQuestionDatabase == NULL)
	    || (XrmGetResource(finalQuestionDatabase, "wish.main",
		    "Wish.Main", NULL, NULL) != False)
	    || !BrowserTestXrmResourceEquals(finalQuestionDatabase,
		    "wish.?", "Wish.Question", "literal-question")
	    || !BrowserTestXrmResourceEquals(finalQuestionDatabase,
		    "wish.main.accent", "Wish.Main.Accent", "question-accent")) {
	goto cleanup;
    }
    trailingStarDatabase = XrmGetStringDatabase(
	    "wish*: trailing-star\n"
	    "wish*foreground: trailing-loose-foreground\n");
    if ((trailingStarDatabase == NULL)
	    || (XrmGetResource(trailingStarDatabase, "wish", "Wish",
		    NULL, NULL) != False)
	    || !BrowserTestXrmResourceEquals(trailingStarDatabase,
		    "wish*", "WishStar", "trailing-star")
	    || !BrowserTestXrmResourceEquals(trailingStarDatabase,
		    "wish.", "Wish.", "trailing-star")
	    || !BrowserTestXrmResourceEquals(trailingStarDatabase,
		    "wish.main*", "Wish.MainStar", "trailing-star")
	    || (XrmGetResource(trailingStarDatabase, "wish.main",
		    "Wish.Main", NULL, NULL) != False)
	    || !BrowserTestXrmResourceEquals(trailingStarDatabase,
		    "wish.main.foreground", "Wish.Main.Foreground",
		    "trailing-loose-foreground")) {
	goto cleanup;
    }
    terminalDotDatabase = XrmGetStringDatabase("wish.: terminal-dot\n");
    if ((terminalDotDatabase == NULL)
	    || (XrmGetResource(terminalDotDatabase, "wish", "Wish",
		    NULL, NULL) != False)
	    || !BrowserTestXrmResourceEquals(terminalDotDatabase,
		    "wish*", "WishStar", "terminal-dot")
	    || !BrowserTestXrmResourceEquals(terminalDotDatabase,
		    "wish.", "Wish.", "terminal-dot")
	    || (XrmGetResource(terminalDotDatabase, "wish.main*",
		    "Wish.MainStar", NULL, NULL) != False)) {
	goto cleanup;
    }
    dotStarDatabase = XrmGetStringDatabase("wish.*: dot-star\n");
    if ((dotStarDatabase == NULL)
	    || (XrmGetResource(dotStarDatabase, "wish", "Wish",
		    NULL, NULL) != False)
	    || !BrowserTestXrmResourceEquals(dotStarDatabase,
		    "wish*", "WishStar", "dot-star")
	    || !BrowserTestXrmResourceEquals(dotStarDatabase,
		    "wish.*", "Wish.Star", "dot-star")
	    || !BrowserTestXrmResourceEquals(dotStarDatabase,
		    "wish.main*", "Wish.MainStar", "dot-star")
	    || (XrmGetResource(dotStarDatabase, "wish.main",
		    "Wish.Main", NULL, NULL) != False)) {
	goto cleanup;
    }
    separatorDatabase = XrmGetStringDatabase(
	    "wish..geometry: collapsed-dots\n"
	    "wish.geometry: exact-dot\n"
	    "wish**foreground: loose-star\n"
	    "wish.*foreground: collapsed-star\n");
    if ((separatorDatabase == NULL)
	    || !BrowserTestXrmResourceEquals(separatorDatabase,
		    "wish.geometry", "Wish.Geometry", "exact-dot")
	    || !BrowserTestXrmResourceEquals(separatorDatabase,
		    "wish.main.foreground", "Wish.Main.Foreground",
		    "collapsed-star")) {
	goto cleanup;
    }
    permanentAllocation = Xpermalloc(4);
    if (permanentAllocation == NULL) {
	goto cleanup;
    }
    permanentAllocation[0] = 'x';
    permanentAllocation[1] = 'r';
    permanentAllocation[2] = 'm';
    permanentAllocation[3] = '\0';
    if (strcmp(permanentAllocation, "xrm") != 0) {
	goto cleanup;
    }
    XFree(permanentAllocation);
    permanentAllocation = NULL;
    emptyDatabase = XrmGetStringDatabase("");
    if ((emptyDatabase == NULL)
	    || (XrmGetResource(emptyDatabase, "wish.geometry",
		    "Wish.Geometry", NULL, NULL) != False)
	    || (XrmGetStringDatabase(NULL) != NULL)) {
	goto cleanup;
    }
    localeResult = setlocale(LC_CTYPE, NULL);
    savedLocaleName = BrowserDupString(
	    (localeResult != NULL) ? localeResult : "C");
    localeDatabase = XrmGetStringDatabase("wish.locale: current\n");
    if ((localeDatabase == NULL)
	    || (XrmLocaleOfDatabase(localeDatabase) == NULL)
	    || (strcmp(XrmLocaleOfDatabase(localeDatabase),
		    savedLocaleName) != 0)) {
	goto cleanup;
    }
    for (localeIndex = 0; localeCandidates[localeIndex] != NULL;
	    localeIndex++) {
	if (strcmp(localeCandidates[localeIndex], savedLocaleName) == 0) {
	    continue;
	}
	localeResult = setlocale(LC_CTYPE, localeCandidates[localeIndex]);
	if ((localeResult != NULL)
		&& (strcmp(localeResult, savedLocaleName) != 0)) {
	    alternateLocaleName = BrowserDupString(localeResult);
	    break;
	}
    }
    if (alternateLocaleName != NULL) {
	alternateLocaleDatabase =
		XrmGetStringDatabase("wish.locale: alternate\n");
	if ((alternateLocaleDatabase == NULL)
		|| (XrmLocaleOfDatabase(alternateLocaleDatabase) == NULL)
		|| (strcmp(XrmLocaleOfDatabase(alternateLocaleDatabase),
			alternateLocaleName) != 0)) {
	    goto cleanup;
	}
	localeResult = setlocale(LC_CTYPE, savedLocaleName);
	if (localeResult == NULL) {
	    goto cleanup;
	}
	restoredLocaleName = BrowserDupString(localeResult);
	if ((strcmp(XrmLocaleOfDatabase(alternateLocaleDatabase),
		alternateLocaleName) != 0)) {
	    goto cleanup;
	}
	restoredLocaleDatabase =
		XrmGetStringDatabase("wish.locale: restored\n");
	if ((restoredLocaleDatabase == NULL)
		|| (XrmLocaleOfDatabase(restoredLocaleDatabase) == NULL)
		|| (strcmp(XrmLocaleOfDatabase(restoredLocaleDatabase),
			restoredLocaleName) != 0)) {
	    goto cleanup;
	}
    } else if (setlocale(LC_CTYPE, savedLocaleName) == NULL) {
	goto cleanup;
    }
    XrmStringToQuarkList("wish.main.foreground", qNames);
    XrmStringToQuarkList("Wish.Main.Foreground", qClasses);
    readValue.size = 0U;
    readValue.addr = NULL;
    qType = NULLQUARK;
    if ((qNames[0] != XrmStringToName("wish"))
	    || (qNames[1] != XrmStringToName("main"))
	    || (qNames[2] != XrmStringToName("foreground"))
	    || (qNames[3] != NULLQUARK)
	    || !XrmQGetResource(database, qNames, qClasses, &qType,
		    &readValue)
	    || (qType != XrmStringToRepresentation("String"))
	    || (readValue.addr == NULL)
	    || (strcmp((const char *)readValue.addr,
		    "wildcard-foreground") != 0)) {
	goto cleanup;
    }
    XrmStringToQuarkList("", qNames);
    if ((qNames[0] != XrmStringToName(""))
	    || (qNames[1] != NULLQUARK)) {
	goto cleanup;
    }
    XrmStringToQuarkList("wish*", qNames);
    if ((qNames[0] != XrmStringToName("wish"))
	    || (qNames[1] != XrmStringToName(""))
	    || (qNames[2] != NULLQUARK)) {
	goto cleanup;
    }
    XrmStringToNameList("wish.main", qNames);
    XrmStringToClassList("Wish.Main", qClasses);
    readValue.size = 0U;
    readValue.addr = NULL;
    qType = NULLQUARK;
    if (!XrmQGetSearchList(database, qNames, qClasses, searchList,
	    (int)(sizeof(searchList) / sizeof(searchList[0])))
	    || (searchList[0] == NULL)
	    || (XrmQGetSearchList(database, qNames, qClasses,
		    shortSearchList, 1) != False)
	    || !XrmQGetSearchList(NULL, qNames, qClasses, emptySearchList,
		    (int)(sizeof(emptySearchList) / sizeof(emptySearchList[0])))
	    || (emptySearchList[0] != NULL)
	    || !XrmQGetSearchResource(searchList,
		    XrmStringToName("foreground"),
		    XrmStringToClass("Foreground"), &qType, &readValue)
	    || (qType != XrmStringToRepresentation("String"))
	    || (readValue.addr == NULL)
	    || (strcmp((const char *)readValue.addr,
		    "wildcard-foreground") != 0)) {
	goto cleanup;
    }
    readValue.size = 0U;
    readValue.addr = NULL;
    qType = NULLQUARK;
    if (!XrmQGetSearchResource(searchList, NULLQUARK,
	    XrmStringToClass("Background"), &qType, &readValue)
	    || (qType != XrmStringToRepresentation("String"))
	    || (readValue.addr == NULL)
	    || (strcmp((const char *)readValue.addr,
		    "class-background") != 0)) {
	goto cleanup;
    }
    readValue.size = 99U;
    readValue.addr = (XPointer)"stale";
    qType = XrmStringToRepresentation("Stale");
    if ((XrmQGetSearchResource(searchList, XrmStringToName("missing"),
	    XrmStringToClass("Missing"), &qType, &readValue) != False)
	    || (qType != NULLQUARK) || (readValue.size != 0U)
	    || (readValue.addr != NULL)) {
	goto cleanup;
    }
    readValue.size = 99U;
    readValue.addr = (XPointer)"stale";
    qType = XrmStringToRepresentation("Stale");
    if ((XrmQGetSearchResource(emptySearchList,
	    XrmStringToName("foreground"), XrmStringToClass("Foreground"),
	    &qType, &readValue) != False)
	    || (qType != NULLQUARK) || (readValue.size != 0U)
	    || (readValue.addr != NULL)) {
	goto cleanup;
    }
    if ((XrmEnumerateDatabase(NULL, emptyNames, emptyClasses,
	    XrmEnumAllLevels, BrowserTestXrmEnumerateProc,
	    (XPointer)&enumAllState) != False)
	    || (XrmEnumerateDatabase(database, emptyNames, emptyClasses,
		    XrmEnumAllLevels, NULL, NULL) != False)) {
	goto cleanup;
    }
    if ((XrmEnumerateDatabase(database, emptyNames, emptyClasses,
	    XrmEnumAllLevels, BrowserTestXrmEnumerateProc,
	    (XPointer)&enumAllState) != False)
	    || (enumAllState.invalid != 0) || (enumAllState.count != 6)
	    || !enumAllState.sawGlobalGeometry
	    || !enumAllState.sawWildcardGeometry
	    || !enumAllState.sawGeometry
	    || !enumAllState.sawForeground
	    || !enumAllState.sawBackground
	    || !enumAllState.sawEmpty) {
	goto cleanup;
    }
    XrmStringToNameList("wish", qNames);
    XrmStringToClassList("Wish", qClasses);
    if ((XrmEnumerateDatabase(database, qNames, qClasses,
	    XrmEnumAllLevels, BrowserTestXrmEnumerateProc,
	    (XPointer)&enumPrefixState) != False)
	    || (enumPrefixState.invalid != 0)
	    || !enumPrefixState.sawWildcardGeometry
	    || !enumPrefixState.sawGeometry
	    || !enumPrefixState.sawForeground
	    || !enumPrefixState.sawEmpty) {
	goto cleanup;
    }
    if ((XrmEnumerateDatabase(database, emptyNames, emptyClasses,
	    XrmEnumOneLevel, BrowserTestXrmEnumerateProc,
	    (XPointer)&enumOneLevelState) != False)
	    || (enumOneLevelState.invalid != 0)
	    || !enumOneLevelState.sawGlobalGeometry
	    || !enumOneLevelState.sawBackground
	    || enumOneLevelState.sawGeometry
	    || enumOneLevelState.sawForeground
	    || enumOneLevelState.sawEmpty) {
	goto cleanup;
    }
    enumStopState.stopOnGeometry = 1;
    if ((XrmEnumerateDatabase(database, emptyNames, emptyClasses,
	    XrmEnumAllLevels, BrowserTestXrmEnumerateProc,
	    (XPointer)&enumStopState) != True)
	    || !enumStopState.stopped || !enumStopState.sawGeometry
	    || (enumStopState.invalid != 0)) {
	goto cleanup;
    }
    enumeratePrefixDatabase = XrmGetStringDatabase(
	    "wish: prefix-root\n"
	    "wish.geometry: one-level\n");
    XrmStringToNameList("wish", qNames);
    XrmStringToClassList("Wish", qClasses);
    if ((enumeratePrefixDatabase == NULL)
	    || (XrmEnumerateDatabase(enumeratePrefixDatabase, qNames, qClasses,
		    XrmEnumAllLevels, BrowserTestXrmEnumerateProc,
		    (XPointer)&enumExactPrefixAllState) != False)
	    || (enumExactPrefixAllState.invalid != 0)
	    || (enumExactPrefixAllState.count != 1)
	    || enumExactPrefixAllState.sawPrefixRoot
	    || !enumExactPrefixAllState.sawOneLevel
	    || (XrmEnumerateDatabase(enumeratePrefixDatabase, qNames, qClasses,
		    XrmEnumOneLevel, BrowserTestXrmEnumerateProc,
		    (XPointer)&enumExactPrefixOneState) != False)
	    || (enumExactPrefixOneState.invalid != 0)
	    || (enumExactPrefixOneState.count != 1)
	    || enumExactPrefixOneState.sawPrefixRoot
	    || !enumExactPrefixOneState.sawOneLevel) {
	goto cleanup;
    }
    enumerateQuestionDatabase = XrmGetStringDatabase(
	    "wish.?.accent: question-accent\n");
    XrmStringToNameList("wish.main", qNames);
    XrmStringToClassList("Wish.Main", qClasses);
    if ((enumerateQuestionDatabase == NULL)
	    || (XrmEnumerateDatabase(enumerateQuestionDatabase, qNames,
		    qClasses, XrmEnumOneLevel, BrowserTestXrmEnumerateProc,
		    (XPointer)&enumQuestionState) != False)
	    || (enumQuestionState.invalid != 0)
	    || (enumQuestionState.count != 1)
	    || !enumQuestionState.sawQuestionAccent) {
	goto cleanup;
    }
    enumerateBacktrackDatabase = XrmGetStringDatabase("*a.b: loose-backtrack\n");
    XrmStringToNameList("a.a", qNames);
    XrmStringToClassList("A.A", qClasses);
    if ((enumerateBacktrackDatabase == NULL)
	    || (XrmEnumerateDatabase(enumerateBacktrackDatabase, qNames,
		    qClasses, XrmEnumOneLevel, BrowserTestXrmEnumerateProc,
		    (XPointer)&enumBacktrackState) != False)
	    || (enumBacktrackState.invalid != 0)
	    || (enumBacktrackState.count != 1)
	    || !enumBacktrackState.sawLooseBacktrack) {
	goto cleanup;
    }
    XrmPutStringResource(&putDatabase, "wish.geometry", "put-geometry");
    XrmPutStringResource(&putDatabase, "wish.geometry",
	    "put-geometry-override");
    XrmPutLineResource(&putDatabase, "wish..geometry: put-collapsed-dots");
    XrmPutLineResource(&putDatabase, "wish.geometry: put-dot-override");
    XrmPutLineResource(&putDatabase, "wish.*foreground: put-star");
    XrmPutLineResource(&putDatabase, "wish**foreground: put-star-override");
    XrmPutLineResource(&putDatabase, "wish*foreground: put-foreground");
    XrmPutLineResource(&putDatabase, "! ignored");
    XrmPutLineResource(&putDatabase, "wish.empty:");
    XrmPutLineResource(&putDatabase, "wish.unknownEscape: put\\qslash");
    XrmPutLineResource(&putDatabase, "wish.octalShort: put\\1value");
    XrmPutLineResource(&putDatabase, "wish.octalFull: put\\123value");
    XrmPutLineResource(&putDatabase, "wish.embeddedSpace: put\\ value");
    XrmPutLineResource(&putDatabase, "wish.trailing: put-value   ");
    binaryValue.addr = (XPointer)binaryData;
    binaryValue.size = (unsigned int)sizeof(binaryData);
    XrmPutResource(&putDatabase, "wish.binary", "Binary", &binaryValue);
    if (!BrowserTestXrmResourceEquals(putDatabase, "wish.geometry",
	    "Wish.Geometry", "put-dot-override")
	    || !BrowserTestXrmResourceEquals(putDatabase,
		    "wish.main.foreground", "Wish.Main.Foreground",
		    "put-foreground")
	    || !BrowserTestXrmResourceEquals(putDatabase, "wish.empty",
		    "Wish.Empty", "")
	    || !BrowserTestXrmResourceEquals(putDatabase,
		    "wish.unknownEscape", "Wish.UnknownEscape", "putqslash")
	    || !BrowserTestXrmResourceEquals(putDatabase,
		    "wish.octalShort", "Wish.OctalShort", "put1value")
	    || !BrowserTestXrmResourceEquals(putDatabase,
		    "wish.octalFull", "Wish.OctalFull", "putSvalue")
	    || !BrowserTestXrmResourceEquals(putDatabase,
		    "wish.embeddedSpace", "Wish.EmbeddedSpace", "put value")
	    || !BrowserTestXrmResourceEquals(putDatabase, "wish.trailing",
		    "Wish.Trailing", "put-value   ")) {
	goto cleanup;
    }
    readValue.size = 0U;
    readValue.addr = NULL;
    if (!XrmGetResource(putDatabase, "wish.binary", "Wish.Binary",
	    &resourceType, &readValue)
	    || (resourceType == NULL) || (strcmp(resourceType, "Binary") != 0)
	    || (readValue.size != sizeof(binaryData))
	    || (readValue.addr == NULL)
	    || (memcmp(readValue.addr, binaryData, sizeof(binaryData)) != 0)) {
	goto cleanup;
    }
    XrmStringToBindingQuarkList("wish*palette.background", qBindings,
	    qQuarks);
    if ((qBindings[0] != XrmBindTightly)
	    || (qBindings[1] != XrmBindLoosely)
	    || (qBindings[2] != XrmBindTightly)
	    || (qQuarks[0] != XrmStringToQuark("wish"))
	    || (qQuarks[1] != XrmStringToQuark("palette"))
	    || (qQuarks[2] != XrmStringToQuark("background"))
	    || (qQuarks[3] != NULLQUARK)) {
	goto cleanup;
    }
    XrmQPutStringResource(&putDatabase, qBindings, qQuarks,
	    "q-background");
    if (!BrowserTestXrmResourceEquals(putDatabase,
	    "wish.main.palette.background", "Wish.Main.Palette.Background",
	    "q-background")) {
	goto cleanup;
    }
    qBindings[0] = XrmBindTightly;
    qBindings[1] = XrmBindTightly;
    qQuarks[0] = XrmStringToName("wish.main");
    qQuarks[1] = XrmStringToName("literal");
    qQuarks[2] = NULLQUARK;
    XrmQPutStringResource(&putDatabase, qBindings, qQuarks,
	    "literal-dot-component");
    qNames[0] = XrmStringToName("wish.main");
    qNames[1] = XrmStringToName("literal");
    qNames[2] = NULLQUARK;
    qClasses[0] = XrmStringToClass("Wish.Main");
    qClasses[1] = XrmStringToClass("Literal");
    qClasses[2] = NULLQUARK;
    readValue.size = 0U;
    readValue.addr = NULL;
    qType = NULLQUARK;
    if (!XrmQGetResource(putDatabase, qNames, qClasses, &qType, &readValue)
	    || (qType != XrmStringToRepresentation("String"))
	    || (readValue.addr == NULL)
	    || (strcmp((const char *)readValue.addr,
		    "literal-dot-component") != 0)
	    || (XrmGetResource(putDatabase, "wish.main.literal",
		    "Wish.Main.Literal", NULL, NULL) != False)) {
	goto cleanup;
    }
    qNames[0] = XrmStringToName("wish.main");
    qNames[1] = NULLQUARK;
    qClasses[0] = XrmStringToClass("Wish.Main");
    qClasses[1] = NULLQUARK;
    readValue.size = 0U;
    readValue.addr = NULL;
    qType = NULLQUARK;
    if (!XrmQGetSearchList(putDatabase, qNames, qClasses, searchList,
	    (int)(sizeof(searchList) / sizeof(searchList[0])))
	    || !XrmQGetSearchResource(searchList, XrmStringToName("literal"),
		    XrmStringToClass("Literal"), &qType, &readValue)
	    || (qType != XrmStringToRepresentation("String"))
	    || (readValue.addr == NULL)
	    || (strcmp((const char *)readValue.addr,
		    "literal-dot-component") != 0)) {
	goto cleanup;
    }
    XrmStringToBindingQuarkList("wish..panel.*accent", qBindings,
	    qQuarks);
    if ((qBindings[0] != XrmBindTightly)
	    || (qBindings[1] != XrmBindTightly)
	    || (qBindings[2] != XrmBindLoosely)
	    || (qQuarks[0] != XrmStringToQuark("wish"))
	    || (qQuarks[1] != XrmStringToQuark("panel"))
	    || (qQuarks[2] != XrmStringToQuark("accent"))
	    || (qQuarks[3] != NULLQUARK)) {
	goto cleanup;
    }
    XrmStringToBindingQuarkList("", qBindings, qQuarks);
    if ((qBindings[0] != XrmBindTightly)
	    || (qQuarks[0] != XrmStringToQuark(""))
	    || (qQuarks[1] != NULLQUARK)) {
	goto cleanup;
    }
    XrmStringToBindingQuarkList("*", qBindings, qQuarks);
    if ((qBindings[0] != XrmBindLoosely)
	    || (qQuarks[0] != XrmStringToQuark(""))
	    || (qQuarks[1] != NULLQUARK)) {
	goto cleanup;
    }
    XrmStringToBindingQuarkList("wish*", qBindings, qQuarks);
    if ((qBindings[0] != XrmBindTightly)
	    || (qBindings[1] != XrmBindLoosely)
	    || (qQuarks[0] != XrmStringToQuark("wish"))
	    || (qQuarks[1] != XrmStringToQuark(""))
	    || (qQuarks[2] != NULLQUARK)) {
	goto cleanup;
    }
    XrmStringToBindingQuarkList("wish.", qBindings, qQuarks);
    if ((qBindings[0] != XrmBindTightly)
	    || (qBindings[1] != XrmBindTightly)
	    || (qQuarks[0] != XrmStringToQuark("wish"))
	    || (qQuarks[1] != XrmStringToQuark(""))
	    || (qQuarks[2] != NULLQUARK)) {
	goto cleanup;
    }
    XrmStringToBindingQuarkList("wish.*", qBindings, qQuarks);
    if ((qBindings[0] != XrmBindTightly)
	    || (qBindings[1] != XrmBindLoosely)
	    || (qQuarks[0] != XrmStringToQuark("wish"))
	    || (qQuarks[1] != XrmStringToQuark(""))
	    || (qQuarks[2] != NULLQUARK)) {
	goto cleanup;
    }
    XrmStringToBindingQuarkList("wish*qbinary", qBindings, qQuarks);
    XrmQPutResource(&putDatabase, qBindings, qQuarks,
	    XrmStringToRepresentation("QBinary"), &binaryValue);
    XrmStringToNameList("wish.main.qbinary", qNames);
    XrmStringToClassList("Wish.Main.QBinary", qClasses);
    readValue.size = 0U;
    readValue.addr = NULL;
    qType = NULLQUARK;
    if (!XrmQGetResource(putDatabase, qNames, qClasses, &qType,
	    &readValue)
	    || (qType != XrmStringToRepresentation("QBinary"))
	    || (readValue.size != sizeof(binaryData))
	    || (readValue.addr == NULL)
	    || (memcmp(readValue.addr, binaryData, sizeof(binaryData)) != 0)) {
	goto cleanup;
    }
    XrmParseCommand(&parseDatabase, parseOptions,
	    (int)(sizeof(parseOptions) / sizeof(parseOptions[0])), "wish",
	    &parseArgc, parseArgv);
    if ((parseArgc != 10)
	    || (strcmp(parseArgv[0], "wish") != 0)
	    || (strcmp(parseArgv[1], "-skip") != 0)
	    || (strcmp(parseArgv[2], "skip-value") != 0)
	    || (strcmp(parseArgv[3], "-skipn") != 0)
	    || (strcmp(parseArgv[4], "n1") != 0)
	    || (strcmp(parseArgv[5], "n2") != 0)
	    || (strcmp(parseArgv[6], "left") != 0)
	    || (strcmp(parseArgv[7], "-skipline") != 0)
	    || (strcmp(parseArgv[8], "tail1") != 0)
	    || (strcmp(parseArgv[9], "tail2") != 0)
	    || (parseArgv[10] != NULL)
	    || !BrowserTestXrmResourceEquals(parseDatabase, "wish.reverse",
		    "Wish.Reverse", "on")
	    || !BrowserTestXrmResourceEquals(parseDatabase, "wish.title",
		    "Wish.Title", "Window Title")
	    || !BrowserTestXrmResourceEquals(parseDatabase, "wish.geometry",
		    "Wish.Geometry", "120x40+1+2")
	    || !BrowserTestXrmResourceEquals(parseDatabase, "wish.self",
		    "Wish.Self", "-selfValue")
	    || !BrowserTestXrmResourceEquals(parseDatabase, "wish.extra",
		    "Wish.Extra", "extra-value")) {
	goto cleanup;
    }
    XrmParseCommand(&dottedNameDatabase, parseOptions,
	    (int)(sizeof(parseOptions) / sizeof(parseOptions[0])), "app.name",
	    &dottedNameArgc, dottedNameArgv);
    qNames[0] = XrmStringToName("app.name");
    qNames[1] = XrmStringToName("title");
    qNames[2] = NULLQUARK;
    qClasses[0] = XrmStringToClass("App.Name");
    qClasses[1] = XrmStringToClass("Title");
    qClasses[2] = NULLQUARK;
    readValue.size = 0U;
    readValue.addr = NULL;
    qType = NULLQUARK;
    if ((dottedNameArgc != 1)
	    || (strcmp(dottedNameArgv[0], "app.name") != 0)
	    || !XrmQGetResource(dottedNameDatabase, qNames, qClasses, &qType,
		    &readValue)
	    || (qType != XrmStringToRepresentation("String"))
	    || (readValue.addr == NULL)
	    || (strcmp((const char *)readValue.addr, "Dotted Title") != 0)
	    || (XrmGetResource(dottedNameDatabase, "app.name.title",
		    "App.Name.Title", NULL, NULL) != False)) {
	goto cleanup;
    }
    mergeDatabase = XrmGetStringDatabase(
	    "wish.geometry: combine-skipped\n"
	    "wish.background: combine-background\n");
    XrmCombineDatabase(mergeDatabase, &putDatabase, False);
    mergeDatabase = NULL;
    if (!BrowserTestXrmResourceEquals(putDatabase, "wish.geometry",
	    "Wish.Geometry", "put-dot-override")
	    || !BrowserTestXrmResourceEquals(putDatabase, "wish.background",
		    "Wish.Background", "combine-background")) {
	goto cleanup;
    }
    mergeDatabase = XrmGetStringDatabase(
	    "wish.geometry: merge-override\n"
	    "wish.border: merge-border\n");
    XrmMergeDatabases(mergeDatabase, &putDatabase);
    mergeDatabase = NULL;
    if (!BrowserTestXrmResourceEquals(putDatabase, "wish.geometry",
	    "Wish.Geometry", "merge-override")
	    || !BrowserTestXrmResourceEquals(putDatabase, "wish.border",
		    "Wish.Border", "merge-border")) {
	goto cleanup;
    }
    if ((mkdir(xrmIncludeDir, 0777) != 0)
	    || !BrowserTestWriteTextFile(xrmNestedIncludeFilePath,
		    xrmNestedIncludedFileText)
	    || !BrowserTestWriteTextFile(xrmIncludeFilePath,
		    xrmIncludedFileText)
	    || !BrowserTestWriteTextFile(xrmFilePath, xrmFileText)) {
	goto cleanup;
    }
    if (XrmGetFileDatabase(xrmMissingPath) != NULL) {
	goto cleanup;
    }
    fileDatabase = XrmGetFileDatabase(xrmFilePath);
    if ((fileDatabase == NULL)
	    || (XrmLocaleOfDatabase(fileDatabase) == NULL)
	    || (strcmp(XrmLocaleOfDatabase(fileDatabase), "C") != 0)
	    || !BrowserTestXrmResourceEquals(fileDatabase, "wish.geometry",
		    "Wish.Geometry", "file-geometry")
	    || !BrowserTestXrmResourceEquals(fileDatabase, "wish.included",
		    "Wish.Included", "include-value")
	    || !BrowserTestXrmResourceEquals(fileDatabase, "wish.nested",
		    "Wish.Nested", "nested-value")
	    || !BrowserTestXrmResourceEquals(fileDatabase, "wish.file",
		    "Wish.File", "file-value")
	    || !BrowserTestXrmResourceEquals(fileDatabase, "wish.continued",
		    "Wish.Continued", "first second third")
	    || !BrowserTestXrmResourceEquals(fileDatabase,
		    "wish.crlfContinued", "Wish.CrlfContinued", "crlf value")
	    || !BrowserTestXrmResourceEquals(fileDatabase, "wish.escaped",
		    "Wish.Escaped", " leading\\path\nline")
	    || !BrowserTestXrmResourceEquals(fileDatabase,
		    "wish.unknownEscape", "Wish.UnknownEscape", "keepqslash")
	    || !BrowserTestXrmResourceEquals(fileDatabase,
		    "wish.octalShort", "Wish.OctalShort", "a1b")
	    || !BrowserTestXrmResourceEquals(fileDatabase,
		    "wish.octalPair", "Wish.OctalPair", "a12b")
	    || !BrowserTestXrmResourceEquals(fileDatabase,
		    "wish.octalFull", "Wish.OctalFull", "aSb")
	    || !BrowserTestXrmResourceEquals(fileDatabase,
		    "wish.embeddedSpace", "Wish.EmbeddedSpace", "a b")
	    || !BrowserTestXrmResourceEquals(fileDatabase, "wish.trailing",
		    "Wish.Trailing", "value   ")) {
	goto cleanup;
    }
    if (XrmGetResource(fileDatabase, "# file.comment", "# File.Comment",
	    NULL, NULL) != False) {
	goto cleanup;
    }
    if ((XrmCombineFileDatabase(xrmMissingPath, &putDatabase, True) != 0)
	    || (XrmCombineFileDatabase(xrmFilePath, &putDatabase, False)
		    != 1)
	    || !BrowserTestXrmResourceEquals(putDatabase, "wish.geometry",
		    "Wish.Geometry", "merge-override")
	    || !BrowserTestXrmResourceEquals(putDatabase, "wish.included",
		    "Wish.Included", "include-value")
	    || !BrowserTestXrmResourceEquals(putDatabase, "wish.nested",
		    "Wish.Nested", "nested-value")
	    || !BrowserTestXrmResourceEquals(putDatabase, "wish.file",
		    "Wish.File", "file-value")
	    || (XrmCombineFileDatabase(xrmFilePath, &putDatabase, True)
		    != 1)
	    || !BrowserTestXrmResourceEquals(putDatabase, "wish.geometry",
		    "Wish.Geometry", "file-geometry")) {
	goto cleanup;
    }
    XrmPutStringResource(&outputDatabase, "wish.output",
	    " leading\\path\nline");
    XrmPutStringResource(&outputDatabase, "wish.outputTrailing",
	    "tail   ");
    XrmPutResource(&outputDatabase, "wish.outputBinary", "Binary",
	    &binaryValue);
    XrmPutFileDatabase(outputDatabase, xrmOutputPath);
    roundTripDatabase = XrmGetFileDatabase(xrmOutputPath);
    if ((roundTripDatabase == NULL)
	    || !BrowserTestXrmResourceEquals(roundTripDatabase, "wish.output",
		    "Wish.Output", " leading\\path\nline")
	    || !BrowserTestXrmResourceEquals(roundTripDatabase,
		    "wish.outputTrailing", "Wish.OutputTrailing", "tail   ")
	    || (XrmGetResource(roundTripDatabase, "wish.outputBinary",
		    "Wish.OutputBinary", NULL, NULL) != False)) {
	goto cleanup;
    }
    XrmSetDatabase(display, database);
    if ((XCloseDisplay(display) != Success)
	    || (XrmGetDatabase(display) != NULL)) {
	goto cleanup;
    }
    XrmDestroyDatabase(NULL);
    result = 1;

cleanup:
    if (permanentAllocation != NULL) {
	XFree(permanentAllocation);
    }
    if (savedLocaleName != NULL) {
	(void)setlocale(LC_CTYPE, savedLocaleName);
    }
    if (restoredLocaleName != NULL) {
	ckfree(restoredLocaleName);
    }
    if (alternateLocaleName != NULL) {
	ckfree(alternateLocaleName);
    }
    if (savedLocaleName != NULL) {
	ckfree(savedLocaleName);
    }
    XrmSetDatabase(display, NULL);
    if (roundTripDatabase != NULL) {
	XrmDestroyDatabase(roundTripDatabase);
    }
    if (outputDatabase != NULL) {
	XrmDestroyDatabase(outputDatabase);
    }
    if (fileDatabase != NULL) {
	XrmDestroyDatabase(fileDatabase);
    }
    if (parseDatabase != NULL) {
	XrmDestroyDatabase(parseDatabase);
    }
    if (dottedNameDatabase != NULL) {
	XrmDestroyDatabase(dottedNameDatabase);
    }
    if (mergeDatabase != NULL) {
	XrmDestroyDatabase(mergeDatabase);
    }
    if (putDatabase != NULL) {
	XrmDestroyDatabase(putDatabase);
    }
    if (emptyDatabase != NULL) {
	XrmDestroyDatabase(emptyDatabase);
    }
    if (restoredLocaleDatabase != NULL) {
	XrmDestroyDatabase(restoredLocaleDatabase);
    }
    if (alternateLocaleDatabase != NULL) {
	XrmDestroyDatabase(alternateLocaleDatabase);
    }
    if (localeDatabase != NULL) {
	XrmDestroyDatabase(localeDatabase);
    }
    if (enumerateBacktrackDatabase != NULL) {
	XrmDestroyDatabase(enumerateBacktrackDatabase);
    }
    if (enumerateQuestionDatabase != NULL) {
	XrmDestroyDatabase(enumerateQuestionDatabase);
    }
    if (enumeratePrefixDatabase != NULL) {
	XrmDestroyDatabase(enumeratePrefixDatabase);
    }
    if (finalQuestionDatabase != NULL) {
	XrmDestroyDatabase(finalQuestionDatabase);
    }
    if (dotStarDatabase != NULL) {
	XrmDestroyDatabase(dotStarDatabase);
    }
    if (separatorDatabase != NULL) {
	XrmDestroyDatabase(separatorDatabase);
    }
    if (terminalDotDatabase != NULL) {
	XrmDestroyDatabase(terminalDotDatabase);
    }
    if (trailingStarDatabase != NULL) {
	XrmDestroyDatabase(trailingStarDatabase);
    }
    if (precedenceDatabase != NULL) {
	XrmDestroyDatabase(precedenceDatabase);
    }
    if (database != NULL) {
	XrmDestroyDatabase(database);
    }
    (void)remove(xrmFilePath);
    (void)remove(xrmNestedIncludeFilePath);
    (void)remove(xrmIncludeFilePath);
    (void)remove(xrmMissingIncludeFilePath);
    (void)remove(xrmIncludeDir);
    (void)remove(xrmOutputPath);
    (void)remove(xrmMissingPath);
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestResourceManagerApis(void)
{
    Display *display;
    const char resourceText[] =
	    "! ignored comment\n"
	    "*geometry: global-geometry\n"
	    "wish*geometry: wildcard-geometry\n"
	    "wish.geometry: exact-geometry\n"
	    "wish.background: black\n"
	    "wish.main.foreground: multilevel-foreground\n"
	    "*foreground: white\n"
	    "standalone: bare-value\n"
	    "wish.continued: root\\\n"
	    " default\n"
	    "wish.empty:\n";
    const char replacementText[] =
	    "wish.geometry: first\n"
	    "wish.geometry: second\n";
    const char databaseDefaultText[] =
	    "wish.geometry: database-geometry\n"
	    "wish.main.foreground: database-multilevel-foreground\n"
	    "*foreground: database-foreground\n";
    const char screenResourceText[] = "screen.option: screen-value\n";
    Atom screenResourcesAtom;
    XrmDatabase defaultDatabase;
    XrmDatabase manualDefaultDatabase = NULL;
    char *screenResourceString = NULL;
    char *defaultValue;

    BrowserInitDisplay();
    if (!BrowserTestXrmDatabaseApis()) {
	return 0;
    }
    /* Keep the server alive across the reader's close and reopen. */
    Display *owner = XOpenDisplay(NULL);
    if (!owner) return 0;
    display = owner;
    screenResourcesAtom = XInternAtom(display, "SCREEN_RESOURCES", False);
    (void)XDeleteProperty(display, x11wasm_browserDisplay.rootWindow,
	    XA_RESOURCE_MANAGER);
    (void)XDeleteProperty(display, x11wasm_browserDisplay.rootWindow,
	    screenResourcesAtom);
    if ((XResourceManagerString(display) != NULL)
	    || (XScreenResourceString(DefaultScreenOfDisplay(display)) != NULL)
	    || (XGetDefault(display, "wish", "geometry") != NULL)) {
	return 0;
    }

    if (XChangeProperty(display, x11wasm_browserDisplay.rootWindow,
	    XA_RESOURCE_MANAGER, XA_STRING, 8, PropModeReplace,
	    (const unsigned char *)resourceText,
	    (int)strlen(resourceText)) != Success) {
	return 0;
    }
    display = XOpenDisplay(NULL);
    if (display == NULL) {
	return 0;
    }
    defaultValue = XGetDefault(display, "wish", "geometry");
    if ((defaultValue == NULL)
	    || (strcmp(defaultValue, "exact-geometry") != 0)) {
	return 0;
    }
    defaultValue = XGetDefault(display, "/usr/bin/wish", "geometry");
    if ((defaultValue == NULL)
	    || (strcmp(defaultValue, "exact-geometry") != 0)) {
	return 0;
    }
    defaultValue = XGetDefault(display, "wish", "background");
    if ((defaultValue == NULL) || (strcmp(defaultValue, "black") != 0)) {
	return 0;
    }
    defaultValue = XGetDefault(display, "other", "foreground");
    if ((defaultValue == NULL) || (strcmp(defaultValue, "white") != 0)) {
	return 0;
    }
    if (XGetDefault(display, "other", "standalone") != NULL) {
	return 0;
    }
    defaultValue = XGetDefault(display, "wish", "empty");
    if ((defaultValue == NULL) || (strcmp(defaultValue, "") != 0)) {
	return 0;
    }
    defaultValue = XGetDefault(display, "wish", "continued");
    if ((defaultValue == NULL) || (strcmp(defaultValue, "root default") != 0)) {
	return 0;
    }
    if ((XGetDefault(display, "other", "background") != NULL)
	    || (XGetDefault(display, "wish", "main.foreground") != NULL)
	    || (XGetDefault(display, "wish", "main*foreground") != NULL)
	    || (XGetDefault(display, NULL, NULL) != NULL)) {
	return 0;
    }
    if (XChangeProperty(display, x11wasm_browserDisplay.rootWindow,
	    screenResourcesAtom, XA_STRING, 8, PropModeReplace,
	    (const unsigned char *)screenResourceText,
	    (int)strlen(screenResourceText)) != Success) {
	return 0;
    }
    screenResourceString = XScreenResourceString(DefaultScreenOfDisplay(display));
    if ((screenResourceString == NULL)
	    || (strcmp(screenResourceString, screenResourceText) != 0)) {
	return 0;
    }
    XFree(screenResourceString);
    screenResourceString = NULL;

    defaultDatabase = XrmGetDatabase(display);
    XrmSetDatabase(display, NULL);
    if (defaultDatabase != NULL) {
	XrmDestroyDatabase(defaultDatabase);
    }
    manualDefaultDatabase = XrmGetStringDatabase(databaseDefaultText);
    if (manualDefaultDatabase == NULL) {
	return 0;
    }
    XrmSetDatabase(display, manualDefaultDatabase);
    defaultValue = XGetDefault(display, "wish", "geometry");
    if ((defaultValue == NULL)
	    || (strcmp(defaultValue, "database-geometry") != 0)) {
	return 0;
    }
    defaultValue = XGetDefault(display, "other", "foreground");
    if ((defaultValue == NULL)
	    || (strcmp(defaultValue, "database-foreground") != 0)) {
	return 0;
    }
    if (XGetDefault(display, "wish", "main.foreground") != NULL) {
	return 0;
    }
    XrmSetDatabase(display, NULL);
    XrmDestroyDatabase(manualDefaultDatabase);
    manualDefaultDatabase = NULL;

    if (XChangeProperty(display, x11wasm_browserDisplay.rootWindow,
	    XA_RESOURCE_MANAGER, XA_STRING, 8, PropModeReplace,
	    (const unsigned char *)replacementText,
	    (int)strlen(replacementText)) != Success) {
	return 0;
    }
    XCloseDisplay(display);
    display = XOpenDisplay(NULL);
    if (display == NULL) {
	return 0;
    }
    defaultValue = XGetDefault(display, "wish", "geometry");
    if ((defaultValue == NULL) || (strcmp(defaultValue, "second") != 0)) {
	return 0;
    }

    defaultDatabase = XrmGetDatabase(display);
    XrmSetDatabase(display, NULL);
    if (defaultDatabase != NULL) {
	XrmDestroyDatabase(defaultDatabase);
    }
    XCloseDisplay(display);
    display = owner;
    (void)XDeleteProperty(display, x11wasm_browserDisplay.rootWindow,
	    XA_RESOURCE_MANAGER);
    (void)XDeleteProperty(display, x11wasm_browserDisplay.rootWindow,
	    screenResourcesAtom);
    if ((XResourceManagerString(display) != NULL)
	    || (XScreenResourceString(DefaultScreenOfDisplay(display)) != NULL)
	    || (XGetDefault(display, "wish", "geometry") != NULL)) {
	return 0;
    }
    XCloseDisplay(owner);
    return 1;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestXErrorHandler(void)
{
    XErrorHandler oldHandler;
    Window invalidWindow = (Window)0x7ffffffeUL;
    unsigned long initialSerial;
    int result;
    int getResult;
    int attributesResult;
    int geometryResult;
    int translateSourceResult;
    int translateDestinationResult;
    int warpPointerSizeResult;
    int queryPointerResult;
    int clearAreaExposuresResult;
    int clearAreaSizeResult;
    int invalidSendEventTypeResult;
    int sendEventPropagateResult;
    int sendEventResult;
    Atom invalidInternAtomResult;
    int selectionValidationResultSum;
    int freePixmapResult;
    int putImageResult;
    int copyAreaSourceResult;
    int copyAreaTargetResult;
    int copyAreaSizeResult;
    int copyPlaneSourceResult;
    int copyPlaneTargetResult;
    int copyPlaneSizeResult;
    int copyPlaneZeroPlaneResult;
    int copyPlaneMultiplePlaneResult;
    int copyPlaneOutOfRangePlaneResult;
    int copyAreaDepthMismatchResult;
    int drawGCDepthMismatchResult;
    int copyPlaneGCDepthMismatchResult;
    int putImageGCDepthMismatchResult;
    int drawResultSum;
    int drawValueValidationResultSum;
    int gcResultSum;
    int getGCValuesInvalidResult;
    int freeTemporaryGCResult;
    int cursorResultSum;
    int gcReferenceResultSum;
    int invalidDrawGCResultSum;
    int invalidFreeColormapResult;
    int invalidAllocColorResult;
    int invalidAllocNamedColorResult;
    int invalidAllocColorCellsResult;
    int invalidAllocColorPlanesResult;
    int invalidLookupColorResult;
    int invalidQueryColorResult;
    int invalidQueryColorsResultSum;
    int invalidFreeColorsResult;
    int invalidFreeColorsListResultSum;
    int validRootPixmapResultSum;
    int rootPixmapErrorCount;
    int invalidWindowAttributeResultSum;
    int configureValidationResultSum;
    int reconfigureValidResult;
    int reconfigureInvalidScreenResult;
    int iconifyValidResult;
    int iconifyInvalidScreenResult;
    int withdrawValidResult;
    int withdrawInvalidScreenResult;
    int focusValidationResultSum;
    int grabKeyboardModeResult;
    int grabKeyboardOwnerEventsResult;
    int grabKeyboardWindowResult;
    int grabPointerModeResult;
    int grabPointerOwnerEventsResult;
    int grabPointerEventMaskResult;
    int grabPointerWindowResult;
    int grabPointerConfineResult;
    int grabPointerCursorResult;
    int passiveGrabValidationResultSum;
    int sawCopyPlaneZeroBadValue;
    int sawCopyPlaneMultipleBadValue;
    int sawCopyPlaneOutOfRangeBadValue;
    int sawDrawGCDepthBadMatch;
    int sawCopyPlaneGCDepthBadMatch;
    int sawPutImageGCDepthBadMatch;
    int sawGrabButtonBadValue;
    int sawGrabButtonBadWindow;
    int sawGrabKeyBadValue;
    int sawUngrabKeyBadWindow;
    int sawAllowEventsBadValue;
    int sawChangeActivePointerGrabBadValue;
    int sawChangeActivePointerGrabBadCursor;
    int sawRecolorCursorBadCursor;
    int queryTextExtentsResultSum;
    int sawQueryTextExtentsBadFont;
    int sawQueryTextExtents16BadFont;
    int invalidSetFontPathResult;
    int sawSetFontPathBadValue;
    int invalidPointerMapLengthResult;
    int duplicatePointerMapResult;
    int sawPointerMapLengthBadValue;
    int sawPointerMapDuplicateBadValue;
    XModifierKeymap *duplicateModifierMap = NULL;
    int duplicateModifierMapResult;
    int sawModifierMapDuplicateBadValue;
    int bellValidationResult;
    int propertyValidationResultSum;
    int invalidWMColormapCountResult;
    int invalidWMColormapListResult;
    int changePixmapPropertyResult;
    int getPixmapPropertyResult;
    int deletePixmapPropertyResult;
    int queryPixmapResult;
    int getInvalidAtomResult;
    int getNegativeOffsetResult;
    int getNegativeLengthResult;
    int getLargeOffsetResult;
    int getDeletePropertyResult;
    int rotateWindowValidationResultSum;
    int sawRotateWindowBadMatch;
    int sawRotateWindowDuplicateBadMatch;
    int storeBufferValidationResult;
    int cutBufferErrorCount;
    int sawStoreBufferNoError;
    int invalidFetchBufferLength = -1;
    char *invalidFetchBuffer = NULL;
    int sawFetchBufferNoError;
    int invalidAtomNamesResult;
    int sawGeometryBadDrawable;
    int sawGetSubImageBadMatch;
    int sawWarpPointerBadValue;
    int warpPointerZeroWidthX;
    int warpPointerZeroWidthY;
    int warpPointerZeroHeightX;
    int warpPointerZeroHeightY;
    int sawClearAreaBadValue;
    int sawConfigureBadMatch;
    int reparentInputOnlyResult;
    int sawReparentInputOnlyBadMatch;
    int sawReconfigureBadValue;
    int sawIconifyBadValue;
    int sawWithdrawBadValue;
    Window focusBeforeValidation = None;
    Window focusAfterValidation = None;
    int revertBeforeValidation = 0;
    int revertAfterValidation = 0;
    Window invalidCreateWindowResult;
    Pixmap createPixmapResult;
    Pixmap invalidCreatePixmapWidthResult;
    Pixmap invalidCreatePixmapHeightResult;
    Pixmap invalidCreatePixmapSizeResult;
    Pixmap invalidCreatePixmapDepthResult;
    Pixmap colorPixmap;
    Pixmap depthOnePixmap;
    Pixmap propertyPixmap;
    Colormap validColormap;
    Colormap invalidCreateColormapResult;
    Colormap invalidVisualColormapResult;
    GC createGCResult;
    GC createInvalidValueGCResult;
    GC createInvalidMaskGCResult;
    GC defaultGC;
    GC temporaryGC;
    GC referenceGC;
    GC depthOneGC;
    GC invalidGC;
    GContext defaultGContext;
    GContext nextTemporaryGContext;
    GContext temporaryGContext;
    Font validFont;
    Cursor validCursor;
    Cursor invalidPixmapCursorResult;
    Cursor badMatchCursorResult;
    Cursor invalidGlyphFontCursorResult;
    Cursor invalidGlyphValueCursorResult;
    XImage *getImageResult;
    XImage *invalidFormatGetImageResult;
    XImage *xyBitmapGetImageResult;
    XImage *oversizeGetImageResult;
    XImage *outOfBoundsGetImageResult;
    XImage *getSubImageDepthMismatchResult;
    XImage *unviewableGetImageResult = NULL;
    XImage invalidFormatPutImage;
    XImage depthMismatchPutImage;
    XImage depthMismatchSubImage;
    int invalidFormatPutImageResult;
    int depthMismatchPutImageResult;
    unsigned char *propertyData = NULL;
    unsigned char *largeLengthPropertyData = NULL;
    Window invalidSelectionOwnerResult;
    Atom actualType = None;
    Atom largeLengthActualType = None;
    int actualFormat = -1;
    int largeLengthActualFormat = -1;
    unsigned long itemCount = 1;
    unsigned long largeLengthItemCount = 0;
    unsigned long bytesAfter = 1;
    unsigned long largeLengthBytesAfter = 1;
    char *invalidAtomName = NULL;
    char *invalidAtomNames[2];
    Window root = None;
    Window child = None;
    Window configureWindow = None;
    Window inputOnlyParentWindow = None;
    int x = -1;
    int y = -1;
    unsigned int width = 1;
    unsigned int height = 1;
    unsigned int borderWidth = 1;
    unsigned int depth = 1;
    const unsigned char value[] = "x";
    XWindowChanges changes;
    XSetWindowAttributes attributes;
    XWindowAttributes windowAttributes;
    XGCValues gcValues;
    XColor color;
    XColor exactColor;
    XColor screenColor;
    XIconSize oversizedIconSize;
    XStandardColormap oversizedStandardColormap;
    XRectangle clipRect;
    Visual mismatchedVisual;
    XEvent event;
    XPoint points[3];
    XSegment segment;
    XChar2b text16[1];
    XTextItem textItems[1];
    XTextItem16 textItems16[1];
    const char zeroDash[] = {'\0'};
    const unsigned char pointerMap[5] = {
	Button1, Button2, Button3, Button4, Button5
    };
    const unsigned char duplicatePointerMap[5] = {
	Button1, Button2, Button2, Button4, Button5
    };
    Atom validProperty;
    Atom validSelection;
    Atom invalidAtom = (Atom)0x7fffffedUL;
    Atom invalidAtomList[2];
    Atom rotateErrorAtoms[2];
    Atom atomPropertyValue = XA_WM_NAME;
    unsigned long colorPixel = 0;
    unsigned long colorPlaneMasks[1];
    unsigned long colorPlanePixels[1];
    unsigned long colorPlaneRedMask = 0;
    unsigned long colorPlaneGreenMask = 0;
    unsigned long colorPlaneBlueMask = 0;
    unsigned long invalidGCMask = 1UL << 30;
    unsigned long invalidWindowAttributeMask = 1UL << 30;
    unsigned long invalidCopyPlaneOutOfRange = 0UL;
    unsigned int expectedRequestCodeSum;
    unsigned long long expectedRequestCodeMask;
    Window invalidCreateSizeResult;
    Window invalidCreateLargeWindowResult;
    Window invalidCreateSimpleWindowResult;
    Window invalidCreateDepthWindowResult;
    Window invalidCreateVisualWindowResult;
    Window invalidCreateParentClassWindowResult;
    Window invalidCreateAttributeMaskWindowResult;
    int largeLengthGetResult;
    int largeLengthGetOk = 0;

    BrowserInitDisplay();
    invalidCopyPlaneOutOfRange =
	    BrowserDepthPlaneMask((unsigned int)DefaultDepth(
		    &x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display))) + 1UL;
    memset(&changes, 0, sizeof(changes));
    memset(&attributes, 0, sizeof(attributes));
    memset(&gcValues, 0, sizeof(gcValues));
    memset(&color, 0, sizeof(color));
    memset(&exactColor, 0, sizeof(exactColor));
    memset(&screenColor, 0, sizeof(screenColor));
    memset(&oversizedIconSize, 0, sizeof(oversizedIconSize));
    memset(&oversizedStandardColormap, 0, sizeof(oversizedStandardColormap));
    memset(&clipRect, 0, sizeof(clipRect));
    memset(&event, 0, sizeof(event));
    memset(&invalidFormatPutImage, 0, sizeof(invalidFormatPutImage));
    memset(&depthMismatchPutImage, 0, sizeof(depthMismatchPutImage));
    memset(&depthMismatchSubImage, 0, sizeof(depthMismatchSubImage));
    memset(colorPlaneMasks, 0, sizeof(colorPlaneMasks));
    memset(colorPlanePixels, 0, sizeof(colorPlanePixels));
    memset(points, 0, sizeof(points));
    memset(&segment, 0, sizeof(segment));
    memset(text16, 0, sizeof(text16));
    memset(invalidAtomNames, 0, sizeof(invalidAtomNames));
    invalidAtomList[0] = XA_WM_NAME;
    invalidAtomList[1] = invalidAtom;
    event.type = KeyPress;
    invalidFormatPutImage.format = 99;
    depthMismatchPutImage.format = ZPixmap;
    depthMismatchPutImage.depth = DefaultDepth(&x11wasm_browserDisplay.display,
	    DefaultScreen(&x11wasm_browserDisplay.display));
    depthMismatchSubImage.format = ZPixmap;
    depthMismatchSubImage.depth = 1;
    points[1].x = 1;
    points[2].y = 1;
    segment.x2 = 1;
    text16[0].byte2 = 'x';
    gcValues.foreground = 1;
    clipRect.width = 1;
    clipRect.height = 1;
    defaultGC = DefaultGC(&x11wasm_browserDisplay.display,
	    DefaultScreen(&x11wasm_browserDisplay.display));
    defaultGContext = XGContextFromGC(defaultGC);
    invalidGC = (GC)(uintptr_t)invalidWindow;
    initialSerial = LastKnownRequestProcessed(&x11wasm_browserDisplay.display);
    x11wasm_browserTestXErrorCount = 0;
    x11wasm_browserTestLastErrorCode = Success;
    x11wasm_browserTestLastRequestCode = 0;
    x11wasm_browserTestLastResourceId = None;
    x11wasm_browserTestLastSerial = 0;
    x11wasm_browserTestRequestCodeSum = 0;
    x11wasm_browserTestRequestCodeMask = 0;
    sawConfigureBadMatch = 0;
    reparentInputOnlyResult = !Success;
    sawReparentInputOnlyBadMatch = 0;
    sawReconfigureBadValue = 0;
    sawIconifyBadValue = 0;
    sawWithdrawBadValue = 0;
    sawSetFontPathBadValue = 0;
    sawPointerMapLengthBadValue = 0;
    sawPointerMapDuplicateBadValue = 0;
    duplicateModifierMapResult = MappingFailed;
    sawModifierMapDuplicateBadValue = 0;
    sawCopyPlaneZeroBadValue = 0;
    sawCopyPlaneMultipleBadValue = 0;
    sawCopyPlaneOutOfRangeBadValue = 0;
    sawDrawGCDepthBadMatch = 0;
    sawCopyPlaneGCDepthBadMatch = 0;
    sawPutImageGCDepthBadMatch = 0;
    sawQueryTextExtentsBadFont = 0;
    sawQueryTextExtents16BadFont = 0;
    sawStoreBufferNoError = 0;
    sawFetchBufferNoError = 0;
    validRootPixmapResultSum = Success;
    rootPixmapErrorCount = 0;
    sawGetSubImageBadMatch = 0;
    warpPointerZeroWidthX = -1;
    warpPointerZeroWidthY = -1;
    warpPointerZeroHeightX = -1;
    warpPointerZeroHeightY = -1;

    oldHandler = XSetErrorHandler(BrowserTestXErrorHandler);
    createPixmapResult = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, 1, 1, 1);
    invalidCreatePixmapWidthResult = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 0, 1,
	    (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)));
    invalidCreatePixmapHeightResult = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 1, 0,
	    (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)));
    invalidCreatePixmapSizeResult = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, (unsigned int)USHRT_MAX + 1U,
	    1, (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)));
    invalidCreatePixmapDepthResult = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 1, 1,
	    (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)) + 1U);
    freePixmapResult = XFreePixmap(&x11wasm_browserDisplay.display,
	    (Pixmap)invalidWindow);
    createGCResult = XCreateGC(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, 0, NULL);
    getImageResult = XGetImage(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, 0, 0, 1, 1, AllPlanes, ZPixmap);
    invalidFormatGetImageResult = XGetImage(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 0, 0, 1, 1, AllPlanes, 99);
    xyBitmapGetImageResult = XGetImage(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 0, 0, 1, 1, AllPlanes,
	    XYBitmap);
    oversizeGetImageResult = XGetImage(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 0, 0,
	    (unsigned int)USHRT_MAX + 1U, 1, AllPlanes, ZPixmap);
    outOfBoundsGetImageResult = XGetImage(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, -1, 0, 1, 1, AllPlanes,
	    ZPixmap);
    getSubImageDepthMismatchResult = XGetSubImage(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 0, 0, 1, 1, AllPlanes,
	    ZPixmap, &depthMismatchSubImage, 0, 0);
    sawGetSubImageBadMatch = (x11wasm_browserTestLastErrorCode == BadMatch)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_GET_IMAGE)
	    && (x11wasm_browserTestLastResourceId == (XID)x11wasm_browserDisplay.rootWindow);
    putImageResult = XPutImage(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, NULL, 0, 0, 0, 0, 1, 1);
    invalidFormatPutImageResult = XPutImage(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, &invalidFormatPutImage,
	    0, 0, 0, 0, 1, 1);
    putImageResult += XPutImage(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, &depthMismatchPutImage,
	    0, 0, 0, 0, (unsigned int)USHRT_MAX + 1U, 1);
    copyAreaSourceResult = XCopyArea(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, (Drawable)x11wasm_browserDisplay.rootWindow,
	    NULL, 0, 0, 1, 1, 0, 0);
    copyAreaTargetResult = XCopyArea(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, (Drawable)invalidWindow,
	    NULL, 0, 0, 1, 1, 0, 0);
    copyAreaSizeResult = XCopyArea(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, 0, 0,
	    (unsigned int)USHRT_MAX + 1U, 1, 0, 0);
    copyPlaneSourceResult = XCopyPlane(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, (Drawable)x11wasm_browserDisplay.rootWindow,
	    NULL, 0, 0, 1, 1, 0, 0, 1);
    copyPlaneTargetResult = XCopyPlane(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, (Drawable)invalidWindow,
	    NULL, 0, 0, 1, 1, 0, 0, 1);
    copyPlaneSizeResult = XCopyPlane(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, 0, 0, 1,
	    (unsigned int)USHRT_MAX + 1U, 0, 0, 1);
    copyPlaneZeroPlaneResult = XCopyPlane(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, 0, 0, 1, 1, 0, 0, 0UL);
    sawCopyPlaneZeroBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_COPY_PLANE)
	    && (x11wasm_browserTestLastResourceId == (XID)0UL);
    copyPlaneMultiplePlaneResult = XCopyPlane(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, 0, 0, 1, 1, 0, 0, 3UL);
    sawCopyPlaneMultipleBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_COPY_PLANE)
	    && (x11wasm_browserTestLastResourceId == (XID)3UL);
    copyPlaneOutOfRangePlaneResult = XCopyPlane(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, 0, 0, 1, 1, 0, 0,
	    invalidCopyPlaneOutOfRange);
    sawCopyPlaneOutOfRangeBadValue =
	    (x11wasm_browserTestLastErrorCode == BadValue)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_COPY_PLANE)
	    && (x11wasm_browserTestLastResourceId == (XID)invalidCopyPlaneOutOfRange);
    drawResultSum = XDrawPoint(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, 0, 0);
    drawResultSum += XDrawLine(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, 0, 0, 1, 1);
    drawResultSum += XDrawSegments(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, &segment, 1);
    drawResultSum += XDrawRectangle(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, 0, 0, 1, 1);
    drawResultSum += XDrawArc(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, 0, 0, 1, 1, 0, 360 * 64);
    drawResultSum += XFillPolygon(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, points, 3, Convex,
	    CoordModeOrigin);
    drawResultSum += XFillRectangle(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, 0, 0, 1, 1);
    drawResultSum += XFillArc(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, 0, 0, 1, 1, 0, 360 * 64);
    drawResultSum += XDrawString(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, 0, 0, "x", 1);
    drawResultSum += XDrawString16(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, 0, 0, text16, 1);
    memset(textItems, 0, sizeof(textItems));
    textItems[0].chars = (char *)"x";
    textItems[0].nchars = 1;
    memset(textItems16, 0, sizeof(textItems16));
    textItems16[0].chars = text16;
    textItems16[0].nchars = 1;
    drawResultSum += XDrawText(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, 0, 0, textItems, 1);
    drawResultSum += XDrawText16(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, 0, 0, textItems16, 1);
    drawResultSum += XDrawImageString(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, 0, 0, "x", 1);
    drawResultSum += XDrawImageString16(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, 0, 0, text16, 1);
    queryTextExtentsResultSum = XQueryTextExtents(&x11wasm_browserDisplay.display,
	    (XID)x11wasm_browserDisplay.rootWindow, "x", 1, NULL, NULL, NULL, NULL);
    sawQueryTextExtentsBadFont =
	    (x11wasm_browserTestLastErrorCode == BadFont)
	    && (x11wasm_browserTestLastRequestCode
		    == X11_WASM_XREQ_QUERY_TEXT_EXTENTS)
	    && (x11wasm_browserTestLastResourceId
		    == (XID)x11wasm_browserDisplay.rootWindow);
    queryTextExtentsResultSum += XQueryTextExtents16(
	    &x11wasm_browserDisplay.display, (XID)invalidWindow, text16, 1, NULL,
	    NULL, NULL, NULL);
    sawQueryTextExtents16BadFont =
	    (x11wasm_browserTestLastErrorCode == BadFont)
	    && (x11wasm_browserTestLastRequestCode
		    == X11_WASM_XREQ_QUERY_TEXT_EXTENTS)
	    && (x11wasm_browserTestLastResourceId == (XID)invalidWindow);
    drawValueValidationResultSum = XDrawLines(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, points, 2,
	    CoordModePrevious + 1);
    drawValueValidationResultSum += XDrawPoints(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, points, 1,
	    CoordModePrevious + 1);
    drawValueValidationResultSum += XFillPolygon(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, points, 3, Convex + 1,
	    CoordModeOrigin);
    drawValueValidationResultSum += XFillPolygon(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, points, 3, Convex,
	    CoordModePrevious + 1);
    drawValueValidationResultSum += XDrawRectangle(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, 0, 0,
	    (unsigned int)USHRT_MAX + 1U, 1);
    drawValueValidationResultSum += XDrawArc(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, 0, 0,
	    (unsigned int)USHRT_MAX + 1U, 1, 0, 360 * 64);
    drawValueValidationResultSum += XFillRectangle(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, 0, 0, 1,
	    (unsigned int)USHRT_MAX + 1U);
    drawValueValidationResultSum += XFillArc(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, 0, 0, 1,
	    (unsigned int)USHRT_MAX + 1U, 0, 360 * 64);
    nextTemporaryGContext = (GContext)x11wasm_browserDisplay.nextXId;
    temporaryGC = XCreateGC(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 0, NULL);
    temporaryGContext = XGContextFromGC(temporaryGC);
    freeTemporaryGCResult = (temporaryGC != NULL)
	    ? XFreeGC(&x11wasm_browserDisplay.display, temporaryGC) : !Success;
    gcResultSum = XChangeGC(&x11wasm_browserDisplay.display, NULL,
	    GCForeground, &gcValues);
    gcResultSum += XCopyGC(&x11wasm_browserDisplay.display, NULL, GCForeground,
	    defaultGC);
    gcResultSum += XCopyGC(&x11wasm_browserDisplay.display, defaultGC, GCForeground,
	    NULL);
    gcResultSum += XSetForeground(&x11wasm_browserDisplay.display, NULL, 1);
    gcResultSum += XSetDashes(&x11wasm_browserDisplay.display, NULL, 0, "\1", 1);
    gcResultSum += XSetClipRectangles(&x11wasm_browserDisplay.display, NULL, 0, 0,
	    &clipRect, 1, Unsorted);
    gcResultSum += XSetRegion(&x11wasm_browserDisplay.display, NULL, NULL);
    gcResultSum += XFreeGC(&x11wasm_browserDisplay.display, NULL);
    gcResultSum += XSetForeground(&x11wasm_browserDisplay.display, temporaryGC, 1);
    getGCValuesInvalidResult = XGetGCValues(&x11wasm_browserDisplay.display, NULL,
	    GCForeground, &gcValues);
    validFont = XLoadFont(&x11wasm_browserDisplay.display, "fixed");
    validCursor = XCreateGlyphCursor(&x11wasm_browserDisplay.display, validFont,
	    None, XC_left_ptr, 0, NULL, NULL);
    colorPixmap = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 1, 1,
	    (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)));
    invalidPixmapCursorResult = XCreatePixmapCursor(&x11wasm_browserDisplay.display,
	    (Pixmap)invalidWindow, None, NULL, NULL, 0, 0);
    badMatchCursorResult = XCreatePixmapCursor(&x11wasm_browserDisplay.display,
	    colorPixmap, None, NULL, NULL, 0, 0);
    invalidGlyphFontCursorResult = XCreateGlyphCursor(&x11wasm_browserDisplay.display,
	    (Font)invalidWindow, None, XC_left_ptr, 0, NULL, NULL);
    invalidGlyphValueCursorResult = XCreateGlyphCursor(&x11wasm_browserDisplay.display,
	    validFont, None, 256, 0, NULL, NULL);
    cursorResultSum = XDefineCursor(&x11wasm_browserDisplay.display, invalidWindow,
	    validCursor);
    cursorResultSum += XDefineCursor(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, (Cursor)invalidWindow);
    cursorResultSum += XFreeCursor(&x11wasm_browserDisplay.display,
	    (Cursor)invalidWindow);
    cursorResultSum += XRecolorCursor(&x11wasm_browserDisplay.display,
	    (Cursor)invalidWindow, NULL, NULL);
    sawRecolorCursorBadCursor = (x11wasm_browserTestLastErrorCode == BadCursor)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_RECOLOR_CURSOR)
	    && (x11wasm_browserTestLastResourceId == (XID)invalidWindow);
    cursorResultSum += XUnloadFont(&x11wasm_browserDisplay.display,
	    (Font)invalidWindow);
    invalidSetFontPathResult = XSetFontPath(&x11wasm_browserDisplay.display, NULL,
	    -1);
    sawSetFontPathBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_SET_FONT_PATH);
    depthOnePixmap = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 1, 1, 1);
    validColormap = XCreateColormap(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), AllocNone);
    gcValues.tile = (Pixmap)invalidWindow;
    createInvalidValueGCResult = XCreateGC(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, GCTile, &gcValues);
    createInvalidMaskGCResult = XCreateGC(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, invalidGCMask, &gcValues);
    referenceGC = XCreateGC(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 0, NULL);
    copyAreaDepthMismatchResult = XCopyArea(&x11wasm_browserDisplay.display,
	    (Drawable)depthOnePixmap, (Drawable)x11wasm_browserDisplay.rootWindow,
	    referenceGC, 0, 0, 1, 1, 0, 0);
    depthOneGC = XCreateGC(&x11wasm_browserDisplay.display,
	    (Drawable)depthOnePixmap, 0, NULL);
    drawGCDepthMismatchResult = XDrawPoint(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, depthOneGC, 0, 0);
    sawDrawGCDepthBadMatch = (x11wasm_browserTestLastErrorCode == BadMatch)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_POLY_POINT)
	    && (x11wasm_browserTestLastResourceId == (XID)x11wasm_browserDisplay.rootWindow);
    copyPlaneGCDepthMismatchResult = XCopyPlane(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow,
	    (Drawable)x11wasm_browserDisplay.rootWindow, depthOneGC, 0, 0, 1, 1, 0, 0,
	    1UL);
    sawCopyPlaneGCDepthBadMatch = (x11wasm_browserTestLastErrorCode == BadMatch)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_COPY_PLANE)
	    && (x11wasm_browserTestLastResourceId == (XID)x11wasm_browserDisplay.rootWindow);
    putImageGCDepthMismatchResult = XPutImage(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, depthOneGC,
	    &depthMismatchPutImage, 0, 0, 0, 0, 1, 1);
    sawPutImageGCDepthBadMatch = (x11wasm_browserTestLastErrorCode == BadMatch)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_PUT_IMAGE)
	    && (x11wasm_browserTestLastResourceId == (XID)x11wasm_browserDisplay.rootWindow);
    depthMismatchPutImageResult = XPutImage(&x11wasm_browserDisplay.display,
	    depthOnePixmap, depthOneGC, &depthMismatchPutImage,
	    0, 0, 0, 0, 1, 1);
    gcValues.font = (Font)invalidWindow;
    gcReferenceResultSum = XChangeGC(&x11wasm_browserDisplay.display, referenceGC,
	    GCFont, &gcValues);
    gcReferenceResultSum += XChangeGC(&x11wasm_browserDisplay.display, referenceGC,
	    invalidGCMask, &gcValues);
    gcValues.font = validFont;
    gcReferenceResultSum += XChangeGC(&x11wasm_browserDisplay.display, referenceGC,
	    GCFont, &gcValues);
    gcValues.tile = (Pixmap)invalidWindow;
    gcReferenceResultSum += XChangeGC(&x11wasm_browserDisplay.display, referenceGC,
	    GCTile, &gcValues);
    gcValues.tile = depthOnePixmap;
    gcReferenceResultSum += XChangeGC(&x11wasm_browserDisplay.display, referenceGC,
	    GCTile, &gcValues);
    gcReferenceResultSum += XSetTile(&x11wasm_browserDisplay.display, referenceGC,
	    (Pixmap)invalidWindow);
    gcReferenceResultSum += XSetStipple(&x11wasm_browserDisplay.display,
	    referenceGC, colorPixmap);
    gcReferenceResultSum += XSetClipMask(&x11wasm_browserDisplay.display,
	    referenceGC, colorPixmap);
    gcReferenceResultSum += XSetFont(&x11wasm_browserDisplay.display, referenceGC,
	    (Font)invalidWindow);
    gcReferenceResultSum += XCopyGC(&x11wasm_browserDisplay.display, referenceGC,
	    invalidGCMask, referenceGC);
    gcReferenceResultSum += XCopyGC(&x11wasm_browserDisplay.display, referenceGC,
	    GCForeground, depthOneGC);
    gcValues.function = GXset + 1;
    gcReferenceResultSum += XChangeGC(&x11wasm_browserDisplay.display, referenceGC,
	    GCFunction, &gcValues);
    gcValues.line_width = (int)USHRT_MAX + 1;
    gcReferenceResultSum += XChangeGC(&x11wasm_browserDisplay.display, referenceGC,
	    GCLineWidth, &gcValues);
    gcValues.line_style = LineDoubleDash + 1;
    gcReferenceResultSum += XChangeGC(&x11wasm_browserDisplay.display, referenceGC,
	    GCLineStyle, &gcValues);
    gcValues.graphics_exposures = 2;
    gcReferenceResultSum += XChangeGC(&x11wasm_browserDisplay.display, referenceGC,
	    GCGraphicsExposures, &gcValues);
    gcValues.dash_offset = -1;
    gcReferenceResultSum += XChangeGC(&x11wasm_browserDisplay.display, referenceGC,
	    GCDashOffset, &gcValues);
    gcValues.dashes = 0;
    gcReferenceResultSum += XChangeGC(&x11wasm_browserDisplay.display, referenceGC,
	    GCDashList, &gcValues);
    gcReferenceResultSum += XSetFunction(&x11wasm_browserDisplay.display,
	    referenceGC, GXset + 1);
    gcReferenceResultSum += XSetState(&x11wasm_browserDisplay.display, referenceGC,
	    1, 0, GXset + 1, AllPlanes);
    gcReferenceResultSum += XSetGraphicsExposures(&x11wasm_browserDisplay.display,
	    referenceGC, 2);
    gcReferenceResultSum += XSetSubwindowMode(&x11wasm_browserDisplay.display,
	    referenceGC, IncludeInferiors + 1);
    gcReferenceResultSum += XSetFillStyle(&x11wasm_browserDisplay.display,
	    referenceGC, FillOpaqueStippled + 1);
    gcReferenceResultSum += XSetFillRule(&x11wasm_browserDisplay.display,
	    referenceGC, WindingRule + 1);
    gcReferenceResultSum += XSetArcMode(&x11wasm_browserDisplay.display,
	    referenceGC, ArcPieSlice + 1);
    gcReferenceResultSum += XSetLineAttributes(&x11wasm_browserDisplay.display,
	    referenceGC, (unsigned int)USHRT_MAX + 1U, LineSolid, CapButt,
	    JoinMiter);
    gcReferenceResultSum += XSetLineAttributes(&x11wasm_browserDisplay.display,
	    referenceGC, 1, LineDoubleDash + 1, CapButt, JoinMiter);
    gcReferenceResultSum += XSetDashes(&x11wasm_browserDisplay.display, referenceGC,
	    (int)USHRT_MAX + 1, "\1", 1);
    gcReferenceResultSum += XSetDashes(&x11wasm_browserDisplay.display, referenceGC,
	    0, NULL, 0);
    gcReferenceResultSum += XSetDashes(&x11wasm_browserDisplay.display, referenceGC,
	    0, zeroDash, 1);
    gcReferenceResultSum += XSetClipRectangles(&x11wasm_browserDisplay.display,
	    referenceGC, 0, 0, &clipRect, 1, YXBanded + 1);
    gcReferenceResultSum += XSetClipRectangles(&x11wasm_browserDisplay.display,
	    referenceGC, 0, 0, &clipRect, -1, Unsorted);
    gcReferenceResultSum += XSetClipRectangles(&x11wasm_browserDisplay.display,
	    referenceGC, 0, 0, NULL, 1, Unsorted);
    invalidDrawGCResultSum = XDrawPoint(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, invalidGC, 0, 0);
    invalidDrawGCResultSum += XCopyArea(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow,
	    (Drawable)x11wasm_browserDisplay.rootWindow, invalidGC, 0, 0, 1, 1, 0, 0);
    invalidDrawGCResultSum += XPutImage(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, invalidGC, NULL,
	    0, 0, 0, 0, 1, 1);
    invalidDrawGCResultSum += XDrawString(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, invalidGC, 0, 0, "x", 1);
    invalidDrawGCResultSum += XDrawImageString(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, invalidGC, 0, 0, "x", 1);
    invalidDrawGCResultSum += XDrawImageString16(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, invalidGC, 0, 0, text16, 1);
    invalidCreateWindowResult = XCreateWindow(&x11wasm_browserDisplay.display,
	    invalidWindow, 0, 0, 1, 1, 0, CopyFromParent, InputOutput,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 0, NULL);
    invalidCreateSizeResult = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 0, 1, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 0, NULL);
    invalidCreateLargeWindowResult = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, (unsigned int)USHRT_MAX + 1U, 1,
	    0, CopyFromParent, InputOutput,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 0, NULL);
    invalidCreateSimpleWindowResult = XCreateSimpleWindow(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, 0, 0, 1, 0,
	    0, 0, 0);
    mismatchedVisual = *DefaultVisual(&x11wasm_browserDisplay.display,
	    DefaultScreen(&x11wasm_browserDisplay.display));
    mismatchedVisual.visualid++;
    invalidCreateDepthWindowResult = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 1, 1, 0,
	    DefaultDepth(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)) + 1,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 0, NULL);
    invalidCreateVisualWindowResult = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 1, 1, 0, CopyFromParent,
	    InputOutput, &mismatchedVisual, 0, NULL);
    inputOnlyParentWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 1, 1, 0, CopyFromParent,
	    InputOnly, (Visual *)CopyFromParent, 0, NULL);
    invalidCreateParentClassWindowResult = XCreateWindow(
	    &x11wasm_browserDisplay.display, inputOnlyParentWindow, 0, 0, 1, 1, 0,
	    CopyFromParent, InputOutput, DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 0, NULL);
    invalidCreateAttributeMaskWindowResult = XCreateWindow(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, 0, 0, 1, 1,
	    0, CopyFromParent, InputOutput,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)),
	    invalidWindowAttributeMask, NULL);
    invalidCreateColormapResult = XCreateColormap(&x11wasm_browserDisplay.display,
	    invalidWindow, DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), AllocNone);
    invalidVisualColormapResult = XCreateColormap(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, &mismatchedVisual, AllocNone);
    invalidFreeColormapResult = XFreeColormap(&x11wasm_browserDisplay.display,
	    (Colormap)invalidWindow);
    invalidAllocColorResult = XAllocColor(&x11wasm_browserDisplay.display,
	    (Colormap)invalidWindow, &color);
    invalidAllocNamedColorResult = XAllocNamedColor(&x11wasm_browserDisplay.display,
	    (Colormap)invalidWindow, "red", &screenColor, &exactColor);
    invalidAllocColorCellsResult = XAllocColorCells(&x11wasm_browserDisplay.display,
	    validColormap, False, colorPlaneMasks, 0, colorPlanePixels, 0);
    invalidAllocColorPlanesResult = XAllocColorPlanes(&x11wasm_browserDisplay.display,
	    validColormap, False, colorPlanePixels, 0, 0, 0, 0,
	    &colorPlaneRedMask, &colorPlaneGreenMask, &colorPlaneBlueMask);
    invalidLookupColorResult = XLookupColor(&x11wasm_browserDisplay.display,
	    (Colormap)invalidWindow, "red", &exactColor, &screenColor);
    invalidQueryColorResult = XQueryColor(&x11wasm_browserDisplay.display,
	    (Colormap)invalidWindow, &color);
    invalidQueryColorsResultSum = XQueryColors(&x11wasm_browserDisplay.display,
	    validColormap, NULL, -1);
    invalidQueryColorsResultSum += XQueryColors(&x11wasm_browserDisplay.display,
	    validColormap, NULL, 1);
    invalidFreeColorsResult = XFreeColors(&x11wasm_browserDisplay.display,
	    (Colormap)invalidWindow, &colorPixel, 1, 0);
    invalidFreeColorsListResultSum = XFreeColors(&x11wasm_browserDisplay.display,
	    validColormap, NULL, -1, 0);
    invalidFreeColorsListResultSum += XFreeColors(&x11wasm_browserDisplay.display,
	    validColormap, NULL, 1, 0);
    rootPixmapErrorCount = x11wasm_browserTestXErrorCount;
    validRootPixmapResultSum +=
	    XSetWindowBackgroundPixmap(&x11wasm_browserDisplay.display,
		    x11wasm_browserDisplay.rootWindow, (Pixmap)ParentRelative);
    validRootPixmapResultSum +=
	    XSetWindowBackgroundPixmap(&x11wasm_browserDisplay.display,
		    x11wasm_browserDisplay.rootWindow, None);
    attributes.background_pixmap = (Pixmap)ParentRelative;
    validRootPixmapResultSum += XChangeWindowAttributes(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, CWBackPixmap,
	    &attributes);
    attributes.background_pixmap = None;
    validRootPixmapResultSum += XChangeWindowAttributes(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, CWBackPixmap,
	    &attributes);
    validRootPixmapResultSum +=
	    XSetWindowBorderPixmap(&x11wasm_browserDisplay.display,
		    x11wasm_browserDisplay.rootWindow, (Pixmap)CopyFromParent);
    attributes.border_pixmap = (Pixmap)CopyFromParent;
    validRootPixmapResultSum += XChangeWindowAttributes(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, CWBorderPixmap,
	    &attributes);
    rootPixmapErrorCount = x11wasm_browserTestXErrorCount - rootPixmapErrorCount;
    invalidWindowAttributeResultSum =
	    XSetWindowBackgroundPixmap(&x11wasm_browserDisplay.display,
		    x11wasm_browserDisplay.rootWindow, (Pixmap)invalidWindow);
    invalidWindowAttributeResultSum +=
	    XSetWindowBackgroundPixmap(&x11wasm_browserDisplay.display,
		    x11wasm_browserDisplay.rootWindow, depthOnePixmap);
    invalidWindowAttributeResultSum += XSetWindowColormap(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    (Colormap)invalidWindow);
    attributes.cursor = (Cursor)invalidWindow;
    invalidWindowAttributeResultSum += XChangeWindowAttributes(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, CWCursor,
	    &attributes);
    attributes.bit_gravity = StaticGravity + 1;
    invalidWindowAttributeResultSum += XChangeWindowAttributes(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, CWBitGravity,
	    &attributes);
    attributes.win_gravity = StaticGravity + 1;
    invalidWindowAttributeResultSum += XChangeWindowAttributes(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, CWWinGravity,
	    &attributes);
    attributes.backing_store = Always + 1;
    invalidWindowAttributeResultSum += XChangeWindowAttributes(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, CWBackingStore,
	    &attributes);
    attributes.override_redirect = 2;
    invalidWindowAttributeResultSum += XChangeWindowAttributes(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    CWOverrideRedirect, &attributes);
    attributes.save_under = 2;
    invalidWindowAttributeResultSum += XChangeWindowAttributes(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, CWSaveUnder,
	    &attributes);
    attributes.event_mask = OwnerGrabButtonMask << 1;
    invalidWindowAttributeResultSum += XChangeWindowAttributes(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, CWEventMask,
	    &attributes);
    attributes.do_not_propagate_mask = ExposureMask;
    invalidWindowAttributeResultSum += XChangeWindowAttributes(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    CWDontPropagate, &attributes);
    invalidWindowAttributeResultSum += XChangeWindowAttributes(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    invalidWindowAttributeMask, NULL);
    invalidWindowAttributeResultSum += XSelectInput(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    OwnerGrabButtonMask << 1);
    configureWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 16, 12, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 0, NULL);
    configureValidationResultSum = (configureWindow != None)
	    ? Success : !Success;
    if (configureWindow != None) {
	changes.width = 0;
	configureValidationResultSum += XConfigureWindow(&x11wasm_browserDisplay.display,
		configureWindow, CWWidth, &changes);
	changes.width = (int)USHRT_MAX + 1;
	configureValidationResultSum += XConfigureWindow(&x11wasm_browserDisplay.display,
		configureWindow, CWWidth, &changes);
	changes.width = 16;
	changes.height = 0;
	configureValidationResultSum += XConfigureWindow(&x11wasm_browserDisplay.display,
		configureWindow, CWHeight, &changes);
	changes.height = 12;
	changes.border_width = -1;
	configureValidationResultSum += XConfigureWindow(&x11wasm_browserDisplay.display,
		configureWindow, CWBorderWidth, &changes);
	changes.border_width = (int)USHRT_MAX + 1;
	configureValidationResultSum += XConfigureWindow(&x11wasm_browserDisplay.display,
		configureWindow, CWBorderWidth, &changes);
	changes.border_width = 0;
	changes.stack_mode = Opposite + 1;
	configureValidationResultSum += XConfigureWindow(&x11wasm_browserDisplay.display,
		configureWindow, CWStackMode, &changes);
	configureValidationResultSum += XConfigureWindow(&x11wasm_browserDisplay.display,
		configureWindow, (unsigned int)(1U << 30), &changes);
	changes.sibling = invalidWindow;
	configureValidationResultSum += XConfigureWindow(&x11wasm_browserDisplay.display,
		configureWindow, CWSibling, &changes);
	changes.sibling = configureWindow;
	configureValidationResultSum += XConfigureWindow(&x11wasm_browserDisplay.display,
		configureWindow, CWSibling, &changes);
	sawConfigureBadMatch = (x11wasm_browserTestLastErrorCode == BadMatch)
		&& (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_CONFIGURE_WINDOW)
		&& (x11wasm_browserTestLastResourceId == (XID)configureWindow);
	changes.x = 3;
	changes.y = 5;
	reconfigureValidResult = XReconfigureWMWindow(&x11wasm_browserDisplay.display,
		configureWindow, DefaultScreen(&x11wasm_browserDisplay.display),
		CWX | CWY, &changes);
	reconfigureInvalidScreenResult = XReconfigureWMWindow(
		&x11wasm_browserDisplay.display, configureWindow,
		ScreenCount(&x11wasm_browserDisplay.display), CWX, &changes);
	sawReconfigureBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
		&& (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_CONFIGURE_WINDOW)
		&& (x11wasm_browserTestLastResourceId
			== (XID)ScreenCount(&x11wasm_browserDisplay.display));
	iconifyValidResult = XIconifyWindow(&x11wasm_browserDisplay.display,
		configureWindow, DefaultScreen(&x11wasm_browserDisplay.display));
	iconifyInvalidScreenResult = XIconifyWindow(&x11wasm_browserDisplay.display,
		configureWindow, ScreenCount(&x11wasm_browserDisplay.display));
	sawIconifyBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
		&& (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_UNMAP_WINDOW)
		&& (x11wasm_browserTestLastResourceId
			== (XID)ScreenCount(&x11wasm_browserDisplay.display));
	withdrawValidResult = XWithdrawWindow(&x11wasm_browserDisplay.display,
		configureWindow, DefaultScreen(&x11wasm_browserDisplay.display));
	withdrawInvalidScreenResult = XWithdrawWindow(&x11wasm_browserDisplay.display,
		configureWindow, ScreenCount(&x11wasm_browserDisplay.display));
	sawWithdrawBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
		&& (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_UNMAP_WINDOW)
		&& (x11wasm_browserTestLastResourceId
			== (XID)ScreenCount(&x11wasm_browserDisplay.display));
	unviewableGetImageResult = XGetImage(&x11wasm_browserDisplay.display,
		(Drawable)configureWindow, 0, 0, 1, 1, AllPlanes,
		ZPixmap);
	reparentInputOnlyResult = XReparentWindow(&x11wasm_browserDisplay.display,
		configureWindow, inputOnlyParentWindow, 0, 0);
	sawReparentInputOnlyBadMatch = (x11wasm_browserTestLastErrorCode == BadMatch)
		&& (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_REPARENT_WINDOW)
		&& (x11wasm_browserTestLastResourceId == (XID)inputOnlyParentWindow);
    } else {
	reconfigureValidResult = False;
	reconfigureInvalidScreenResult = True;
	iconifyValidResult = False;
	iconifyInvalidScreenResult = True;
	withdrawValidResult = False;
	withdrawInvalidScreenResult = True;
    }
    (void)XGetInputFocus(&x11wasm_browserDisplay.display, &focusBeforeValidation,
	    &revertBeforeValidation);
    focusValidationResultSum = XSetInputFocus(&x11wasm_browserDisplay.display,
	    invalidWindow, RevertToParent, CurrentTime);
    focusValidationResultSum += XSetInputFocus(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, RevertToParent + 1, CurrentTime);
    focusValidationResultSum += XSetInputFocus(&x11wasm_browserDisplay.display,
	    configureWindow, RevertToParent, CurrentTime);
    (void)XGetInputFocus(&x11wasm_browserDisplay.display, &focusAfterValidation,
	    &revertAfterValidation);
    grabKeyboardModeResult = XGrabKeyboard(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, False, GrabModeAsync + 1,
	    GrabModeAsync, CurrentTime);
    grabKeyboardOwnerEventsResult = XGrabKeyboard(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 2, GrabModeAsync, GrabModeAsync,
	    CurrentTime);
    grabKeyboardWindowResult = XGrabKeyboard(&x11wasm_browserDisplay.display,
	    invalidWindow, False, GrabModeAsync, GrabModeAsync,
	    CurrentTime);
    grabPointerModeResult = XGrabPointer(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, False, 0, GrabModeAsync + 1,
	    GrabModeAsync, None, None, CurrentTime);
    grabPointerOwnerEventsResult = XGrabPointer(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 2, 0, GrabModeAsync, GrabModeAsync,
	    None, None, CurrentTime);
    grabPointerEventMaskResult = XGrabPointer(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, False, ExposureMask, GrabModeAsync,
	    GrabModeAsync, None, None, CurrentTime);
    grabPointerWindowResult = XGrabPointer(&x11wasm_browserDisplay.display,
	    invalidWindow, False, 0, GrabModeAsync, GrabModeAsync,
	    None, None, CurrentTime);
    grabPointerConfineResult = XGrabPointer(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, False, 0, GrabModeAsync, GrabModeAsync,
	    invalidWindow, None, CurrentTime);
    grabPointerCursorResult = XGrabPointer(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, False, 0, GrabModeAsync, GrabModeAsync,
	    None, (Cursor)invalidWindow, CurrentTime);
    passiveGrabValidationResultSum = XGrabButton(&x11wasm_browserDisplay.display,
	    256U, 0, x11wasm_browserDisplay.rootWindow, False, 0, GrabModeAsync,
	    GrabModeAsync, None, None);
    sawGrabButtonBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_GRAB_BUTTON)
	    && (x11wasm_browserTestLastResourceId == (XID)256U);
    passiveGrabValidationResultSum += XGrabButton(&x11wasm_browserDisplay.display,
	    Button1, 0, invalidWindow, False, 0, GrabModeAsync,
	    GrabModeAsync, None, None);
    sawGrabButtonBadWindow = (x11wasm_browserTestLastErrorCode == BadWindow)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_GRAB_BUTTON)
	    && (x11wasm_browserTestLastResourceId == (XID)invalidWindow);
    passiveGrabValidationResultSum += XGrabKey(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.display.min_keycode - 1, 0,
	    x11wasm_browserDisplay.rootWindow, False, GrabModeAsync, GrabModeAsync);
    sawGrabKeyBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_GRAB_KEY)
	    && (x11wasm_browserTestLastResourceId
		    == (XID)(x11wasm_browserDisplay.display.min_keycode - 1));
    passiveGrabValidationResultSum += XUngrabKey(&x11wasm_browserDisplay.display,
	    AnyKey, 0, invalidWindow);
    sawUngrabKeyBadWindow = (x11wasm_browserTestLastErrorCode == BadWindow)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_UNGRAB_KEY)
	    && (x11wasm_browserTestLastResourceId == (XID)invalidWindow);
    passiveGrabValidationResultSum += XAllowEvents(&x11wasm_browserDisplay.display,
	    SyncBoth + 1, CurrentTime);
    sawAllowEventsBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_ALLOW_EVENTS)
	    && (x11wasm_browserTestLastResourceId == (XID)(SyncBoth + 1));
    passiveGrabValidationResultSum += XChangeActivePointerGrab(
	    &x11wasm_browserDisplay.display, ExposureMask, None, CurrentTime);
    sawChangeActivePointerGrabBadValue =
	    (x11wasm_browserTestLastErrorCode == BadValue)
	    && (x11wasm_browserTestLastRequestCode
		    == X11_WASM_XREQ_CHANGE_ACTIVE_POINTER_GRAB)
	    && (x11wasm_browserTestLastResourceId == (XID)ExposureMask);
    passiveGrabValidationResultSum += XChangeActivePointerGrab(
	    &x11wasm_browserDisplay.display, 0, (Cursor)invalidWindow, CurrentTime);
    sawChangeActivePointerGrabBadCursor =
	    (x11wasm_browserTestLastErrorCode == BadCursor)
	    && (x11wasm_browserTestLastRequestCode
		    == X11_WASM_XREQ_CHANGE_ACTIVE_POINTER_GRAB)
	    && (x11wasm_browserTestLastResourceId == (XID)invalidWindow);
    invalidPointerMapLengthResult = XSetPointerMapping(&x11wasm_browserDisplay.display,
	    pointerMap, 4);
    sawPointerMapLengthBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
	    && (x11wasm_browserTestLastRequestCode
		    == X11_WASM_XREQ_SET_POINTER_MAPPING)
	    && (x11wasm_browserTestLastResourceId == (XID)4);
    duplicatePointerMapResult = XSetPointerMapping(&x11wasm_browserDisplay.display,
	    duplicatePointerMap, 5);
    sawPointerMapDuplicateBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
	    && (x11wasm_browserTestLastRequestCode
		    == X11_WASM_XREQ_SET_POINTER_MAPPING)
	    && (x11wasm_browserTestLastResourceId == (XID)Button2);
    duplicateModifierMap = XNewModifiermap(1);
    if (duplicateModifierMap != NULL) {
	duplicateModifierMap->modifiermap[ShiftMapIndex] =
		X11_WASM_KEYCODE_SHIFT;
	duplicateModifierMap->modifiermap[ControlMapIndex] =
		X11_WASM_KEYCODE_SHIFT;
	duplicateModifierMapResult = XSetModifierMapping(
		&x11wasm_browserDisplay.display, duplicateModifierMap);
	sawModifierMapDuplicateBadValue =
		(x11wasm_browserTestLastErrorCode == BadValue)
		&& (x11wasm_browserTestLastRequestCode
			== X11_WASM_XREQ_SET_MODIFIER_MAPPING)
		&& (x11wasm_browserTestLastResourceId
			== (XID)X11_WASM_KEYCODE_SHIFT);
	XFreeModifiermap(duplicateModifierMap);
	duplicateModifierMap = NULL;
    }
    bellValidationResult = XBell(&x11wasm_browserDisplay.display, 101);
    (void)XSetScreenSaver(&x11wasm_browserDisplay.display, -2, 30,
	    PreferBlanking, AllowExposures);
    (void)XForceScreenSaver(&x11wasm_browserDisplay.display, ScreenSaverActive + 1);
    if (configureWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, configureWindow);
    }
    if (inputOnlyParentWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, inputOnlyParentWindow);
    }
    if (validCursor != None) {
	(void)XFreeCursor(&x11wasm_browserDisplay.display, validCursor);
    }
    if (referenceGC != NULL) {
	(void)XFreeGC(&x11wasm_browserDisplay.display, referenceGC);
    }
    if (depthOneGC != NULL) {
	(void)XFreeGC(&x11wasm_browserDisplay.display, depthOneGC);
    }
    if (colorPixmap != None) {
	(void)XFreePixmap(&x11wasm_browserDisplay.display, colorPixmap);
    }
    if (depthOnePixmap != None) {
	(void)XFreePixmap(&x11wasm_browserDisplay.display, depthOnePixmap);
    }
    if (validColormap != None) {
	(void)XFreeColormap(&x11wasm_browserDisplay.display, validColormap);
    }
    if (validFont != None) {
	(void)XUnloadFont(&x11wasm_browserDisplay.display, validFont);
    }
    attributesResult = XGetWindowAttributes(&x11wasm_browserDisplay.display,
	    invalidWindow, &windowAttributes);
    geometryResult = XGetGeometry(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, &root, &x, &y, &width, &height,
	    &borderWidth, &depth);
    sawGeometryBadDrawable = (x11wasm_browserTestLastErrorCode == BadDrawable)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_GET_GEOMETRY)
	    && (x11wasm_browserTestLastResourceId == (XID)invalidWindow);
    translateSourceResult = XTranslateCoordinates(&x11wasm_browserDisplay.display,
	    invalidWindow, x11wasm_browserDisplay.rootWindow, 1, 2, &x, &y, &child);
    translateDestinationResult = XTranslateCoordinates(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, invalidWindow, 1, 2, &x, &y, &child);
    (void)XWarpPointer(&x11wasm_browserDisplay.display, invalidWindow, None,
	    0, 0, 0, 0, 1, 2);
    (void)XWarpPointer(&x11wasm_browserDisplay.display, None, invalidWindow,
	    0, 0, 0, 0, 1, 2);
    warpPointerSizeResult = XWarpPointer(&x11wasm_browserDisplay.display, None, None,
	    0, 0, (unsigned int)USHRT_MAX + 1U, 1, 1, 2);
    sawWarpPointerBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_WARP_POINTER);
    BrowserUpdatePointerState(x11wasm_browserDisplay.rootWindow, 4, 4, 0);
    (void)XWarpPointer(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    None, 10, 0, 0, 0, 100, 0);
    (void)XQueryPointer(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    &root, &child, &warpPointerZeroWidthX, &warpPointerZeroWidthY,
	    &x, &y, NULL);
    BrowserUpdatePointerState(x11wasm_browserDisplay.rootWindow, 4, 4, 0);
    (void)XWarpPointer(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    None, 0, 10, 0, 0, 0, 100);
    (void)XQueryPointer(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    &root, &child, &warpPointerZeroHeightX,
	    &warpPointerZeroHeightY, &x, &y, NULL);
    queryPointerResult = XQueryPointer(&x11wasm_browserDisplay.display,
	    invalidWindow, &root, &child, &x, &y, &x, &y, NULL);
    clearAreaExposuresResult = XClearArea(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 1, 1, 2);
    clearAreaSizeResult = XClearArea(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0,
	    (unsigned int)USHRT_MAX + 1U, 1, False);
    sawClearAreaBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_CLEAR_AREA);
    event.type = LASTEvent + 1;
    invalidSendEventTypeResult = XSendEvent(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, False, KeyPressMask, &event);
    event.type = KeyPress;
    sendEventPropagateResult = XSendEvent(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 2, KeyPressMask, &event);
    sendEventResult = XSendEvent(&x11wasm_browserDisplay.display, invalidWindow,
	    False, KeyPressMask, &event);
    invalidInternAtomResult = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_INVALID_BOOL_ATOM", 2);
    validSelection = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_TEST_SELECTION", False);
    validProperty = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_TEST_PROPERTY", False);
    changePixmapPropertyResult = !Success;
    getPixmapPropertyResult = !BadWindow;
    deletePixmapPropertyResult = !Success;
    queryPixmapResult = !False;
    propertyPixmap = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 1, 1,
	    (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)));
    if (propertyPixmap != None) {
	changePixmapPropertyResult = XChangeProperty(&x11wasm_browserDisplay.display,
		(Window)propertyPixmap, validProperty, XA_STRING, 8,
		PropModeReplace, value, 1);
	getPixmapPropertyResult = XGetWindowProperty(&x11wasm_browserDisplay.display,
		(Window)propertyPixmap, validProperty, 0, 1, False,
		AnyPropertyType, NULL, NULL, NULL, NULL, NULL);
	deletePixmapPropertyResult = XDeleteProperty(&x11wasm_browserDisplay.display,
		(Window)propertyPixmap, validProperty);
	queryPixmapResult = XQueryTree(&x11wasm_browserDisplay.display,
		(Window)propertyPixmap, NULL, NULL, NULL, NULL);
	(void)XFreePixmap(&x11wasm_browserDisplay.display, propertyPixmap);
    }
    invalidSelectionOwnerResult = XGetSelectionOwner(&x11wasm_browserDisplay.display,
	    invalidAtom);
    selectionValidationResultSum = XSetSelectionOwner(&x11wasm_browserDisplay.display,
	    invalidAtom, x11wasm_browserDisplay.rootWindow, CurrentTime);
    selectionValidationResultSum += XSetSelectionOwner(&x11wasm_browserDisplay.display,
	    validSelection, invalidWindow, CurrentTime);
    selectionValidationResultSum += XConvertSelection(&x11wasm_browserDisplay.display,
	    invalidAtom, XA_STRING, validProperty, x11wasm_browserDisplay.rootWindow,
	    CurrentTime);
    selectionValidationResultSum += XConvertSelection(&x11wasm_browserDisplay.display,
	    validSelection, invalidAtom, validProperty, x11wasm_browserDisplay.rootWindow,
	    CurrentTime);
    selectionValidationResultSum += XConvertSelection(&x11wasm_browserDisplay.display,
	    validSelection, XA_STRING, invalidAtom, x11wasm_browserDisplay.rootWindow,
	    CurrentTime);
    selectionValidationResultSum += XConvertSelection(&x11wasm_browserDisplay.display,
	    validSelection, XA_STRING, validProperty, invalidWindow,
	    CurrentTime);
    propertyValidationResultSum = XChangeProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, None, XA_STRING, 8, PropModeReplace,
	    value, 1);
    propertyValidationResultSum += XChangeProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, validProperty, invalidAtom, 8,
	    PropModeReplace, value, 1);
    propertyValidationResultSum += XChangeProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, validProperty, XA_STRING, 7,
	    PropModeReplace, value, 1);
    propertyValidationResultSum += XChangeProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, validProperty, XA_STRING, 8, 99,
	    value, 1);
    propertyValidationResultSum += XChangeProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, validProperty, XA_STRING, 32,
	    PropModeReplace, value, INT_MAX);
    propertyValidationResultSum += XChangeProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, validProperty, XA_STRING, 8,
	    PropModeReplace, value, 1);
    propertyValidationResultSum += XChangeProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, validProperty, XA_ATOM, 32,
	    PropModeAppend, (const unsigned char *)&atomPropertyValue, 1);
    largeLengthGetResult = XGetWindowProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, validProperty, 0, LONG_MAX, False,
	    AnyPropertyType, &largeLengthActualType, &largeLengthActualFormat,
	    &largeLengthItemCount, &largeLengthBytesAfter,
	    &largeLengthPropertyData);
    largeLengthGetOk = (largeLengthGetResult == Success)
	    && (largeLengthActualType == XA_STRING)
	    && (largeLengthActualFormat == 8)
	    && (largeLengthItemCount == 1)
	    && (largeLengthBytesAfter == 0)
	    && (largeLengthPropertyData != NULL)
	    && (largeLengthPropertyData[0] == 'x');
    if (largeLengthPropertyData != NULL) {
	XFree(largeLengthPropertyData);
	largeLengthPropertyData = NULL;
    }
    getLargeOffsetResult = XGetWindowProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, validProperty, 1, 1, False,
	    AnyPropertyType, NULL, NULL, NULL, NULL, NULL);
    rotateErrorAtoms[0] = validProperty;
    rotateErrorAtoms[1] = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_MISSING_ROTATE_PROPERTY", False);
    rotateWindowValidationResultSum = XRotateWindowProperties(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    rotateErrorAtoms, 2, 1);
    sawRotateWindowBadMatch = (x11wasm_browserTestLastErrorCode == BadMatch)
	    && (x11wasm_browserTestLastRequestCode
		    == X11_WASM_XREQ_ROTATE_PROPERTIES)
	    && (x11wasm_browserTestLastResourceId == (XID)rotateErrorAtoms[1]);
    rotateErrorAtoms[1] = validProperty;
    rotateWindowValidationResultSum += XRotateWindowProperties(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    rotateErrorAtoms, 2, 1);
    sawRotateWindowDuplicateBadMatch =
	    (x11wasm_browserTestLastErrorCode == BadMatch)
	    && (x11wasm_browserTestLastRequestCode
		    == X11_WASM_XREQ_ROTATE_PROPERTIES)
	    && (x11wasm_browserTestLastResourceId == (XID)validProperty);
    cutBufferErrorCount = x11wasm_browserTestXErrorCount;
    storeBufferValidationResult = XStoreBuffer(&x11wasm_browserDisplay.display,
	    "invalid", 7, 8);
    sawStoreBufferNoError = x11wasm_browserTestXErrorCount == cutBufferErrorCount;
    invalidFetchBuffer = XFetchBuffer(&x11wasm_browserDisplay.display,
	    &invalidFetchBufferLength, 8);
    sawFetchBufferNoError = (invalidFetchBuffer == NULL)
	    && (invalidFetchBufferLength == 0)
	    && (x11wasm_browserTestXErrorCount == cutBufferErrorCount);
    if (invalidFetchBuffer != NULL) {
	XFree(invalidFetchBuffer);
	invalidFetchBuffer = NULL;
    }
    propertyValidationResultSum += XChangeProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, BrowserWmProtocolsAtom(), XA_ATOM, 32,
	    PropModeReplace, (const unsigned char *)&invalidAtom, 1);
    propertyValidationResultSum += XDeleteProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, BrowserWmProtocolsAtom());
    propertyValidationResultSum += XDeleteProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, validProperty);
    propertyValidationResultSum += XDeleteProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, invalidAtom);
    propertyValidationResultSum += XSetIconSizes(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, NULL, -1);
    propertyValidationResultSum += XSetIconSizes(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, NULL, 1);
    propertyValidationResultSum += XSetIconSizes(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, &oversizedIconSize, INT_MAX);
    XSetRGBColormaps(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    NULL, -1, validProperty);
    XSetRGBColormaps(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    NULL, 1, validProperty);
    XSetRGBColormaps(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    &oversizedStandardColormap, INT_MAX, validProperty);
    invalidWMColormapCountResult = XSetWMColormapWindows(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, NULL, -1);
    invalidWMColormapListResult = XSetWMColormapWindows(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, NULL, 1);
    getInvalidAtomResult = XGetWindowProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, invalidAtom, 0, 1, False,
	    AnyPropertyType, NULL, NULL, NULL, NULL, NULL);
    getNegativeOffsetResult = XGetWindowProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, validProperty, -1, 1, False,
	    AnyPropertyType, NULL, NULL, NULL, NULL, NULL);
    getNegativeLengthResult = XGetWindowProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, validProperty, 0, -1, False,
	    AnyPropertyType, NULL, NULL, NULL, NULL, NULL);
    getDeletePropertyResult = XGetWindowProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, validProperty, 0, 1, 2,
	    AnyPropertyType, NULL, NULL, NULL, NULL, NULL);
    invalidAtomName = XGetAtomName(&x11wasm_browserDisplay.display, invalidAtom);
    invalidAtomNamesResult = XGetAtomNames(&x11wasm_browserDisplay.display,
	    invalidAtomList, 2, invalidAtomNames);
    result = XQueryTree(&x11wasm_browserDisplay.display, invalidWindow, NULL, NULL,
	    NULL, NULL);
    (void)XChangeProperty(&x11wasm_browserDisplay.display, invalidWindow, XA_WM_NAME,
	    XA_STRING, 8, PropModeReplace, value, 1);
    getResult = XGetWindowProperty(&x11wasm_browserDisplay.display, invalidWindow,
	    XA_WM_NAME, 0, 1, False, AnyPropertyType, &actualType,
	    &actualFormat, &itemCount, &bytesAfter, &propertyData);
    (void)XDeleteProperty(&x11wasm_browserDisplay.display, invalidWindow, XA_WM_NAME);
    (void)XMapWindow(&x11wasm_browserDisplay.display, invalidWindow);
    (void)XUnmapWindow(&x11wasm_browserDisplay.display, invalidWindow);
    (void)XConfigureWindow(&x11wasm_browserDisplay.display, invalidWindow,
	    CWX | CWY, &changes);
    (void)XChangeWindowAttributes(&x11wasm_browserDisplay.display, invalidWindow,
	    CWEventMask, &attributes);
    (void)XSelectInput(&x11wasm_browserDisplay.display, invalidWindow,
	    ExposureMask);
    (void)XRaiseWindow(&x11wasm_browserDisplay.display, invalidWindow);
    (void)XLowerWindow(&x11wasm_browserDisplay.display, invalidWindow);
    (void)XReparentWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, invalidWindow, 0, 0);
    (void)XReparentWindow(&x11wasm_browserDisplay.display, invalidWindow,
	    x11wasm_browserDisplay.rootWindow, 0, 0);
    (void)XClearArea(&x11wasm_browserDisplay.display, invalidWindow, 0, 0, 1, 1,
	    False);
    (void)XDestroyWindow(&x11wasm_browserDisplay.display, invalidWindow);
    (void)XSetErrorHandler(oldHandler);

    if (result != False) {
	return 0;
    }
    if ((attributesResult != False) || (geometryResult != False)
	    || (translateSourceResult != False)
	    || (translateDestinationResult != False)
	    || (warpPointerSizeResult != Success)
	    || (queryPointerResult != False)
	    || (clearAreaExposuresResult != Success)
	    || (clearAreaSizeResult != Success)
	    || (invalidSendEventTypeResult != True)
	    || (sendEventPropagateResult != True)
	    || (sendEventResult != True)
	    || (invalidInternAtomResult != None)
	    || (validSelection == None)
	    || (invalidSelectionOwnerResult != None)
	    || (selectionValidationResultSum != Success)
	    || (createPixmapResult != None)
	    || (invalidCreatePixmapWidthResult != None)
	    || (invalidCreatePixmapHeightResult != None)
	    || (invalidCreatePixmapSizeResult != None)
	    || (invalidCreatePixmapDepthResult != None)
	    || (freePixmapResult != Success)
	    || (createGCResult != NULL)
	    || (getImageResult != NULL)
	    || (invalidFormatGetImageResult != NULL)
	    || (xyBitmapGetImageResult != NULL)
	    || (oversizeGetImageResult != NULL)
	    || (outOfBoundsGetImageResult != NULL)
	    || (getSubImageDepthMismatchResult != NULL)
	    || !sawGetSubImageBadMatch
	    || (unviewableGetImageResult != NULL)
	    || (putImageResult != Success)
	    || (invalidFormatPutImageResult != Success)
	    || (depthMismatchPutImageResult != Success)
	    || (copyAreaSourceResult != Success)
	    || (copyAreaTargetResult != Success)
	    || (copyAreaSizeResult != Success)
	    || (copyPlaneSourceResult != Success)
	    || (copyPlaneTargetResult != Success)
	    || (copyPlaneSizeResult != Success)
	    || (copyPlaneZeroPlaneResult != Success)
	    || (copyPlaneMultiplePlaneResult != Success)
	    || (copyPlaneOutOfRangePlaneResult != Success)
	    || !sawCopyPlaneZeroBadValue
	    || !sawCopyPlaneMultipleBadValue
	    || !sawCopyPlaneOutOfRangeBadValue
	    || (drawResultSum != Success)
	    || (drawValueValidationResultSum != Success)
	    || (defaultGContext == None)
	    || (XGContextFromGC(NULL) != None)
	    || (XGContextFromGC(invalidGC) != None)
	    || (temporaryGC == NULL)
	    || (temporaryGContext != nextTemporaryGContext)
	    || (temporaryGContext == defaultGContext)
	    || (freeTemporaryGCResult != Success)
	    || (gcResultSum != Success)
	    || (getGCValuesInvalidResult != False)
	    || (queryTextExtentsResultSum != Success)
	    || !sawQueryTextExtentsBadFont
	    || !sawQueryTextExtents16BadFont
	    || (validFont == None)
	    || (validCursor == None)
	    || (colorPixmap == None)
	    || (invalidPixmapCursorResult != None)
	    || (badMatchCursorResult != None)
	    || (invalidGlyphFontCursorResult != None)
	    || (invalidGlyphValueCursorResult != None)
	    || (cursorResultSum != Success)
	    || (depthOnePixmap == None)
	    || (validColormap == None)
	    || (createInvalidValueGCResult != NULL)
	    || (createInvalidMaskGCResult != NULL)
	    || (referenceGC == NULL)
	    || (depthOneGC == NULL)
	    || (copyAreaDepthMismatchResult != Success)
	    || (drawGCDepthMismatchResult != Success)
	    || (copyPlaneGCDepthMismatchResult != Success)
	    || (putImageGCDepthMismatchResult != Success)
	    || !sawDrawGCDepthBadMatch
	    || !sawCopyPlaneGCDepthBadMatch
	    || !sawPutImageGCDepthBadMatch
	    || (gcReferenceResultSum != Success)
	    || (invalidDrawGCResultSum != Success)
	    || (invalidCreateWindowResult != None)
	    || (invalidCreateSizeResult != None)
	    || (invalidCreateLargeWindowResult != None)
	    || (invalidCreateSimpleWindowResult != None)
	    || (invalidCreateDepthWindowResult != None)
	    || (invalidCreateVisualWindowResult != None)
	    || (inputOnlyParentWindow == None)
	    || (invalidCreateParentClassWindowResult != None)
	    || (invalidCreateAttributeMaskWindowResult != None)
	    || (invalidCreateColormapResult != None)
	    || (invalidVisualColormapResult != None)
	    || (invalidFreeColormapResult != Success)
	    || (invalidAllocColorResult != False)
	    || (invalidAllocNamedColorResult != False)
	    || (invalidAllocColorCellsResult != False)
	    || (invalidAllocColorPlanesResult != False)
	    || (invalidLookupColorResult != False)
	    || (invalidQueryColorResult != Success)
	    || (invalidQueryColorsResultSum != Success)
	    || (invalidFreeColorsResult != Success)
	    || (invalidFreeColorsListResultSum != Success)
	    || (validRootPixmapResultSum != Success)
	    || (rootPixmapErrorCount != 0)
	    || (invalidWindowAttributeResultSum != Success)
	    || (configureValidationResultSum != Success)
	    || (reparentInputOnlyResult != Success)
	    || !sawReparentInputOnlyBadMatch
	    || (reconfigureValidResult != True)
	    || (reconfigureInvalidScreenResult != False)
	    || (iconifyValidResult != True)
	    || (iconifyInvalidScreenResult != False)
	    || (withdrawValidResult != True)
	    || (withdrawInvalidScreenResult != False)
	    || (focusValidationResultSum != Success)
	    || (focusAfterValidation != focusBeforeValidation)
	    || (revertAfterValidation != revertBeforeValidation)
	    || (grabKeyboardModeResult != GrabSuccess)
	    || (grabKeyboardOwnerEventsResult != GrabSuccess)
	    || (grabKeyboardWindowResult != GrabSuccess)
	    || (grabPointerModeResult != GrabSuccess)
	    || (grabPointerOwnerEventsResult != GrabSuccess)
	    || (grabPointerEventMaskResult != GrabSuccess)
	    || (grabPointerWindowResult != GrabSuccess)
	    || (grabPointerConfineResult != GrabSuccess)
	    || (grabPointerCursorResult != GrabSuccess)
	    || (passiveGrabValidationResultSum != Success)
	    || !sawGrabButtonBadValue
	    || !sawGrabButtonBadWindow
	    || !sawGrabKeyBadValue
	    || !sawUngrabKeyBadWindow
	    || !sawAllowEventsBadValue
	    || !sawChangeActivePointerGrabBadValue
	    || !sawChangeActivePointerGrabBadCursor
	    || !sawRecolorCursorBadCursor
	    || (invalidSetFontPathResult != Success)
	    || !sawSetFontPathBadValue
	    || (invalidPointerMapLengthResult != MappingSuccess)
	    || (duplicatePointerMapResult != MappingSuccess)
	    || !sawPointerMapLengthBadValue
	    || !sawPointerMapDuplicateBadValue
	    || (duplicateModifierMapResult != MappingFailed)
	    || !sawModifierMapDuplicateBadValue
	    || (bellValidationResult != Success)
	    || (validProperty == None)
	    || (propertyPixmap == None)
	    || (changePixmapPropertyResult != Success)
	    || (getPixmapPropertyResult != BadWindow)
	    || (deletePixmapPropertyResult != Success)
	    || (queryPixmapResult != False)
	    || (propertyValidationResultSum != Success)
	    || !largeLengthGetOk
	    || (invalidWMColormapCountResult != False)
	    || (invalidWMColormapListResult != False)
	    || (getInvalidAtomResult != BadAtom)
	    || (getNegativeOffsetResult != BadValue)
	    || (getNegativeLengthResult != Success)
	    || (getLargeOffsetResult != BadValue)
	    || (getDeletePropertyResult != BadValue)
	    || (rotateWindowValidationResultSum != Success)
	    || !sawRotateWindowBadMatch
	    || !sawRotateWindowDuplicateBadMatch
	    || (storeBufferValidationResult != Success)
	    || !sawStoreBufferNoError
	    || !sawFetchBufferNoError
	    || (invalidAtomName != NULL)
	    || (invalidAtomNamesResult != False)
	    || (invalidAtomNames[0] != NULL)
	    || (invalidAtomNames[1] != NULL)
	    || !sawGeometryBadDrawable
	    || !sawWarpPointerBadValue
	    || (warpPointerZeroWidthX != 4)
	    || (warpPointerZeroWidthY != 4)
	    || (warpPointerZeroHeightX != 4)
	    || (warpPointerZeroHeightY != 4)
	    || !sawClearAreaBadValue
	    || !sawConfigureBadMatch
	    || !sawReconfigureBadValue
	    || !sawIconifyBadValue
	    || !sawWithdrawBadValue) {
	return 0;
    }
    if ((getResult != BadWindow) || (propertyData != NULL)
	    || (actualType != None) || (actualFormat != 0)
	    || (itemCount != 0) || (bytesAfter != 0)) {
	return 0;
    }
    expectedRequestCodeSum =
	    X11_WASM_XREQ_CREATE_PIXMAP
	    + X11_WASM_XREQ_CREATE_PIXMAP
	    + X11_WASM_XREQ_CREATE_PIXMAP
	    + X11_WASM_XREQ_CREATE_PIXMAP
	    + X11_WASM_XREQ_CREATE_PIXMAP
	    + X11_WASM_XREQ_FREE_PIXMAP
	    + X11_WASM_XREQ_CREATE_GC
	    + X11_WASM_XREQ_GET_IMAGE
	    + X11_WASM_XREQ_GET_IMAGE
	    + X11_WASM_XREQ_GET_IMAGE
	    + X11_WASM_XREQ_GET_IMAGE
	    + X11_WASM_XREQ_GET_IMAGE
	    + X11_WASM_XREQ_GET_IMAGE
	    + X11_WASM_XREQ_PUT_IMAGE
	    + X11_WASM_XREQ_PUT_IMAGE
	    + X11_WASM_XREQ_PUT_IMAGE
	    + X11_WASM_XREQ_PUT_IMAGE
	    + X11_WASM_XREQ_COPY_AREA
	    + X11_WASM_XREQ_COPY_AREA
	    + X11_WASM_XREQ_COPY_AREA
	    + X11_WASM_XREQ_COPY_PLANE
	    + X11_WASM_XREQ_COPY_PLANE
	    + X11_WASM_XREQ_COPY_PLANE
	    + X11_WASM_XREQ_COPY_PLANE
	    + X11_WASM_XREQ_COPY_PLANE
	    + X11_WASM_XREQ_COPY_PLANE
	    + X11_WASM_XREQ_POLY_POINT
	    + X11_WASM_XREQ_POLY_LINE
	    + X11_WASM_XREQ_POLY_SEGMENT
	    + X11_WASM_XREQ_POLY_RECTANGLE
	    + X11_WASM_XREQ_POLY_ARC
	    + X11_WASM_XREQ_FILL_POLY
	    + X11_WASM_XREQ_POLY_FILL_RECTANGLE
	    + X11_WASM_XREQ_POLY_FILL_ARC
	    + X11_WASM_XREQ_POLY_TEXT_8
	    + X11_WASM_XREQ_POLY_TEXT_16
	    + X11_WASM_XREQ_POLY_TEXT_8
	    + X11_WASM_XREQ_POLY_TEXT_16
	    + X11_WASM_XREQ_IMAGE_TEXT_8
	    + X11_WASM_XREQ_IMAGE_TEXT_16
	    + X11_WASM_XREQ_QUERY_TEXT_EXTENTS
	    + X11_WASM_XREQ_QUERY_TEXT_EXTENTS
	    + X11_WASM_XREQ_POLY_LINE
	    + X11_WASM_XREQ_POLY_POINT
	    + X11_WASM_XREQ_FILL_POLY
	    + X11_WASM_XREQ_FILL_POLY
	    + X11_WASM_XREQ_POLY_RECTANGLE
	    + X11_WASM_XREQ_POLY_ARC
	    + X11_WASM_XREQ_POLY_FILL_RECTANGLE
	    + X11_WASM_XREQ_POLY_FILL_ARC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_COPY_GC
	    + X11_WASM_XREQ_COPY_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_SET_DASHES
	    + X11_WASM_XREQ_SET_CLIP_RECTANGLES
	    + X11_WASM_XREQ_SET_CLIP_RECTANGLES
	    + X11_WASM_XREQ_FREE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CREATE_CURSOR
	    + X11_WASM_XREQ_CREATE_CURSOR
	    + X11_WASM_XREQ_CREATE_GLYPH_CURSOR
	    + X11_WASM_XREQ_CREATE_GLYPH_CURSOR
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_FREE_CURSOR
	    + X11_WASM_XREQ_RECOLOR_CURSOR
	    + X11_WASM_XREQ_CLOSE_FONT
	    + X11_WASM_XREQ_SET_FONT_PATH
	    + X11_WASM_XREQ_CREATE_GC
	    + X11_WASM_XREQ_CREATE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_COPY_AREA
	    + X11_WASM_XREQ_POLY_POINT
	    + X11_WASM_XREQ_COPY_PLANE
	    + X11_WASM_XREQ_PUT_IMAGE
	    + X11_WASM_XREQ_COPY_GC
	    + X11_WASM_XREQ_COPY_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_SET_DASHES
	    + X11_WASM_XREQ_SET_DASHES
	    + X11_WASM_XREQ_SET_DASHES
	    + X11_WASM_XREQ_SET_CLIP_RECTANGLES
	    + X11_WASM_XREQ_SET_CLIP_RECTANGLES
	    + X11_WASM_XREQ_SET_CLIP_RECTANGLES
	    + X11_WASM_XREQ_POLY_POINT
	    + X11_WASM_XREQ_COPY_AREA
	    + X11_WASM_XREQ_PUT_IMAGE
	    + X11_WASM_XREQ_POLY_TEXT_8
	    + X11_WASM_XREQ_IMAGE_TEXT_8
	    + X11_WASM_XREQ_IMAGE_TEXT_16
	    + X11_WASM_XREQ_CREATE_WINDOW
	    + X11_WASM_XREQ_CREATE_WINDOW
	    + X11_WASM_XREQ_CREATE_WINDOW
	    + X11_WASM_XREQ_CREATE_WINDOW
	    + X11_WASM_XREQ_CREATE_WINDOW
	    + X11_WASM_XREQ_CREATE_WINDOW
	    + X11_WASM_XREQ_CREATE_WINDOW
	    + X11_WASM_XREQ_CREATE_WINDOW
	    + X11_WASM_XREQ_CREATE_COLORMAP
	    + X11_WASM_XREQ_CREATE_COLORMAP
	    + X11_WASM_XREQ_FREE_COLORMAP
	    + X11_WASM_XREQ_ALLOC_COLOR
	    + X11_WASM_XREQ_ALLOC_NAMED_COLOR
	    + X11_WASM_XREQ_ALLOC_COLOR_CELLS
	    + X11_WASM_XREQ_ALLOC_COLOR_PLANES
	    + X11_WASM_XREQ_LOOKUP_COLOR
	    + X11_WASM_XREQ_QUERY_COLORS
	    + X11_WASM_XREQ_QUERY_COLORS
	    + X11_WASM_XREQ_QUERY_COLORS
	    + X11_WASM_XREQ_FREE_COLORS
	    + X11_WASM_XREQ_FREE_COLORS
	    + X11_WASM_XREQ_FREE_COLORS
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_REPARENT_WINDOW
	    + X11_WASM_XREQ_UNMAP_WINDOW
	    + X11_WASM_XREQ_UNMAP_WINDOW
	    + X11_WASM_XREQ_GET_IMAGE
	    + X11_WASM_XREQ_SET_INPUT_FOCUS
	    + X11_WASM_XREQ_SET_INPUT_FOCUS
	    + X11_WASM_XREQ_SET_INPUT_FOCUS
	    + X11_WASM_XREQ_GRAB_KEYBOARD
	    + X11_WASM_XREQ_GRAB_KEYBOARD
	    + X11_WASM_XREQ_GRAB_KEYBOARD
	    + X11_WASM_XREQ_GRAB_POINTER
	    + X11_WASM_XREQ_GRAB_POINTER
	    + X11_WASM_XREQ_GRAB_POINTER
	    + X11_WASM_XREQ_GRAB_POINTER
	    + X11_WASM_XREQ_GRAB_POINTER
	    + X11_WASM_XREQ_GRAB_POINTER
	    + X11_WASM_XREQ_GRAB_BUTTON
	    + X11_WASM_XREQ_GRAB_BUTTON
	    + X11_WASM_XREQ_GRAB_KEY
	    + X11_WASM_XREQ_UNGRAB_KEY
	    + X11_WASM_XREQ_ALLOW_EVENTS
	    + X11_WASM_XREQ_CHANGE_ACTIVE_POINTER_GRAB
	    + X11_WASM_XREQ_CHANGE_ACTIVE_POINTER_GRAB
	    + X11_WASM_XREQ_SET_POINTER_MAPPING
	    + X11_WASM_XREQ_SET_POINTER_MAPPING
	    + X11_WASM_XREQ_SET_MODIFIER_MAPPING
	    + X11_WASM_XREQ_BELL
	    + X11_WASM_XREQ_SET_SCREEN_SAVER
	    + X11_WASM_XREQ_FORCE_SCREEN_SAVER
	    + X11_WASM_XREQ_GET_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_GET_GEOMETRY
	    + X11_WASM_XREQ_TRANSLATE_COORDINATES
	    + X11_WASM_XREQ_TRANSLATE_COORDINATES
	    + X11_WASM_XREQ_WARP_POINTER
	    + X11_WASM_XREQ_WARP_POINTER
	    + X11_WASM_XREQ_WARP_POINTER
	    + X11_WASM_XREQ_QUERY_POINTER
	    + X11_WASM_XREQ_CLEAR_AREA
	    + X11_WASM_XREQ_CLEAR_AREA
	    + X11_WASM_XREQ_SEND_EVENT
	    + X11_WASM_XREQ_SEND_EVENT
	    + X11_WASM_XREQ_SEND_EVENT
	    + X11_WASM_XREQ_INTERN_ATOM
	    + X11_WASM_XREQ_GET_SELECTION_OWNER
	    + X11_WASM_XREQ_SET_SELECTION_OWNER
	    + X11_WASM_XREQ_SET_SELECTION_OWNER
	    + X11_WASM_XREQ_CONVERT_SELECTION
	    + X11_WASM_XREQ_CONVERT_SELECTION
	    + X11_WASM_XREQ_CONVERT_SELECTION
	    + X11_WASM_XREQ_CONVERT_SELECTION
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_GET_PROPERTY
	    + X11_WASM_XREQ_DELETE_PROPERTY
	    + X11_WASM_XREQ_QUERY_TREE
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_DELETE_PROPERTY
	    + X11_WASM_XREQ_GET_PROPERTY
	    + X11_WASM_XREQ_ROTATE_PROPERTIES
	    + X11_WASM_XREQ_ROTATE_PROPERTIES
	    + X11_WASM_XREQ_GET_PROPERTY
	    + X11_WASM_XREQ_GET_PROPERTY
	    + X11_WASM_XREQ_GET_PROPERTY
	    + X11_WASM_XREQ_GET_ATOM_NAME
	    + X11_WASM_XREQ_GET_ATOM_NAME
	    + X11_WASM_XREQ_QUERY_TREE
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_GET_PROPERTY
	    + X11_WASM_XREQ_DELETE_PROPERTY
	    + X11_WASM_XREQ_MAP_WINDOW
	    + X11_WASM_XREQ_UNMAP_WINDOW
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_REPARENT_WINDOW
	    + X11_WASM_XREQ_REPARENT_WINDOW
	    + X11_WASM_XREQ_CLEAR_AREA
	    + X11_WASM_XREQ_DESTROY_WINDOW;
    expectedRequestCodeMask =
	    (1ULL << X11_WASM_XREQ_CREATE_WINDOW)
	    | (1ULL << X11_WASM_XREQ_CREATE_PIXMAP)
	    | (1ULL << X11_WASM_XREQ_FREE_PIXMAP)
	    | (1ULL << X11_WASM_XREQ_CREATE_GC)
	    | (1ULL << X11_WASM_XREQ_COPY_AREA)
	    | (1ULL << X11_WASM_XREQ_COPY_PLANE)
	    | (1ULL << X11_WASM_XREQ_CHANGE_GC)
	    | (1ULL << X11_WASM_XREQ_COPY_GC)
	    | (1ULL << X11_WASM_XREQ_SET_DASHES)
	    | (1ULL << X11_WASM_XREQ_SET_CLIP_RECTANGLES)
	    | (1ULL << X11_WASM_XREQ_FREE_GC)
	    | (1ULL << X11_WASM_XREQ_CLOSE_FONT)
	    | (1ULL << X11_WASM_XREQ_QUERY_TEXT_EXTENTS)
	    | (1ULL << X11_WASM_XREQ_SET_FONT_PATH)
	    | (1ULL << X11_WASM_XREQ_GET_WINDOW_ATTRIBUTES)
	    | (1ULL << X11_WASM_XREQ_GET_GEOMETRY)
	    | (1ULL << X11_WASM_XREQ_TRANSLATE_COORDINATES)
	    | (1ULL << X11_WASM_XREQ_WARP_POINTER)
	    | (1ULL << X11_WASM_XREQ_SET_INPUT_FOCUS)
	    | (1ULL << X11_WASM_XREQ_GRAB_POINTER)
	    | (1ULL << X11_WASM_XREQ_GRAB_KEYBOARD)
	    | (1ULL << X11_WASM_XREQ_GRAB_BUTTON)
	    | (1ULL << X11_WASM_XREQ_GRAB_KEY)
	    | (1ULL << X11_WASM_XREQ_UNGRAB_KEY)
	    | (1ULL << X11_WASM_XREQ_ALLOW_EVENTS)
	    | (1ULL << X11_WASM_XREQ_CHANGE_ACTIVE_POINTER_GRAB)
	    | (1ULL << X11_WASM_XREQ_QUERY_POINTER)
	    | (1ULL << X11_WASM_XREQ_SEND_EVENT)
	    | (1ULL << X11_WASM_XREQ_SET_SELECTION_OWNER)
	    | (1ULL << X11_WASM_XREQ_GET_SELECTION_OWNER)
	    | (1ULL << X11_WASM_XREQ_CONVERT_SELECTION)
	    | (1ULL << X11_WASM_XREQ_QUERY_TREE)
	    | (1ULL << X11_WASM_XREQ_INTERN_ATOM)
	    | (1ULL << X11_WASM_XREQ_GET_ATOM_NAME)
	    | (1ULL << X11_WASM_XREQ_CHANGE_PROPERTY)
	    | (1ULL << X11_WASM_XREQ_GET_PROPERTY)
	    | (1ULL << X11_WASM_XREQ_DELETE_PROPERTY)
	    | (1ULL << X11_WASM_XREQ_MAP_WINDOW)
	    | (1ULL << X11_WASM_XREQ_UNMAP_WINDOW)
	    | (1ULL << X11_WASM_XREQ_CONFIGURE_WINDOW)
	    | (1ULL << X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES)
	    | (1ULL << X11_WASM_XREQ_REPARENT_WINDOW)
	    | (1ULL << X11_WASM_XREQ_CLEAR_AREA)
	    | (1ULL << X11_WASM_XREQ_DESTROY_WINDOW);
    if ((x11wasm_browserTestXErrorCount != 249)
	    || (x11wasm_browserTestLastErrorCode != BadWindow)
	    || (x11wasm_browserTestLastRequestCode != X11_WASM_XREQ_DESTROY_WINDOW)
	    || (x11wasm_browserTestLastResourceId != (XID)invalidWindow)
	    || (x11wasm_browserTestRequestCodeSum != expectedRequestCodeSum)
	    || (x11wasm_browserTestRequestCodeMask != expectedRequestCodeMask)) {
	return 0;
    }
    return 1;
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

int
XFree(
    void *data)
{
    if (data != NULL) {
	ckfree(data);
    }
    return Success;
}
