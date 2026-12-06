#include "XlibInt.h"

EMSCRIPTEN_KEEPALIVE int
X11WasmTestXICLookupFocus(void)
{
    char buffer[8];
    char *savedLocaleModifiers = NULL;
    const char *currentLocale = NULL;
    int result = 0;
    int lookupLength;
    KeySym lookupSym;
    Status lookupStatus;
    wchar_t wideBuffer[4];
    char *resetMb = NULL;
    char *resetUtf8 = NULL;
    wchar_t *resetWide = NULL;
    const char *utf8Preedit = "compose \xe3\x81\x82";
    const char *mbPreedit = "compose mb";
    const char *widePreedit = "wide \xe3\x81\x84";
    XIC inputContext = NULL;
    XIM inputMethod = NULL;
    XKeyPressedEvent lookupEvent;

    BrowserInitDisplay();
    currentLocale = setlocale(LC_CTYPE, NULL);
    if (currentLocale == NULL) {
	currentLocale = "C";
    }
    savedLocaleModifiers = (x11wasm_localeModifiers != NULL)
	    ? BrowserDupString(x11wasm_localeModifiers) : NULL;
    (void)XSetLocaleModifiers("@im=x11wasm");
    inputMethod = XOpenIM(&x11wasm_browserDisplay.display, NULL, NULL, NULL);
    if (inputMethod == NULL) {
	goto cleanup;
    }
    if ((XDisplayOfIM(inputMethod) != &x11wasm_browserDisplay.display)
	    || (XDisplayOfIM(NULL) != NULL)
	    || (XLocaleOfIM(inputMethod) == NULL)
	    || (strcmp(XLocaleOfIM(inputMethod), currentLocale) != 0)
	    || (XLocaleOfIM(NULL) != NULL)) {
	goto cleanup;
    }
    inputContext = XCreateIC(inputMethod,
	    XNInputStyle, XIMPreeditNothing | XIMStatusNothing,
	    XNClientWindow, x11wasm_browserDisplay.rootWindow,
	    XNFocusWindow, x11wasm_browserDisplay.rootWindow,
	    NULL);
    if (inputContext == NULL) {
	goto cleanup;
    }
    if ((XIMOfIC(inputContext) != inputMethod) || (XIMOfIC(NULL) != NULL)
	    || (XmbResetIC(inputContext) != NULL)
	    || (Xutf8ResetIC(inputContext) != NULL)
	    || (XwcResetIC(inputContext) != NULL)) {
	goto cleanup;
    }
    memset(&lookupEvent, 0, sizeof(lookupEvent));
    lookupEvent.type = KeyPress;
    lookupEvent.display = &x11wasm_browserDisplay.display;
    lookupEvent.window = x11wasm_browserDisplay.rootWindow;
    lookupEvent.keycode = BrowserKeycodeFromKeySym(XK_a);

    lookupSym = NoSymbol;
    lookupStatus = 0;
    lookupLength = Xutf8LookupString(inputContext, &lookupEvent, buffer,
	    (int)sizeof(buffer), &lookupSym, &lookupStatus);
    if ((lookupLength != 1) || (lookupStatus != XLookupBoth)
	    || (lookupSym != XK_a) || (buffer[0] != 'a')) {
	goto cleanup;
    }
    lookupSym = NoSymbol;
    lookupStatus = 0;
    lookupLength = XwcLookupString(inputContext, &lookupEvent, wideBuffer,
	    (int)(sizeof(wideBuffer) / sizeof(wideBuffer[0])), &lookupSym,
	    &lookupStatus);
    if ((lookupLength != 1) || (lookupStatus != XLookupBoth)
	    || (lookupSym != XK_a) || (wideBuffer[0] != L'a')) {
	goto cleanup;
    }

    XSetICFocus(inputContext);
    BrowserClearEventQueue();
    if (!X11WasmQueueCompositionEvent(X11_WASM_COMPOSITION_UPDATE,
	    (unsigned int)x11wasm_browserDisplay.rootWindow, utf8Preedit, -1)) {
	goto cleanup;
    }
    resetUtf8 = Xutf8ResetIC(inputContext);
    if ((resetUtf8 == NULL) || (strcmp(resetUtf8, utf8Preedit) != 0)
	    || (XEventsQueued(&x11wasm_browserDisplay.display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    XFree(resetUtf8);
    resetUtf8 = Xutf8ResetIC(inputContext);
    if (resetUtf8 != NULL) {
	goto cleanup;
    }
    if (!X11WasmQueueCompositionEvent(X11_WASM_COMPOSITION_UPDATE,
	    (unsigned int)x11wasm_browserDisplay.rootWindow, mbPreedit, -1)) {
	goto cleanup;
    }
    resetMb = XmbResetIC(inputContext);
    if ((resetMb == NULL) || (strcmp(resetMb, mbPreedit) != 0)
	    || (XEventsQueued(&x11wasm_browserDisplay.display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    XFree(resetMb);
    resetMb = NULL;
    if (!X11WasmQueueCompositionEvent(X11_WASM_COMPOSITION_UPDATE,
	    (unsigned int)x11wasm_browserDisplay.rootWindow, widePreedit, -1)) {
	goto cleanup;
    }
    resetWide = XwcResetIC(inputContext);
    if ((resetWide == NULL) || (resetWide[0] != L'w')
	    || (resetWide[1] != L'i') || (resetWide[2] != L'd')
	    || (resetWide[3] != L'e') || (resetWide[4] != L' ')
	    || (resetWide[5] != (wchar_t)0x3044)
	    || (resetWide[6] != L'\0')
	    || (XEventsQueued(&x11wasm_browserDisplay.display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    XFree(resetWide);
    resetWide = NULL;
    if (!X11WasmQueueCompositionEvent(X11_WASM_COMPOSITION_UPDATE,
	    (unsigned int)x11wasm_browserDisplay.rootWindow, utf8Preedit, -1)
	    || !X11WasmQueueCompositionEvent(X11_WASM_COMPOSITION_END,
		    (unsigned int)x11wasm_browserDisplay.rootWindow, "final", -1)) {
	goto cleanup;
    }
    resetUtf8 = Xutf8ResetIC(inputContext);
    if ((resetUtf8 != NULL)
	    || (XEventsQueued(&x11wasm_browserDisplay.display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    memset(buffer, 0, sizeof(buffer));
    lookupSym = NoSymbol;
    lookupStatus = 0;
    lookupLength = Xutf8LookupString(inputContext, &lookupEvent, buffer,
	    (int)sizeof(buffer), &lookupSym, &lookupStatus);
    if ((lookupLength != 1) || (lookupStatus != XLookupBoth)
	    || (lookupSym != XK_a) || (buffer[0] != 'a')) {
	goto cleanup;
    }
    memset(wideBuffer, 0, sizeof(wideBuffer));
    lookupSym = NoSymbol;
    lookupStatus = 0;
    lookupLength = XwcLookupString(inputContext, &lookupEvent, wideBuffer,
	    (int)(sizeof(wideBuffer) / sizeof(wideBuffer[0])), &lookupSym,
	    &lookupStatus);
    if ((lookupLength != 1) || (lookupStatus != XLookupBoth)
	    || (lookupSym != XK_a) || (wideBuffer[0] != L'a')) {
	goto cleanup;
    }
    lookupSym = NoSymbol;
    lookupStatus = 0;
    lookupLength = XwcLookupString(inputContext, &lookupEvent, wideBuffer,
	    0, &lookupSym, &lookupStatus);
    if ((lookupLength != 1) || (lookupStatus != XBufferOverflow)
	    || (lookupSym != XK_a)) {
	goto cleanup;
    }

    lookupEvent.window = (Window)0x7fffffebUL;
    lookupSym = XK_a;
    lookupStatus = XLookupBoth;
    lookupLength = Xutf8LookupString(inputContext, &lookupEvent, buffer,
	    (int)sizeof(buffer), &lookupSym, &lookupStatus);
    if ((lookupLength != 0) || (lookupStatus != XLookupNone)
	    || (lookupSym != NoSymbol)) {
	goto cleanup;
    }

    lookupEvent.window = x11wasm_browserDisplay.rootWindow;
    XUnsetICFocus(inputContext);
    lookupSym = XK_a;
    lookupStatus = XLookupBoth;
    lookupLength = XmbLookupString(inputContext, &lookupEvent, buffer,
	    (int)sizeof(buffer), &lookupSym, &lookupStatus);
    if ((lookupLength != 1) || (lookupStatus != XLookupBoth)
	    || (lookupSym != XK_a) || (buffer[0] != 'a')) {
	goto cleanup;
    }

    lookupEvent.state = X11_WASM_PINNED_KEY_EVENT_STATE;
    memset(buffer, 0, sizeof(buffer));
    lookupSym = NoSymbol;
    lookupStatus = 0;
    lookupLength = Xutf8LookupString(inputContext, &lookupEvent, buffer,
	    (int)sizeof(buffer), &lookupSym, &lookupStatus);
    if ((lookupLength != 1) || (lookupStatus != XLookupBoth)
	    || (lookupSym != XK_a) || (buffer[0] != 'a')) {
	goto cleanup;
    }

    lookupEvent.window = (Window)0x7fffffebUL;
    lookupSym = XK_a;
    lookupStatus = XLookupBoth;
    lookupLength = Xutf8LookupString(inputContext, &lookupEvent, buffer,
	    (int)sizeof(buffer), &lookupSym, &lookupStatus);
    if ((lookupLength != 0) || (lookupStatus != XLookupNone)
	    || (lookupSym != NoSymbol)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    if (resetMb != NULL) {
	XFree(resetMb);
    }
    if (resetUtf8 != NULL) {
	XFree(resetUtf8);
    }
    if (resetWide != NULL) {
	XFree(resetWide);
    }
    BrowserClearEventQueue();
    if (inputContext != NULL) {
	XDestroyIC(inputContext);
    }
    if (inputMethod != NULL) {
	(void)XCloseIM(inputMethod);
    }
    if (x11wasm_localeModifiers != NULL) {
	ckfree(x11wasm_localeModifiers);
    }
    x11wasm_localeModifiers = savedLocaleModifiers;
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestXICSpotLocationSync(
    unsigned int windowId,
    int phase)
{
    static XIM inputMethod = NULL;
    static XIC inputContext = NULL;
    static char *savedLocaleModifiers = NULL;
    static int savedLocaleModifiersValid = 0;
    Window window = (Window)windowId;
    XPoint spot;
    XVaNestedList preeditAttributes = NULL;
    int result = 0;

    BrowserInitDisplay();
    if ((phase < 0) || (phase > 6)) {
	return 0;
    }
    if ((phase == 0) || (phase == 1)) {
	if (inputContext != NULL) {
	    XDestroyIC(inputContext);
	    inputContext = NULL;
	}
	if (inputMethod != NULL) {
	    (void)XCloseIM(inputMethod);
	    inputMethod = NULL;
	}
	if (savedLocaleModifiersValid) {
	    if (x11wasm_localeModifiers != NULL) {
		ckfree(x11wasm_localeModifiers);
	    }
	    x11wasm_localeModifiers = savedLocaleModifiers;
	    savedLocaleModifiers = NULL;
	    savedLocaleModifiersValid = 0;
	}
	if (phase == 0) {
	    return 1;
	}
    }
    if (BrowserWindowResource(window) == NULL) {
	return 0;
    }
    if (phase >= 3) {
	if (inputContext == NULL) {
	    return 0;
	}
	if (phase == 5) {
	    wchar_t *text = XwcResetIC(inputContext);

	    XFree(text);
	} else if (phase == 6) {
	    XIC inactive = XCreateIC(inputMethod,
		    XNInputStyle, XIMPreeditNothing | XIMStatusNothing,
		    XNClientWindow, window, XNFocusWindow, window, NULL);
	    char *text;

	    if (inactive == NULL) {
		return 0;
	    }
	    text = Xutf8ResetIC(inactive);
	    XFree(text);
	    XDestroyIC(inactive);
	} else {
	    char *text = (phase == 3) ? Xutf8ResetIC(inputContext)
		    : XmbResetIC(inputContext);

	    XFree(text);
	}
	return 1;
    }
    if (inputContext == NULL) {
	savedLocaleModifiers = (x11wasm_localeModifiers != NULL)
		? BrowserDupString(x11wasm_localeModifiers) : NULL;
	savedLocaleModifiersValid = 1;
	(void)XSetLocaleModifiers("@im=x11wasm");
	inputMethod = XOpenIM(&x11wasm_browserDisplay.display, NULL, NULL, NULL);
	if (inputMethod == NULL) {
	    goto cleanup;
	}
	inputContext = XCreateIC(inputMethod,
		XNInputStyle, XIMPreeditPosition | XIMStatusNothing,
		XNClientWindow, window,
		XNFocusWindow, window,
		NULL);
	if (inputContext == NULL) {
	    goto cleanup;
	}
    }
    spot.x = (phase == 2) ? 23 : 11;
    spot.y = (phase == 2) ? 29 : 17;
    preeditAttributes = XVaCreateNestedList(0, XNSpotLocation, &spot, NULL);
    if (XSetICValues(inputContext,
	    XNClientWindow, window,
	    XNFocusWindow, window,
	    XNPreeditAttributes, preeditAttributes,
	    NULL) != NULL) {
	goto cleanup;
    }
    XFree(preeditAttributes);
    preeditAttributes = NULL;
    XSetICFocus(inputContext);
    result = 1;

cleanup:
    if (preeditAttributes != NULL) {
	XFree(preeditAttributes);
    }
    if (!result) {
	if (inputContext != NULL) {
	    XDestroyIC(inputContext);
	    inputContext = NULL;
	}
	if (inputMethod != NULL) {
	    (void)XCloseIM(inputMethod);
	    inputMethod = NULL;
	}
	if (savedLocaleModifiersValid) {
	    if (x11wasm_localeModifiers != NULL) {
		ckfree(x11wasm_localeModifiers);
	    }
	    x11wasm_localeModifiers = savedLocaleModifiers;
	    savedLocaleModifiers = NULL;
	    savedLocaleModifiersValid = 0;
	}
    }
    return result;
}
