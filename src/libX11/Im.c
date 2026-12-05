#include "XlibInt.h"

unsigned char
BrowserApplyControlModifier(
    unsigned char byte)
{
    if (((byte >= '@') && (byte < 0x7f)) || (byte == ' ')) {
	return (unsigned char)(byte & 0x1fU);
    }
    if (byte == '2') {
	return '\0';
    }
    if ((byte >= '3') && (byte <= '7')) {
	return (unsigned char)(byte - ('3' - 0x1b));
    }
    if (byte == '8') {
	return 0x7f;
    }
    if (byte == '/') {
	return (unsigned char)('_' & 0x1fU);
    }
    return byte;
}

int XLookupString(XKeyEvent *event, char *buffer, int bytes, KeySym *keySym,
	XComposeStatus *status)
{
    int index = ((event != NULL) && (event->state & ShiftMask)) ? 1 : 0;
    KeySym sym = XLookupKeysym(event, index);
    unsigned int codepoint;
    unsigned char latin1;
    int length;

    (void)status;
    if (keySym != NULL) *keySym = sym;
    length = BrowserLookupReboundKeySym(sym,
	    (event != NULL) ? event->state : 0U, buffer, bytes);
    if (length >= 0) {
	return length;
    }
    if (((unsigned int)sym & 0xff000000U) == X11_WASM_UNICODE_KEYSYM_BASE) {
	codepoint = ((unsigned int)sym & 0x00ffffffU);
	length = BrowserUtf8FromCodepoint(codepoint, buffer, bytes);
	return length;
    }
    if (BrowserLatin1FromKeySym(sym, &latin1)) {
	if ((buffer == NULL) || (bytes <= 0)) {
	    return 0;
	}
	if ((event != NULL) && (event->state & ControlMask)) {
	    latin1 = BrowserApplyControlModifier(latin1);
	}
	buffer[0] = (char)latin1;
	return 1;
    }
    return 0;
}

static unsigned int
BrowserModifierMaskForKeySym(
    KeySym keySym)
{
    unsigned int mask = 0;
    int modifier;
    int slot;
    int maxKeyPerMod = x11wasm_browserDisplay.modifierMapMaxKeyPerMod;

    if ((keySym == NoSymbol) || (maxKeyPerMod <= 0)) {
	return 0;
    }
    for (modifier = 0; modifier < X11_WASM_MODIFIER_COUNT; modifier++) {
	for (slot = 0; slot < maxKeyPerMod; slot++) {
	    KeyCode keycode = x11wasm_browserDisplay.modifierMap[
		    modifier * maxKeyPerMod + slot];

	    if ((keycode != 0)
		    && (BrowserKeySymForKeycodeLevel(keycode, 0) == keySym
			|| BrowserKeySymForKeycodeLevel(keycode, 1) == keySym)) {
		mask |= (1U << modifier);
	    }
	}
    }
    return mask;
}

int
XRebindKeysym(
    Display *display,
    KeySym keySym,
    KeySym *list,
    int modCount,
    _Xconst unsigned char *string,
    int bytesString)
{
    X11WasmKeyBinding *bindingPtr;
    unsigned char *copy = NULL;
    unsigned int state = 0;
    int i;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    (void)display;
    if ((modCount < 0) || (bytesString < 0)
	    || ((bytesString > 0) && (string == NULL))) {
	return Success;
    }
    for (i = 0; i < modCount; i++) {
	state |= BrowserModifierMaskForKeySym((list != NULL) ? list[i]
		: NoSymbol);
    }
    if (bytesString > 0) {
	copy = (unsigned char *)ckalloc((size_t)bytesString);
	memcpy(copy, string, (size_t)bytesString);
    }
    bindingPtr = (X11WasmKeyBinding *)ckalloc(sizeof(*bindingPtr));
    memset(bindingPtr, 0, sizeof(*bindingPtr));
    bindingPtr->keySym = keySym;
    bindingPtr->state = state & (ShiftMask | LockMask | ControlMask
	    | Mod1Mask | Mod2Mask | Mod3Mask | Mod4Mask | Mod5Mask);
    bindingPtr->string = copy;
    bindingPtr->length = bytesString;
    bindingPtr->nextPtr = x11wasm_keyBindingList;
    x11wasm_keyBindingList = bindingPtr;
    return Success;
}

int
BrowserLookupReboundKeySym(
    KeySym keySym,
    unsigned int state,
    char *buffer,
    int bytes)
{
    X11WasmKeyBinding *bindingPtr;
    unsigned int modifierState = state & (ShiftMask | LockMask | ControlMask
	    | Mod1Mask | Mod2Mask | Mod3Mask | Mod4Mask | Mod5Mask);

    for (bindingPtr = x11wasm_keyBindingList; bindingPtr != NULL;
	    bindingPtr = bindingPtr->nextPtr) {
	if ((bindingPtr->keySym == keySym)
		&& (bindingPtr->state == modifierState)) {
	    int length = bindingPtr->length;

	    if ((length > 0) && (buffer != NULL) && (bytes > 0)) {
		int copyLength = (length < bytes) ? length : bytes;

		memcpy(buffer, bindingPtr->string, (size_t)copyLength);
		return copyLength;
	    }
	    return 0;
	}
    }
    return -1;
}

int
XmbLookupString(
    XIC inputContext,
    XKeyPressedEvent *event,
    char *buffer,
    int bytes,
    KeySym *keySym,
    Status *status)
{
    if (!BrowserICAllowsLookup(inputContext, event)) {
	if (keySym != NULL) {
	    *keySym = NoSymbol;
	}
	if (status != NULL) {
	    *status = XLookupNone;
	}
	return 0;
    }
    return BrowserLookupUtf8String(event, buffer, bytes, keySym, status);
}

int
Xutf8LookupString(
    XIC inputContext,
    XKeyPressedEvent *event,
    char *buffer,
    int bytes,
    KeySym *keySym,
    Status *status)
{
    return XmbLookupString(inputContext, event, buffer, bytes, keySym, status);
}

int
XwcLookupString(
    XIC inputContext,
    XKeyPressedEvent *event,
    wchar_t *buffer,
    int wchars,
    KeySym *keySym,
    Status *status)
{
    char *utf8 = NULL;
    int utf8Length;
    int wideLength;
    KeySym sym = NoSymbol;
    Status utf8Status = XLookupNone;
    int result = 0;

    if (!BrowserICAllowsLookup(inputContext, event)) {
	if (keySym != NULL) {
	    *keySym = NoSymbol;
	}
	if (status != NULL) {
	    *status = XLookupNone;
	}
	return 0;
    }
    utf8Length = BrowserLookupUtf8String(event, NULL, 0, &sym, &utf8Status);
    if (keySym != NULL) {
	*keySym = sym;
    }
    if (utf8Length <= 0) {
	if (status != NULL) {
	    *status = utf8Status;
	}
	return 0;
    }
    utf8 = (char *)ckalloc((size_t)utf8Length + 1U);
    memset(utf8, 0, (size_t)utf8Length + 1U);
    if (BrowserLookupUtf8String(event, utf8, utf8Length, &sym,
	    &utf8Status) != utf8Length) {
	goto cleanup;
    }
    wideLength = BrowserWideCharCountFromUtf8(utf8, utf8Length);
    if ((buffer == NULL) || (wchars < wideLength)) {
	if (status != NULL) {
	    *status = XBufferOverflow;
	}
	result = wideLength;
	goto cleanup;
    }
    result = BrowserWideCharsFromUtf8(utf8, utf8Length, buffer, wchars);
    if (status != NULL) {
	*status = BrowserLookupStatus(result, sym);
    }

cleanup:
    if (utf8 != NULL) {
	ckfree(utf8);
    }
    return result;
}

void
BrowserClearICPreeditText(
    XIC inputContext)
{
    if (inputContext == NULL) {
	return;
    }
    if (inputContext->preeditText != NULL) {
	ckfree(inputContext->preeditText);
    }
    inputContext->preeditText = NULL;
    inputContext->preeditTextLength = 0;
}

static void
BrowserSetICPreeditText(
    XIC inputContext,
    const char *utf8,
    int utf8Length)
{
    BrowserClearICPreeditText(inputContext);
    if ((inputContext == NULL) || (utf8 == NULL) || (utf8Length <= 0)) {
	return;
    }
    inputContext->preeditText = (char *)ckalloc((size_t)utf8Length + 1U);
    memcpy(inputContext->preeditText, utf8, (size_t)utf8Length);
    inputContext->preeditText[utf8Length] = '\0';
    inputContext->preeditTextLength = utf8Length;
}

static int
BrowserCompositionQueuedEvent(
    Display *display,
    XEvent *eventPtr,
    XPointer arg)
{
    Window target = (Window)(uintptr_t)arg;
    int phase;
    const char *eventName;

    if ((eventPtr == NULL) || (eventPtr->type != ClientMessage)
	    || (BrowserEventWindow(eventPtr) != target)) {
	return 0;
    }
    phase = (int)eventPtr->xclient.data.l[0];
    eventName = BrowserCompositionEventName(phase);
    return (eventName != NULL)
	    && (eventPtr->xclient.message_type == XInternAtom(display,
		    eventName, False));
}

void
BrowserDiscardICCompositionEvents(
    XIC inputContext)
{
    Window target = BrowserInputContextWindow(inputContext);
    XEvent event;

    if (target == None) {
	return;
    }
    while (BrowserTakeQueuedEvent(&x11wasm_browserDisplay.display,
	    BrowserCompositionQueuedEvent, (XPointer)(uintptr_t)target, 1,
	    &event, NULL, NULL)) {
	BrowserForgetCompositionPayload((unsigned long)event.xclient.data.l[2]);
    }
}

void
BrowserUpdateFocusedICPreedit(
    Window target,
    int phase,
    const char *utf8,
    int utf8Length)
{
    Window focusWindow;

    if ((x11wasm_focusedInputContext == NULL) || !x11wasm_focusedInputContext->focused) {
	return;
    }
    focusWindow = BrowserInputContextWindow(x11wasm_focusedInputContext);
    if ((focusWindow == None) || (target != focusWindow)) {
	return;
    }
    if (phase == X11_WASM_COMPOSITION_END) {
	BrowserClearICPreeditText(x11wasm_focusedInputContext);
    } else if ((phase == X11_WASM_COMPOSITION_START)
	    || (phase == X11_WASM_COMPOSITION_UPDATE)) {
	BrowserSetICPreeditText(x11wasm_focusedInputContext, utf8, utf8Length);
    }
}

static void
BrowserResetFocusedICComposition(
    XIC inputContext)
{
    if ((inputContext == x11wasm_focusedInputContext)
	    && inputContext->focused) {
	Window window = BrowserInputContextWindow(inputContext);

	if (window != None) {
	    (void)X11WasmJsCancelComposition(BrowserJsXId(window));
	}
    }
}

static char *
BrowserResetICUtf8String(
    XIC inputContext)
{
    char *result = NULL;

    if (inputContext != NULL) {
	BrowserDiscardICCompositionEvents(inputContext);
	if ((inputContext->preeditText != NULL)
		&& (inputContext->preeditTextLength > 0)) {
	    result = (char *)ckalloc(
		    (size_t)inputContext->preeditTextLength + 1U);
	    memcpy(result, inputContext->preeditText,
		    (size_t)inputContext->preeditTextLength);
	    result[inputContext->preeditTextLength] = '\0';
	}
	BrowserClearICPreeditText(inputContext);
	BrowserResetFocusedICComposition(inputContext);
    }
    return result;
}

wchar_t *
XwcResetIC(
    XIC inputContext)
{
    wchar_t *result = NULL;

    if (inputContext != NULL) {
	BrowserDiscardICCompositionEvents(inputContext);
	if ((inputContext->preeditText != NULL)
		&& (inputContext->preeditTextLength > 0)) {
	    int length = BrowserWideCharCountFromUtf8(inputContext->preeditText,
		    inputContext->preeditTextLength);

	    result = (wchar_t *)ckalloc(sizeof(wchar_t) * (size_t)(length + 1));
	    (void)BrowserWideCharsFromUtf8(inputContext->preeditText,
		    inputContext->preeditTextLength, result, length);
	    result[length] = L'\0';
	}
	BrowserClearICPreeditText(inputContext);
	BrowserResetFocusedICComposition(inputContext);
    }
    return result;
}

char *
XmbResetIC(
    XIC inputContext)
{
    return BrowserResetICUtf8String(inputContext);
}

char *
Xutf8ResetIC(
    XIC inputContext)
{
    return BrowserResetICUtf8String(inputContext);
}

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

X11WasmNestedList *
BrowserNestedListFromXVa(
    XVaNestedList list)
{
    X11WasmNestedList *listPtr = (X11WasmNestedList *)list;

    if ((listPtr == NULL)
	    || (listPtr->marker != X11_WASM_NESTED_LIST_MARKER)) {
	return NULL;
    }
    return listPtr;
}

/* Nested lists hold the original argument words. Whether a word is a
 * value or an output address depends on the operation consuming the list. */
typedef struct {
    const char *name;
    size_t offset;
    size_t size;
    size_t presentOffset;
    Bool indirect;
} ICAttribute;

#define IC_FIELD_SIZE(field) sizeof(((X11WasmICAttributeSet *)0)->field)
#define IC_ATTR(name, field, present, indirect) \
    { name, offsetof(X11WasmICAttributeSet, field), IC_FIELD_SIZE(field), \
      offsetof(X11WasmICAttributeSet, present), indirect }
#define IC_XID(name, field) \
    { name, offsetof(X11WasmICAttributeSet, field), IC_FIELD_SIZE(field), SIZE_MAX, False }

static const ICAttribute icAttributes[] = {
    IC_ATTR(XNArea, area, hasArea, True),
    IC_ATTR(XNAreaNeeded, areaNeeded, hasAreaNeeded, True),
    IC_ATTR(XNSpotLocation, spotLocation, hasSpotLocation, True),
    IC_ATTR(XNForeground, foreground, hasForeground, False),
    IC_ATTR(XNBackground, background, hasBackground, False),
    IC_ATTR(XNFontSet, fontSet, hasFontSet, False),
    IC_ATTR(XNLineSpace, lineSpace, hasLineSpace, False),
    IC_ATTR(XNCursor, cursor, hasCursor, False),
    IC_XID(XNColormap, colormap),
    IC_XID(XNStdColormap, stdColormap),
    IC_XID(XNBackgroundPixmap, backgroundPixmap),
};

static const ICAttribute *
BrowserFindICAttribute(const char *name)
{
    for (size_t i = 0; i < sizeof(icAttributes) / sizeof(icAttributes[0]); ++i) {
        if (strcmp(name, icAttributes[i].name) == 0)
            return &icAttributes[i];
    }
    return NULL;
}

static void *
BrowserCopyICValue(const void *value, size_t size)
{
    void *copy = ckalloc(size);
    memcpy(copy, value, size);
    return copy;
}

char *
BrowserApplyICAttributes(X11WasmICAttributeSet *attributes, XVaNestedList list,
    char *name)
{
    X11WasmNestedList *nested = BrowserNestedListFromXVa(list);
    if (!list) return NULL;
    if (!nested || !attributes) return name;

    for (size_t i = 0; i < nested->count; ++i) {
        X11WasmIMArg *arg = &nested->args[i];
        const ICAttribute *field = BrowserFindICAttribute(arg->name);
        if (!field || (field->indirect && !arg->value)) return name;
        void *dest = (char *)attributes + field->offset;
        if (field->indirect) {
            memcpy(dest, arg->value, field->size);
        } else {
            /* XIDs, ints and opaque handles each occupy one Wasm32 word. */
            memcpy(dest, &arg->value, field->size);
        }
        if (field->presentOffset != SIZE_MAX)
            *(int *)((char *)attributes + field->presentOffset) = 1;
    }
    return NULL;
}

char *
BrowserReadICAttributes(X11WasmICAttributeSet *attributes, XVaNestedList list,
    char *name)
{
    X11WasmNestedList *nested = BrowserNestedListFromXVa(list);
    if (!list) return NULL;
    if (!nested || !attributes) return name;

    for (size_t i = 0; i < nested->count; ++i) {
        X11WasmIMArg *arg = &nested->args[i];
        const ICAttribute *field = BrowserFindICAttribute(arg->name);
        if (!field || !arg->value) return name;
        void *source = (char *)attributes + field->offset;
        if (field->indirect) {
            void *copy = BrowserCopyICValue(source, field->size);
            memcpy(arg->value, &copy, sizeof(copy));
        } else {
            memcpy(arg->value, source, field->size);
        }
    }
    return NULL;
}

int
BrowserLocaleModifiersDisableIM(void)
{
    return (x11wasm_localeModifiers != NULL)
	    && (strstr(x11wasm_localeModifiers, "@im=none") != NULL);
}

int
BrowserIMInstantiateCallbackExists(
    Display *display,
    XIDProc callback,
    XPointer clientData)
{
    X11WasmIMInstantiateCallback *callbackPtr;

    for (callbackPtr = x11wasm_imInstantiateCallbackList; callbackPtr != NULL;
	    callbackPtr = callbackPtr->nextPtr) {
	if ((callbackPtr->display == display)
		&& (callbackPtr->callback == callback)
		&& (callbackPtr->clientData == clientData)) {
	    return 1;
	}
    }
    return 0;
}

void
BrowserForgetIMInstantiateCallbacks(
    Display *display)
{
    X11WasmIMInstantiateCallback **linkPtr = &x11wasm_imInstantiateCallbackList;

    while (*linkPtr != NULL) {
	X11WasmIMInstantiateCallback *callbackPtr = *linkPtr;

	if (callbackPtr->display == display) {
	    *linkPtr = callbackPtr->nextPtr;
	    ckfree(callbackPtr);
	} else {
	    linkPtr = &callbackPtr->nextPtr;
	}
    }
}

void
BrowserNotifyIMInstantiateCallbacks(void)
{
    X11WasmIMInstantiateCallback *callbackPtr;
    X11WasmIMInstantiateCallback *snapshot = NULL;
    int count = 0;
    int i = 0;

    if (BrowserLocaleModifiersDisableIM()) {
	return;
    }
    for (callbackPtr = x11wasm_imInstantiateCallbackList; callbackPtr != NULL;
	    callbackPtr = callbackPtr->nextPtr) {
	count++;
    }
    if (count == 0) {
	return;
    }
    snapshot = (X11WasmIMInstantiateCallback *)ckalloc(
	    sizeof(X11WasmIMInstantiateCallback) * (size_t)count);
    for (callbackPtr = x11wasm_imInstantiateCallbackList; callbackPtr != NULL;
	    callbackPtr = callbackPtr->nextPtr) {
	snapshot[i++] = *callbackPtr;
    }
    for (i = 0; i < count; i++) {
	if (BrowserIMInstantiateCallbackExists(snapshot[i].display,
		snapshot[i].callback, snapshot[i].clientData)) {
	    snapshot[i].callback(snapshot[i].display, snapshot[i].clientData,
		    NULL);
	}
    }
    ckfree(snapshot);
}

XIM
XOpenIM(
    Display *display,
    struct _XrmHashBucketRec *rdb,
    char *resourceName,
    char *resourceClass)
{
    XIM inputMethod;
    const char *localeName;

    (void)rdb;
    (void)resourceName;
    (void)resourceClass;
    if (display == NULL) {
	return NULL;
    }
    if (BrowserLocaleModifiersDisableIM()) {
	return NULL;
    }
    inputMethod = (XIM)ckalloc(sizeof(*inputMethod));
    memset(inputMethod, 0, sizeof(*inputMethod));
    inputMethod->display = display;
    localeName = setlocale(LC_CTYPE, NULL);
    inputMethod->localeName = BrowserDupString(
	    (localeName != NULL) ? localeName : "C");
    inputMethod->styleCount = 2;
    inputMethod->styles[0] = XIMPreeditPosition | XIMStatusNothing;
    inputMethod->styles[1] = XIMPreeditNothing | XIMStatusNothing;
    return inputMethod;
}

Status
XCloseIM(
    XIM inputMethod)
{
    if (inputMethod != NULL) {
	if (inputMethod->hasDestroyCallback
		&& (inputMethod->destroyCallback.callback != NULL)) {
	    inputMethod->destroyCallback.callback(inputMethod,
		    inputMethod->destroyCallback.client_data, NULL);
	}
	if (inputMethod->localeName != NULL) {
	    ckfree(inputMethod->localeName);
	}
	ckfree(inputMethod);
    }
    return True;
}

Display *
XDisplayOfIM(
    XIM inputMethod)
{
    return (inputMethod != NULL) ? inputMethod->display : NULL;
}

char *
XLocaleOfIM(
    XIM inputMethod)
{
    return (inputMethod != NULL) ? inputMethod->localeName : NULL;
}

char *
XSetLocaleModifiers(
    _Xconst char *modifierList)
{
    if (modifierList != NULL) {
	int wasDisabled = BrowserLocaleModifiersDisableIM();
	char *copy = BrowserDupString(modifierList);

	if (x11wasm_localeModifiers != NULL) {
	    ckfree(x11wasm_localeModifiers);
	}
	x11wasm_localeModifiers = copy;
	if (wasDisabled && !BrowserLocaleModifiersDisableIM()) {
	    BrowserNotifyIMInstantiateCallbacks();
	}
    }
    return (x11wasm_localeModifiers != NULL) ? x11wasm_localeModifiers : (char *)"";
}

Bool
XRegisterIMInstantiateCallback(
    Display *display,
    struct _XrmHashBucketRec *rdb,
    char *resourceName,
    char *resourceClass,
    XIDProc callback,
    XPointer clientData)
{
    X11WasmIMInstantiateCallback *callbackPtr;

    (void)rdb;
    (void)resourceName;
    (void)resourceClass;
    if ((display == NULL) || (callback == NULL)) {
	return False;
    }
    for (callbackPtr = x11wasm_imInstantiateCallbackList; callbackPtr != NULL;
	    callbackPtr = callbackPtr->nextPtr) {
	if ((callbackPtr->display == display)
		&& (callbackPtr->callback == callback)
		&& (callbackPtr->clientData == clientData)) {
	    return True;
	}
    }
    callbackPtr = (X11WasmIMInstantiateCallback *)ckalloc(
	    sizeof(X11WasmIMInstantiateCallback));
    memset(callbackPtr, 0, sizeof(X11WasmIMInstantiateCallback));
    callbackPtr->display = display;
    callbackPtr->callback = callback;
    callbackPtr->clientData = clientData;
    callbackPtr->nextPtr = x11wasm_imInstantiateCallbackList;
    x11wasm_imInstantiateCallbackList = callbackPtr;
    return True;
}

Bool
XUnregisterIMInstantiateCallback(
    Display *display,
    struct _XrmHashBucketRec *rdb,
    char *resourceName,
    char *resourceClass,
    XIDProc callback,
    XPointer clientData)
{
    X11WasmIMInstantiateCallback **linkPtr = &x11wasm_imInstantiateCallbackList;

    (void)rdb;
    (void)resourceName;
    (void)resourceClass;
    while (*linkPtr != NULL) {
	X11WasmIMInstantiateCallback *callbackPtr = *linkPtr;

	if ((callbackPtr->display == display)
		&& (callbackPtr->callback == callback)
		&& (callbackPtr->clientData == clientData)) {
	    *linkPtr = callbackPtr->nextPtr;
	    ckfree(callbackPtr);
	    return True;
	}
	linkPtr = &callbackPtr->nextPtr;
    }
    return False;
}

static char *
BrowserSetICValue(XIC ic, char *name, XPointer value)
{
    if (strcmp(name, XNInputStyle) == 0) {
        XIMStyle style = (XIMStyle)(uintptr_t)value;
        if (!BrowserIMSupportsStyle(ic->inputMethod, style)) return name;
        ic->inputStyle = style;
    } else if (strcmp(name, XNClientWindow) == 0) {
        ic->clientWindow = (Window)(uintptr_t)value;
    } else if (strcmp(name, XNFocusWindow) == 0) {
        ic->focusWindow = (Window)(uintptr_t)value;
    } else if (strcmp(name, XNResourceName) == 0 || strcmp(name, XNResourceClass) == 0) {
        char **dest = strcmp(name, XNResourceName) == 0 ? &ic->resourceName : &ic->resourceClass;
        char *copy = value ? BrowserDupString(value) : NULL;
        ckfree(*dest);
        *dest = copy;
    } else if (strcmp(name, XNGeometryCallback) == 0 && value) {
        ic->geometryCallback = *(XIMCallback *)value;
    } else if (strcmp(name, XNPreeditAttributes) == 0) {
        return BrowserApplyICAttributes(&ic->preedit, value, name);
    } else if (strcmp(name, XNStatusAttributes) == 0) {
        return BrowserApplyICAttributes(&ic->status, value, name);
    } else {
        return name;
    }
    return NULL;
}

static char *
BrowserICValues(XIC ic, va_list args, char *(*apply)(XIC, char *, XPointer))
{
    char *name;
    while ((name = va_arg(args, char *)) != NULL) {
        XPointer value = va_arg(args, XPointer);
        if (strcmp(name, XNVaNestedList) == 0) {
            X11WasmNestedList *list = BrowserNestedListFromXVa(value);
            if (!list) return name;
            for (size_t i = 0; i < list->count; ++i) {
                char *failure = apply(ic, list->args[i].name, list->args[i].value);
                if (failure) return failure;
            }
        } else {
            char *failure = apply(ic, name, value);
            if (failure) return failure;
        }
    }
    return NULL;
}

XIC
XCreateIC(
    XIM inputMethod,
    ...)
{
    XIC inputContext;
    va_list args;
    char *failed;

    if (inputMethod == NULL) {
	return NULL;
    }
    inputContext = (XIC)ckalloc(sizeof(*inputContext));
    memset(inputContext, 0, sizeof(*inputContext));
    inputContext->inputMethod = inputMethod;
    inputContext->inputStyle = inputMethod->styles[0];
    inputContext->filterEvents = KeyPressMask | KeyReleaseMask
	    | FocusChangeMask;

    va_start(args, inputMethod);
    failed = BrowserICValues(inputContext, args, BrowserSetICValue);
    va_end(args);
    if (failed) {
        XDestroyIC(inputContext);
        return NULL;
    }
    return inputContext;
}

XIM
XIMOfIC(
    XIC inputContext)
{
    return (inputContext != NULL) ? inputContext->inputMethod : NULL;
}

void
XDestroyIC(
    XIC inputContext)
{
    if (inputContext != NULL) {
	if (x11wasm_focusedInputContext == inputContext) {
	    Window window = BrowserInputContextWindow(inputContext);

	    BrowserDiscardICCompositionEvents(inputContext);
	    if (window != None) {
		(void)X11WasmJsCancelComposition(BrowserJsXId(window));
	    }
	    BrowserClearInputContext();
	    x11wasm_focusedInputContext = NULL;
	}
	BrowserClearICPreeditText(inputContext);
	ckfree(inputContext->resourceName);
	ckfree(inputContext->resourceClass);
	ckfree(inputContext);
    }
}

static char *
BrowserGetICValue(XIC ic, char *name, XPointer output)
{
    if (strcmp(name, XNPreeditAttributes) == 0)
        return BrowserReadICAttributes(&ic->preedit, output, name);
    if (strcmp(name, XNStatusAttributes) == 0)
        return BrowserReadICAttributes(&ic->status, output, name);
    if (!output) return name;

    if (strcmp(name, XNFilterEvents) == 0) {
        *(long *)output = ic->filterEvents;
    } else if (strcmp(name, XNInputStyle) == 0) {
        *(XIMStyle *)output = ic->inputStyle;
    } else if (strcmp(name, XNClientWindow) == 0) {
        *(Window *)output = ic->clientWindow;
    } else if (strcmp(name, XNFocusWindow) == 0) {
        *(Window *)output = ic->focusWindow;
    } else if (strcmp(name, XNResourceName) == 0 || strcmp(name, XNResourceClass) == 0) {
        const char *str = strcmp(name, XNResourceName) == 0 ?
                ic->resourceName : ic->resourceClass;
        *(char **)output = str ? BrowserDupString(str) : NULL;
    } else if (strcmp(name, XNGeometryCallback) == 0) {
        *(XIMCallback **)output = BrowserCopyICValue(&ic->geometryCallback, sizeof(XIMCallback));
    } else {
        return name;
    }
    return NULL;
}

char *
XGetICValues(XIC ic, ...)
{
    va_list args;
    if (!ic) return (char *)"inputContext";
    va_start(args, ic);
    char *failed = BrowserICValues(ic, args, BrowserGetICValue);
    va_end(args);
    return failed;
}

char *
XSetICValues(
    XIC inputContext,
    ...)
{
    va_list args;
    char *failedName = NULL;

    if (inputContext == NULL) {
	return (char *)"inputContext";
    }
    va_start(args, inputContext);
    failedName = BrowserICValues(inputContext, args, BrowserSetICValue);
    va_end(args);
    BrowserSyncInputContext(inputContext);
    return failedName;
}

void
XSetICFocus(
    XIC inputContext)
{
    if (inputContext != NULL) {
	inputContext->focused = 1;
	x11wasm_focusedInputContext = inputContext;
	BrowserSyncInputContext(inputContext);
    }
}

void
XUnsetICFocus(
    XIC inputContext)
{
    if (inputContext != NULL) {
	inputContext->focused = 0;
	if (x11wasm_focusedInputContext == inputContext) {
	    BrowserClearInputContext();
	    x11wasm_focusedInputContext = NULL;
	}
    }
}

char *
XGetIMValues(
    XIM inputMethod,
    ...)
{
    va_list args;
    char *name;
    char *failedName = NULL;

    if (inputMethod == NULL) {
	return (char *)"inputMethod";
    }
    va_start(args, inputMethod);
    while ((name = va_arg(args, char *)) != NULL) {
	XPointer valuePtr = va_arg(args, XPointer);

	if (strcmp(name, XNQueryInputStyle) == 0) {
	    if (valuePtr != NULL) {
		size_t bytes = sizeof(XIMStyles)
			+ sizeof(XIMStyle) * inputMethod->styleCount;
		XIMStyles *styles = (XIMStyles *)ckalloc(bytes);

		styles->count_styles = inputMethod->styleCount;
		styles->supported_styles = (XIMStyle *)(styles + 1);
		memcpy(styles->supported_styles, inputMethod->styles,
			sizeof(XIMStyle) * inputMethod->styleCount);
		*((XIMStyles **)valuePtr) = styles;
	    }
	} else if (strcmp(name, XNDestroyCallback) == 0) {
	    if (valuePtr != NULL) {
		XIMCallback *callbackPtr = (XIMCallback *)valuePtr;

		if (inputMethod->hasDestroyCallback) {
		    *callbackPtr = inputMethod->destroyCallback;
		} else {
		    memset(callbackPtr, 0, sizeof(*callbackPtr));
		}
	    }
	} else if (failedName == NULL) {
	    failedName = name;
	}
    }
    va_end(args);
    return failedName;
}

char *
XSetIMValues(
    XIM inputMethod,
    ...)
{
    va_list args;
    char *name;
    char *failedName = NULL;

    if (inputMethod == NULL) {
	return (char *)"inputMethod";
    }
    va_start(args, inputMethod);
    while ((name = va_arg(args, char *)) != NULL) {
	if (strcmp(name, XNDestroyCallback) == 0) {
	    XIMCallback *callbackPtr = va_arg(args, XIMCallback *);

	    if (callbackPtr != NULL) {
		inputMethod->destroyCallback = *callbackPtr;
		inputMethod->hasDestroyCallback = 1;
	    } else {
		memset(&inputMethod->destroyCallback, 0,
			sizeof(inputMethod->destroyCallback));
		inputMethod->hasDestroyCallback = 0;
	    }
	} else {
	    (void)va_arg(args, XPointer);
	    if (failedName == NULL) {
		failedName = name;
	    }
	}
    }
    va_end(args);
    return failedName;
}

XVaNestedList
XVaCreateNestedList(int unused, ...)
{
    (void)unused;
    va_list args;
    char *name;
    size_t count = 0;

    va_start(args, unused);
    while ((name = va_arg(args, char *)) != NULL) {
        XPointer value = va_arg(args, XPointer);
        size_t added = 1;
        if (strcmp(name, XNVaNestedList) == 0) {
            X11WasmNestedList *nested = BrowserNestedListFromXVa(value);
            added = nested ? nested->count : 0;
        }
        if (added > (SIZE_MAX - sizeof(X11WasmNestedList)) / sizeof(X11WasmIMArg) - count) {
            va_end(args);
            return NULL;
        }
        count += added;
    }
    va_end(args);
    if (!count) return NULL;

    X11WasmNestedList *result = ckalloc(sizeof(*result) + count * sizeof(*result->args));
    result->marker = X11_WASM_NESTED_LIST_MARKER;
    result->count = count;
    size_t index = 0;
    va_start(args, unused);
    while ((name = va_arg(args, char *)) != NULL) {
        XPointer value = va_arg(args, XPointer);
        if (strcmp(name, XNVaNestedList) == 0) {
            X11WasmNestedList *nested = BrowserNestedListFromXVa(value);
            if (nested) {
                memcpy(result->args + index, nested->args, nested->count * sizeof(*nested->args));
                index += nested->count;
            }
        } else {
            result->args[index++] = (X11WasmIMArg){name, value};
        }
    }
    va_end(args);
    return (XVaNestedList)result;
}

XFontSet
XCreateFontSet(
    Display *display,
    _Xconst char *baseFontNameList,
    char ***missingCharsetListReturn,
    int *missingCharsetCountReturn,
    char **defStringReturn)
{
    XFontSet fontSet;
    char *firstFontName;
    const char *fontCursor;
    const char *localeName;
    int charWidth;
    int ascent;
    int descent;
    int maxWidth;
    int maxAscent;
    int maxDescent;
    int fontCount;
    int i;

    if (display == NULL) {
	return NULL;
    }
    if (missingCharsetListReturn != NULL) {
	*missingCharsetListReturn = NULL;
    }
    if (missingCharsetCountReturn != NULL) {
	*missingCharsetCountReturn = 0;
    }
    if (defStringReturn != NULL) {
	*defStringReturn = (char *)"";
    }
    fontSet = (XFontSet)ckalloc(sizeof(*fontSet));
    memset(fontSet, 0, sizeof(*fontSet));
    fontSet->display = display;
    fontSet->baseFontNameList = BrowserDupString(
	    (baseFontNameList != NULL) ? baseFontNameList : "");
    localeName = setlocale(LC_CTYPE, NULL);
    fontSet->localeName = BrowserDupString(
	    (localeName != NULL) ? localeName : "C");
    firstFontName = BrowserFirstFontName(baseFontNameList);
    BrowserFontMetricsFromName(firstFontName, NULL, &charWidth, &ascent,
	    &descent);
    maxWidth = charWidth;
    maxAscent = ascent;
    maxDescent = descent;
    BrowserSetFontSetExtents(&fontSet->extents, charWidth, ascent, descent);
    fontCount = BrowserFontNameListCount(baseFontNameList);
    if (fontCount <= 0) {
	fontCount = 1;
    }
    fontSet->fontCount = fontCount;
    fontSet->fontStructList = (XFontStruct **)ckalloc(sizeof(XFontStruct *)
	    * (size_t)(fontCount + 1));
    fontSet->fontNameList = (char **)ckalloc(sizeof(char *)
	    * (size_t)(fontCount + 1));
    memset(fontSet->fontStructList, 0, sizeof(XFontStruct *)
	    * (size_t)(fontCount + 1));
    memset(fontSet->fontNameList, 0, sizeof(char *) * (size_t)(fontCount + 1));
    fontCursor = baseFontNameList;
    for (i = 0; i < fontCount; i++) {
	char *fontName = BrowserNextFontName(&fontCursor);

	if (fontName == NULL) {
	    fontName = BrowserDupString(firstFontName);
	}
	fontSet->fontNameList[i] = BrowserFontXLFD(fontName, 0);
	fontSet->fontStructList[i] = XLoadQueryFont(display, fontName);
	if (fontSet->fontStructList[i] != NULL) {
	    XFontStruct *fontStruct = fontSet->fontStructList[i];

	    if (fontStruct->max_bounds.width > maxWidth) {
		maxWidth = fontStruct->max_bounds.width;
	    }
	    if (fontStruct->ascent > maxAscent) {
		maxAscent = fontStruct->ascent;
	    }
	    if (fontStruct->descent > maxDescent) {
		maxDescent = fontStruct->descent;
	    }
	}
	if (i == 0) {
	    fontSet->fontName = fontSet->fontNameList[i];
	    fontSet->fontStruct = fontSet->fontStructList[i];
	}
	ckfree(fontName);
    }
    BrowserSetFontSetExtents(&fontSet->extents, maxWidth, maxAscent,
	    maxDescent);
    ckfree(firstFontName);
    return fontSet;
}

void
XFreeFontSet(
    Display *display,
    XFontSet fontSet)
{
    (void)display;
    if (fontSet != NULL) {
	int i;

	for (i = 0; i < fontSet->fontCount; i++) {
	    if ((fontSet->fontStructList != NULL)
		    && (fontSet->fontStructList[i] != NULL)) {
		XFreeFont(display, fontSet->fontStructList[i]);
	    }
	    if ((fontSet->fontNameList != NULL)
		    && (fontSet->fontNameList[i] != NULL)) {
		ckfree(fontSet->fontNameList[i]);
	    }
	}
	if (fontSet->fontStructList != NULL) {
	    ckfree(fontSet->fontStructList);
	}
	if (fontSet->fontNameList != NULL) {
	    ckfree(fontSet->fontNameList);
	}
	if (fontSet->localeName != NULL) {
	    ckfree(fontSet->localeName);
	}
	if (fontSet->baseFontNameList != NULL) {
	    ckfree(fontSet->baseFontNameList);
	}
	ckfree(fontSet);
    }
}

XFontSetExtents *
XExtentsOfFontSet(
    XFontSet fontSet)
{
    return (fontSet != NULL) ? &fontSet->extents : NULL;
}

char *
XBaseFontNameListOfFontSet(
    XFontSet fontSet)
{
    return (fontSet != NULL) ? fontSet->baseFontNameList : NULL;
}

char *
XLocaleOfFontSet(
    XFontSet fontSet)
{
    return (fontSet != NULL) ? fontSet->localeName : NULL;
}

Bool
XContextDependentDrawing(
    XFontSet fontSet)
{
    (void)fontSet;
    return False;
}

Bool
XDirectionalDependentDrawing(
    XFontSet fontSet)
{
    (void)fontSet;
    return False;
}

Bool
XContextualDrawing(
    XFontSet fontSet)
{
    (void)fontSet;
    return False;
}

int
XFontsOfFontSet(
    XFontSet fontSet,
    XFontStruct ***fontStructListReturn,
    char ***fontNameListReturn)
{
    if (fontStructListReturn != NULL) {
	*fontStructListReturn = NULL;
    }
    if (fontNameListReturn != NULL) {
	*fontNameListReturn = NULL;
    }
    if ((fontSet == NULL) || (fontSet->fontCount <= 0)
	    || (fontSet->fontStructList == NULL)
	    || (fontSet->fontNameList == NULL)) {
	return 0;
    }
    if (fontStructListReturn != NULL) {
	*fontStructListReturn = fontSet->fontStructList;
    }
    if (fontNameListReturn != NULL) {
	*fontNameListReturn = fontSet->fontNameList;
    }
    return fontSet->fontCount;
}

int
BrowserTextByteCount(
    const char *text,
    int byteCount)
{
    if (text == NULL) {
	return 0;
    }
    return (byteCount >= 0) ? byteCount : (int)strlen(text);
}

int
BrowserUtf8SequenceLength(
    const char *text,
    int available)
{
    const unsigned char *bytes = (const unsigned char *)text;

    if ((text == NULL) || (available <= 0)) {
	return 0;
    }
    if (bytes[0] < 0x80U) {
	return 1;
    }
    if (((bytes[0] & 0xe0U) == 0xc0U) && (available >= 2)
	    && ((bytes[1] & 0xc0U) == 0x80U)) {
	return 2;
    }
    if (((bytes[0] & 0xf0U) == 0xe0U) && (available >= 3)
	    && ((bytes[1] & 0xc0U) == 0x80U)
	    && ((bytes[2] & 0xc0U) == 0x80U)) {
	return 3;
    }
    if (((bytes[0] & 0xf8U) == 0xf0U) && (available >= 4)
	    && ((bytes[1] & 0xc0U) == 0x80U)
	    && ((bytes[2] & 0xc0U) == 0x80U)
	    && ((bytes[3] & 0xc0U) == 0x80U)) {
	return 4;
    }
    return 1;
}

int
BrowserUtf8CharacterCount(
    const char *utf8,
    int length)
{
    int count = 0;
    int offset = 0;

    while (offset < length) {
	int charLength = BrowserUtf8SequenceLength(utf8 + offset,
		length - offset);

	if (charLength <= 0) {
	    break;
	}
	offset += charLength;
	count++;
    }
    return count;
}

void
BrowserFontSetMetrics(
    XFontSet fontSet,
    int *ascentPtr,
    int *descentPtr)
{
    int ascent = 11;
    int descent = 3;

    if ((fontSet != NULL) && (fontSet->fontStruct != NULL)) {
	ascent = fontSet->fontStruct->ascent;
	descent = fontSet->fontStruct->descent;
    } else if (fontSet != NULL) {
	XRectangle *logicalPtr = &fontSet->extents.max_logical_extent;

	if (logicalPtr->height > 0) {
	    ascent = -logicalPtr->y;
	    descent = (int)logicalPtr->height - ascent;
	}
    }
    if (ascentPtr != NULL) {
	*ascentPtr = (ascent > 0) ? ascent : 11;
    }
    if (descentPtr != NULL) {
	*descentPtr = (descent > 0) ? descent : 3;
    }
}

int
BrowserFontSetTextEscapement(
    XFontSet fontSet,
    const char *utf8,
    int byteCount)
{
    int length = BrowserTextByteCount(utf8, byteCount);

    if (length <= 0) {
	return 0;
    }
    return BrowserFontTextWidth(
	    (fontSet != NULL) ? fontSet->fontStruct : NULL, utf8, length);
}

int Xutf8TextEscapement(XFontSet fontSet, _Xconst char *text, int bytesText);
int Xutf8TextExtents(XFontSet fontSet, _Xconst char *text, int bytesText,
	XRectangle *overallInkReturn, XRectangle *overallLogicalReturn);
Status Xutf8TextPerCharExtents(XFontSet fontSet, _Xconst char *text,
	int bytesText, XRectangle *inkExtentsBuffer,
	XRectangle *logicalExtentsBuffer, int bufferSize, int *numChars,
	XRectangle *overallInkReturn, XRectangle *overallLogicalReturn);
void Xutf8DrawString(Display *display, Drawable drawable, XFontSet fontSet,
	GC gc, int x, int y, _Xconst char *text, int bytesText);
void Xutf8DrawImageString(Display *display, Drawable drawable,
	XFontSet fontSet, GC gc, int x, int y, _Xconst char *text,
	int bytesText);

int
BrowserFontSetTextExtents(
    XFontSet fontSet,
    const char *utf8,
    int byteCount,
    XRectangle *overallInkReturn,
    XRectangle *overallLogicalReturn)
{
    int length = BrowserTextByteCount(utf8, byteCount);
    int width = BrowserFontSetTextEscapement(fontSet, utf8, length);
    int ascent;
    int descent;
    unsigned short rectWidth;
    unsigned short rectHeight;

    BrowserFontSetMetrics(fontSet, &ascent, &descent);
    rectWidth = BrowserClampUShort((unsigned int)width);
    rectHeight = BrowserClampUShort((unsigned int)(ascent + descent));
    if (overallInkReturn != NULL) {
	overallInkReturn->x = 0;
	overallInkReturn->y = BrowserClampShort(-ascent);
	overallInkReturn->width = rectWidth;
	overallInkReturn->height = rectHeight;
    }
    if (overallLogicalReturn != NULL) {
	overallLogicalReturn->x = 0;
	overallLogicalReturn->y = BrowserClampShort(-ascent);
	overallLogicalReturn->width = rectWidth;
	overallLogicalReturn->height = rectHeight;
    }
    return width;
}

Status
BrowserFontSetTextPerCharExtents(
    XFontSet fontSet,
    const char *utf8,
    int byteCount,
    XRectangle *inkExtentsBuffer,
    XRectangle *logicalExtentsBuffer,
    int bufferSize,
    int *numChars,
    XRectangle *overallInkReturn,
    XRectangle *overallLogicalReturn)
{
    int length = BrowserTextByteCount(utf8, byteCount);
    int totalChars = BrowserUtf8CharacterCount(utf8, length);
    int ascent;
    int descent;
    int offset = 0;
    int x = 0;
    int i;

    if (numChars != NULL) {
	*numChars = totalChars;
    }
    (void)BrowserFontSetTextExtents(fontSet, utf8, length,
	    overallInkReturn, overallLogicalReturn);
    BrowserFontSetMetrics(fontSet, &ascent, &descent);
    for (i = 0; (i < totalChars) && (i < bufferSize); i++) {
	int charLength = BrowserUtf8SequenceLength(utf8 + offset,
		length - offset);
	int width = BrowserFontSetTextEscapement(fontSet, utf8 + offset,
		charLength);
	XRectangle rect;

	rect.x = BrowserClampShort(x);
	rect.y = BrowserClampShort(-ascent);
	rect.width = BrowserClampUShort((unsigned int)width);
	rect.height = BrowserClampUShort((unsigned int)(ascent + descent));
	if (inkExtentsBuffer != NULL) {
	    inkExtentsBuffer[i] = rect;
	}
	if (logicalExtentsBuffer != NULL) {
	    logicalExtentsBuffer[i] = rect;
	}
	x += width;
	offset += charLength;
    }
    return (bufferSize >= totalChars) ? True : False;
}

int
XmbTextEscapement(
    XFontSet fontSet,
    _Xconst char *text,
    int bytesText)
{
    int advance;
    if (BrowserBdfExtents(fontSet, FontSetMb, text, bytesText, &advance, NULL,
            NULL, NULL, 0, NULL, NULL))
        return advance;
    return Xutf8TextEscapement(fontSet, text, bytesText);
}

int
XwcTextEscapement(
    XFontSet fontSet,
    _Xconst wchar_t *text,
    int numWchars)
{
    int advance;
    if (BrowserBdfExtents(fontSet, FontSetWc, text, numWchars, &advance, NULL,
            NULL, NULL, 0, NULL, NULL))
        return advance;
    char *utf8;
    int utf8Length;
    int width;

    utf8 = BrowserUtf8FromWideStringCount(text, numWchars, &utf8Length);
    width = BrowserFontSetTextEscapement(fontSet, utf8, utf8Length);
    ckfree(utf8);
    return width;
}

int
Xutf8TextEscapement(
    XFontSet fontSet,
    _Xconst char *text,
    int bytesText)
{
    int advance;
    if (BrowserBdfExtents(fontSet, FontSetUtf8, text, bytesText, &advance, NULL,
            NULL, NULL, 0, NULL, NULL))
        return advance;
    return BrowserFontSetTextEscapement(fontSet, text, bytesText);
}

int
XmbTextExtents(
    XFontSet fontSet,
    _Xconst char *text,
    int bytesText,
    XRectangle *overallInkReturn,
    XRectangle *overallLogicalReturn)
{
    int advance;
    if (BrowserBdfExtents(fontSet, FontSetMb, text, bytesText, &advance, NULL,
            overallInkReturn, overallLogicalReturn, 0, NULL, NULL))
        return advance;
    return Xutf8TextExtents(fontSet, text, bytesText, overallInkReturn,
	    overallLogicalReturn);
}

int
XwcTextExtents(
    XFontSet fontSet,
    _Xconst wchar_t *text,
    int numWchars,
    XRectangle *overallInkReturn,
    XRectangle *overallLogicalReturn)
{
    int advance;
    if (BrowserBdfExtents(fontSet, FontSetWc, text, numWchars, &advance, NULL,
            overallInkReturn, overallLogicalReturn, 0, NULL, NULL))
        return advance;
    char *utf8;
    int utf8Length;
    int width;

    utf8 = BrowserUtf8FromWideStringCount(text, numWchars, &utf8Length);
    width = BrowserFontSetTextExtents(fontSet, utf8, utf8Length,
	    overallInkReturn, overallLogicalReturn);
    ckfree(utf8);
    return width;
}

int
Xutf8TextExtents(
    XFontSet fontSet,
    _Xconst char *text,
    int bytesText,
    XRectangle *overallInkReturn,
    XRectangle *overallLogicalReturn)
{
    int advance;
    if (BrowserBdfExtents(fontSet, FontSetUtf8, text, bytesText, &advance, NULL,
            overallInkReturn, overallLogicalReturn, 0, NULL, NULL))
        return advance;
    return BrowserFontSetTextExtents(fontSet, text, bytesText,
	    overallInkReturn, overallLogicalReturn);
}

Status
XmbTextPerCharExtents(
    XFontSet fontSet,
    _Xconst char *text,
    int bytesText,
    XRectangle *inkExtentsBuffer,
    XRectangle *logicalExtentsBuffer,
    int bufferSize,
    int *numChars,
    XRectangle *overallInkReturn,
    XRectangle *overallLogicalReturn)
{
    int required;
    if (BrowserBdfExtents(fontSet, FontSetMb, text, bytesText, NULL, &required,
            overallInkReturn, overallLogicalReturn, bufferSize, inkExtentsBuffer, logicalExtentsBuffer)) {
        if (numChars) *numChars = required;
        return required <= bufferSize;
    }
    return Xutf8TextPerCharExtents(fontSet, text, bytesText,
	    inkExtentsBuffer, logicalExtentsBuffer, bufferSize, numChars,
	    overallInkReturn, overallLogicalReturn);
}

Status
XwcTextPerCharExtents(
    XFontSet fontSet,
    _Xconst wchar_t *text,
    int numWchars,
    XRectangle *inkExtentsBuffer,
    XRectangle *logicalExtentsBuffer,
    int bufferSize,
    int *numChars,
    XRectangle *overallInkReturn,
    XRectangle *overallLogicalReturn)
{
    int required;
    if (BrowserBdfExtents(fontSet, FontSetWc, text, numWchars, NULL, &required,
            overallInkReturn, overallLogicalReturn, bufferSize, inkExtentsBuffer, logicalExtentsBuffer)) {
        if (numChars) *numChars = required;
        return required <= bufferSize;
    }
    char *utf8;
    int utf8Length;
    Status status;

    utf8 = BrowserUtf8FromWideStringCount(text, numWchars, &utf8Length);
    status = BrowserFontSetTextPerCharExtents(fontSet, utf8, utf8Length,
	    inkExtentsBuffer, logicalExtentsBuffer, bufferSize, numChars,
	    overallInkReturn, overallLogicalReturn);
    ckfree(utf8);
    return status;
}

Status
Xutf8TextPerCharExtents(
    XFontSet fontSet,
    _Xconst char *text,
    int bytesText,
    XRectangle *inkExtentsBuffer,
    XRectangle *logicalExtentsBuffer,
    int bufferSize,
    int *numChars,
    XRectangle *overallInkReturn,
    XRectangle *overallLogicalReturn)
{
    int required;
    if (BrowserBdfExtents(fontSet, FontSetUtf8, text, bytesText, NULL, &required,
            overallInkReturn, overallLogicalReturn, bufferSize, inkExtentsBuffer, logicalExtentsBuffer)) {
        if (numChars) *numChars = required;
        return required <= bufferSize;
    }
    return BrowserFontSetTextPerCharExtents(fontSet, text, bytesText,
	    inkExtentsBuffer, logicalExtentsBuffer, bufferSize, numChars,
	    overallInkReturn, overallLogicalReturn);
}

void
BrowserDrawUtf8ImageText(
    Display *display,
    Drawable drawable,
    XFontSet fontSet,
    GC gc,
    int x,
    int y,
    const char *utf8,
    int length)
{
    X11WasmResource *resourcePtr;
    int width;
    int ascent;
    int descent;

    if ((utf8 == NULL) || (length <= 0)) {
	return;
    }
    resourcePtr = BrowserDrawableResourceOrError(&display, drawable,
	    X11_WASM_XREQ_POLY_TEXT_8);
    if (resourcePtr == NULL) {
	return;
    }
    if (!BrowserDrawableGCDepthMatchesOrError(&display, resourcePtr, drawable,
	    gc, X11_WASM_XREQ_POLY_TEXT_8)) {
	return;
    }
    width = BrowserFontSetTextEscapement(fontSet, utf8, length);
    BrowserFontSetMetrics(fontSet, &ascent, &descent);
    BrowserApplyGCStyle(gc);
    BrowserApplyGCClip(gc, drawable);
    (void)X11WasmJsDrawRectangle(BrowserJsXId(drawable),
	    (gc != NULL) ? gc->background : 0, x, y - ascent,
	    (unsigned int)width, (unsigned int)(ascent + descent), 1);
    (void)X11WasmJsDrawText(BrowserJsXId(drawable), BrowserGCPixel(gc), x,
	    y, utf8, length);
    BrowserMarkResourceDamage(resourcePtr, x, y - ascent,
	    (unsigned int)(width + 2), (unsigned int)(ascent + descent));
}

void
XmbDrawString(
    Display *display,
    Drawable drawable,
    XFontSet fontSet,
    GC gc,
    int x,
    int y,
    _Xconst char *text,
    int bytesText)
{
    if (BrowserBdfDrawFontSet(fontSet, FontSetMb, text, bytesText,
            display, drawable, gc, x, y, False))
        return;
    Xutf8DrawString(display, drawable, fontSet, gc, x, y, text, bytesText);
}

void
XwcDrawString(
    Display *display,
    Drawable drawable,
    XFontSet fontSet,
    GC gc,
    int x,
    int y,
    _Xconst wchar_t *text,
    int numWchars)
{
    if (BrowserBdfDrawFontSet(fontSet, FontSetWc, text, numWchars,
            display, drawable, gc, x, y, False))
        return;
    char *utf8;
    int utf8Length;

    utf8 = BrowserUtf8FromWideStringCount(text, numWchars, &utf8Length);
    Xutf8DrawString(display, drawable, fontSet, gc, x, y, utf8, utf8Length);
    ckfree(utf8);
}

void
Xutf8DrawString(
    Display *display,
    Drawable drawable,
    XFontSet fontSet,
    GC gc,
    int x,
    int y,
    _Xconst char *text,
    int bytesText)
{
    if (BrowserBdfDrawFontSet(fontSet, FontSetUtf8, text, bytesText,
            display, drawable, gc, x, y, False))
        return;
    int length = BrowserTextByteCount(text, bytesText);

    (void)BrowserDrawUtf8Text(display, drawable, gc, x, y, text, length,
	    X11_WASM_XREQ_POLY_TEXT_8);
}

void
XmbDrawImageString(
    Display *display,
    Drawable drawable,
    XFontSet fontSet,
    GC gc,
    int x,
    int y,
    _Xconst char *text,
    int bytesText)
{
    if (BrowserBdfDrawFontSet(fontSet, FontSetMb, text, bytesText,
            display, drawable, gc, x, y, True))
        return;
    Xutf8DrawImageString(display, drawable, fontSet, gc, x, y, text,
	    bytesText);
}

void
XwcDrawImageString(
    Display *display,
    Drawable drawable,
    XFontSet fontSet,
    GC gc,
    int x,
    int y,
    _Xconst wchar_t *text,
    int numWchars)
{
    if (BrowserBdfDrawFontSet(fontSet, FontSetWc, text, numWchars,
            display, drawable, gc, x, y, True))
        return;
    char *utf8;
    int utf8Length;

    utf8 = BrowserUtf8FromWideStringCount(text, numWchars, &utf8Length);
    Xutf8DrawImageString(display, drawable, fontSet, gc, x, y, utf8,
	    utf8Length);
    ckfree(utf8);
}

void
Xutf8DrawImageString(
    Display *display,
    Drawable drawable,
    XFontSet fontSet,
    GC gc,
    int x,
    int y,
    _Xconst char *text,
    int bytesText)
{
    if (BrowserBdfDrawFontSet(fontSet, FontSetUtf8, text, bytesText,
            display, drawable, gc, x, y, True))
        return;
    int length = BrowserTextByteCount(text, bytesText);

    BrowserDrawUtf8ImageText(display, drawable, fontSet, gc, x, y, text,
	    length);
}

static void
DrawByteItems(Display *display, Drawable drawable, GC gc, int x, int y,
        XmbTextItem *items, int count, Bool utf8)
{
    XFontSet font = NULL;
    for (int i = 0; items && i < count; i++) {
        if (items[i].font_set) font = items[i].font_set;
        x += items[i].delta;
        if (utf8) {
            Xutf8DrawString(display, drawable, font, gc, x, y, items[i].chars, items[i].nchars);
            x += Xutf8TextEscapement(font, items[i].chars, items[i].nchars);
        } else {
            XmbDrawString(display, drawable, font, gc, x, y, items[i].chars, items[i].nchars);
            x += XmbTextEscapement(font, items[i].chars, items[i].nchars);
        }
    }
}

void
XmbDrawText(Display *display, Drawable drawable, GC gc, int x, int y,
        XmbTextItem *items, int count)
{
    DrawByteItems(display, drawable, gc, x, y, items, count, False);
}

void
XwcDrawText(Display *display, Drawable drawable, GC gc, int x, int y,
        XwcTextItem *items, int count)
{
    XFontSet font = NULL;
    for (int i = 0; items && i < count; i++) {
        if (items[i].font_set) font = items[i].font_set;
        x += items[i].delta;
        XwcDrawString(display, drawable, font, gc, x, y, items[i].chars, items[i].nchars);
        x += XwcTextEscapement(font, items[i].chars, items[i].nchars);
    }
}

void
Xutf8DrawText(Display *display, Drawable drawable, GC gc, int x, int y,
        XmbTextItem *items, int count)
{
    DrawByteItems(display, drawable, gc, x, y, items, count, True);
}

void
XFreeStringList(
    char **list)
{
    (void)XFreeFontNames(list);
}

void
XwcFreeStringList(
    wchar_t **list)
{
    int i;

    if (list == NULL) {
	return;
    }
    for (i = 0; list[i] != NULL; i++) {
	ckfree(list[i]);
    }
    ckfree(list);
}

Status
BrowserTextPropertyToStringList(
    const XTextProperty *textProp,
    char ***listReturn,
    int *countReturn)
{
    char **list;
    unsigned long start = 0;
    unsigned long i;
    int count = 1;
    int out = 0;

    if ((textProp == NULL) || (textProp->format != 8)
	    || ((textProp->nitems > 0) && (textProp->value == NULL))) {
	return False;
    }
    if (listReturn != NULL) {
	*listReturn = NULL;
    }
    if (countReturn != NULL) {
	*countReturn = 0;
    }
    if (textProp->nitems == 0) {
	return True;
    }
    for (i = 0; i < textProp->nitems; i++) {
	if (textProp->value[i] == '\0') {
	    count++;
	}
    }
    list = (char **)ckalloc(sizeof(char *) * ((size_t)count + 1U));
    for (i = 0; i <= textProp->nitems; i++) {
	if ((i == textProp->nitems) || (textProp->value[i] == '\0')) {
	    unsigned long length = i - start;

	    list[out] = (char *)ckalloc((size_t)length + 1U);
	    if (length > 0) {
		memcpy(list[out], textProp->value + start, (size_t)length);
	    }
	    list[out][length] = '\0';
	    out++;
	    start = i + 1U;
	}
    }
    list[out] = NULL;
    if (listReturn != NULL) {
	*listReturn = list;
    } else {
	XFreeStringList(list);
    }
    if (countReturn != NULL) {
	*countReturn = count;
    }
    return True;
}

const char *
BrowserTextPropertyEncodingName(
    Atom encoding)
{
    if (encoding == XA_STRING) {
	return "iso8859-1";
    }
    if (encoding == BrowserUtf8StringAtom()) {
	return "utf-8";
    }
    if (encoding == BrowserCompoundTextAtom()) {
	return "iso2022";
    }
    return NULL;
}

char *
BrowserUtf8StringFromLatin1(
    const char *source)
{
    const unsigned char *p;
    char *result;
    char *out;

    if (source == NULL) {
	source = "";
    }
    result = (char *)ckalloc((strlen(source) * 2U) + 1U);
    out = result;
    for (p = (const unsigned char *)source; *p != '\0'; p++) {
	if (*p < 0x80) {
	    *out++ = (char)*p;
	} else {
	    *out++ = (char)(0xc0 | (*p >> 6));
	    *out++ = (char)(0x80 | (*p & 0x3f));
	}
    }
    *out = '\0';
    return result;
}

Status
BrowserTextPropertyToUtf8StringList(
    const XTextProperty *textProp,
    char ***listReturn,
    int *countReturn)
{
    const char *encodingName;
    X11WasmEncoding encoding;
    char **externalList = NULL;
    char **utf8List = NULL;
    int externalCount = 0;
    int i;

    if (listReturn != NULL) {
	*listReturn = NULL;
    }
    if (countReturn != NULL) {
	*countReturn = 0;
    }
    if ((textProp == NULL) || (textProp->format != 8)
	    || ((textProp->nitems > 0) && (textProp->value == NULL))) {
	return False;
    }
    if (textProp->encoding == BrowserUtf8StringAtom()) {
	return BrowserTextPropertyToStringList(textProp, listReturn,
		countReturn);
    }
    encodingName = BrowserTextPropertyEncodingName(textProp->encoding);
    if (encodingName == NULL) {
	return False;
    }
    if (textProp->nitems == 0) {
	return True;
    }
    if (textProp->encoding == XA_STRING) {
	if (!BrowserTextPropertyToStringList(textProp, &externalList,
		&externalCount)) {
	    return False;
	}
	utf8List = (char **)ckalloc(sizeof(char *) * ((size_t)externalCount
		+ 1U));
	for (i = 0; i < externalCount; i++) {
	    utf8List[i] = BrowserUtf8StringFromLatin1(externalList[i]);
	}
	utf8List[externalCount] = NULL;
	XFreeStringList(externalList);
	if (listReturn != NULL) {
	    *listReturn = utf8List;
	} else {
	    XFreeStringList(utf8List);
	}
	if (countReturn != NULL) {
	    *countReturn = externalCount;
	}
	return True;
    }
    encoding = X11WasmGetEncoding(encodingName);
    if (encoding == NULL) {
	return False;
    }
    if (!BrowserTextPropertyToStringList(textProp, &externalList,
	    &externalCount)) {
	X11WasmFreeEncoding(encoding);
	return False;
    }
    utf8List = (char **)ckalloc(sizeof(char *) * ((size_t)externalCount
	    + 1U));
    for (i = 0; i < externalCount; i++) {
	X11WasmDString utf8;
	int length;

	X11WasmExternalToUtfDString(encoding,
		(externalList[i] != NULL) ? externalList[i] : "", -1, &utf8);
	length = X11WasmDStringLength(&utf8);
	utf8List[i] = (char *)ckalloc((size_t)length + 1U);
	if (length > 0) {
	    memcpy(utf8List[i], X11WasmDStringValue(&utf8), (size_t)length);
	}
	utf8List[i][length] = '\0';
	X11WasmDStringFree(&utf8);
    }
    utf8List[externalCount] = NULL;
    X11WasmFreeEncoding(encoding);
    XFreeStringList(externalList);
    if (listReturn != NULL) {
	*listReturn = utf8List;
    } else {
	XFreeStringList(utf8List);
    }
    if (countReturn != NULL) {
	*countReturn = externalCount;
    }
    return True;
}

Status
XTextPropertyToStringList(
    XTextProperty *textProp,
    char ***listReturn,
    int *countReturn)
{
    if ((textProp == NULL) || (textProp->encoding != XA_STRING)) {
	return False;
    }
    return BrowserTextPropertyToStringList(textProp, listReturn, countReturn);
}

int
XmbTextPropertyToTextList(
    Display *display,
    const XTextProperty *textProp,
    char ***listReturn,
    int *countReturn)
{
    (void)display;
    if ((textProp == NULL) || !BrowserPropertyIsTextEncoding(textProp->encoding)
	    || !BrowserTextPropertyToUtf8StringList(textProp, listReturn,
		    countReturn)) {
	return XConverterNotFound;
    }
    return Success;
}

int
Xutf8TextPropertyToTextList(
    Display *display,
    const XTextProperty *textProp,
    char ***listReturn,
    int *countReturn)
{
    return XmbTextPropertyToTextList(display, textProp, listReturn,
	    countReturn);
}

int
XwcTextPropertyToTextList(
    Display *display,
    const XTextProperty *textProp,
    wchar_t ***listReturn,
    int *countReturn)
{
    char **utf8List = NULL;
    wchar_t **wideList;
    int utf8Count = 0;
    int result;
    int i;

    if (listReturn != NULL) {
	*listReturn = NULL;
    }
    if (countReturn != NULL) {
	*countReturn = 0;
    }
    result = Xutf8TextPropertyToTextList(display, textProp, &utf8List,
	    &utf8Count);
    if (result != Success) {
	return result;
    }
    wideList = (wchar_t **)ckalloc(sizeof(wchar_t *)
	    * ((size_t)utf8Count + 1U));
    for (i = 0; i < utf8Count; i++) {
	wideList[i] = BrowserWideStringFromUtf8(utf8List[i]);
    }
    wideList[utf8Count] = NULL;
    XFreeStringList(utf8List);
    if (listReturn != NULL) {
	*listReturn = wideList;
    } else {
	XwcFreeStringList(wideList);
    }
    if (countReturn != NULL) {
	*countReturn = utf8Count;
    }
    return Success;
}

int BrowserUtf8ListFitsLatin1(char **list, int count);

Atom
BrowserTextPropertyEncodingForStyle(
    XICCEncodingStyle style,
    char **list,
    int count)
{
    switch (style) {
    case XStringStyle:
    case XTextStyle:
	return XA_STRING;
    case XStdICCTextStyle:
	return BrowserUtf8ListFitsLatin1(list, count) ? XA_STRING
		: BrowserCompoundTextAtom();
    case XCompoundTextStyle:
	return BrowserCompoundTextAtom();
    case XUTF8StringStyle:
	return BrowserUtf8StringAtom();
    default:
	return None;
    }
}

int
BrowserRawTextListToTextProperty(
    char **list,
    int count,
    Atom encoding,
    XTextProperty *textPropReturn)
{
    size_t byteLength = 0;
    size_t offset = 0;
    int i;

    if (textPropReturn == NULL) {
	return XNoMemory;
    }
    memset(textPropReturn, 0, sizeof(*textPropReturn));
    if (encoding == None) {
	return XConverterNotFound;
    }
    if ((list != NULL) && (count > 0)) {
	for (i = 0; i < count; i++) {
	    if (list[i] != NULL) {
		byteLength += strlen(list[i]);
	    }
	}
	byteLength += (size_t)count - 1U;
    }
    textPropReturn->value = (unsigned char *)ckalloc(byteLength + 1U);
    if ((list != NULL) && (count > 0)) {
	for (i = 0; i < count; i++) {
	    size_t length = (list[i] != NULL) ? strlen(list[i]) : 0U;

	    if (length > 0) {
		memcpy(textPropReturn->value + offset, list[i], length);
	    }
	    offset += length;
	    if (i < count - 1) {
		textPropReturn->value[offset++] = '\0';
	    }
	}
    }
    textPropReturn->value[byteLength] = '\0';
    textPropReturn->encoding = encoding;
    textPropReturn->format = 8;
    textPropReturn->nitems = (unsigned long)byteLength;
    return Success;
}

int
BrowserUtf8StringFitsLatin1(
    const char *string)
{
    const char *p;

    if (string == NULL) {
	return 1;
    }
    for (p = string; *p != '\0'; ) {
	X11WasmCodepoint ch;
	int length = X11WasmUtfToCodepoint(p, &ch);

	if ((length <= 0) || (ch > 0xff)) {
	    return 0;
	}
	p += length;
    }
    return 1;
}

int
BrowserUtf8ListFitsLatin1(
    char **list,
    int count)
{
    int i;

    if ((list == NULL) || (count <= 0)) {
	return 1;
    }
    for (i = 0; i < count; i++) {
	if (!BrowserUtf8StringFitsLatin1(list[i])) {
	    return 0;
	}
    }
    return 1;
}

void
BrowserFreeTemporaryStringList(
    char **list,
    int count)
{
    int i;

    if (list == NULL) {
	return;
    }
    for (i = 0; i < count; i++) {
	if (list[i] != NULL) {
	    ckfree(list[i]);
	}
    }
    ckfree(list);
}

char *
BrowserLatin1StringFromUtf8(
    const char *source)
{
    const char *p;
    char *result;
    char *out;

    if (source == NULL) {
	source = "";
    }
    result = (char *)ckalloc(strlen(source) + 1U);
    out = result;
    for (p = source; *p != '\0'; ) {
	X11WasmCodepoint ch;
	int length = X11WasmUtfToCodepoint(p, &ch);

	if ((length <= 0) || (ch > 0xff)) {
	    ckfree(result);
	    return NULL;
	}
	*out++ = (char)(unsigned char)ch;
	p += length;
    }
    *out = '\0';
    return result;
}

int
BrowserConvertUtf8ListToEncoding(
    char **list,
    int count,
    Atom encoding,
    char ***convertedListPtr)
{
    const char *encodingName;
    X11WasmEncoding browserEncoding;
    char **convertedList = NULL;
    int i;

    *convertedListPtr = NULL;
    if ((list == NULL) || (count <= 0)) {
	return Success;
    }
    if ((encoding == XA_STRING) && !BrowserUtf8ListFitsLatin1(list, count)) {
	return XConverterNotFound;
    }
    if (encoding == XA_STRING) {
	convertedList = (char **)ckalloc(sizeof(char *) * (size_t)count);
	memset(convertedList, 0, sizeof(char *) * (size_t)count);
	for (i = 0; i < count; i++) {
	    convertedList[i] = BrowserLatin1StringFromUtf8(list[i]);
	    if (convertedList[i] == NULL) {
		BrowserFreeTemporaryStringList(convertedList, count);
		return XConverterNotFound;
	    }
	}
	*convertedListPtr = convertedList;
	return Success;
    }
    encodingName = BrowserTextPropertyEncodingName(encoding);
    if (encodingName == NULL) {
	return XConverterNotFound;
    }
    browserEncoding = X11WasmGetEncoding(encodingName);
    if (browserEncoding == NULL) {
	return XConverterNotFound;
    }
    convertedList = (char **)ckalloc(sizeof(char *) * (size_t)count);
    memset(convertedList, 0, sizeof(char *) * (size_t)count);
    for (i = 0; i < count; i++) {
	X11WasmDString external;
	const char *source = (list[i] != NULL) ? list[i] : "";
	int length;

	X11WasmUtfToExternalDString(browserEncoding, source, -1, &external);
	length = X11WasmDStringLength(&external);
	convertedList[i] = (char *)ckalloc((size_t)length + 1U);
	if (length > 0) {
	    memcpy(convertedList[i], X11WasmDStringValue(&external),
		    (size_t)length);
	}
	convertedList[i][length] = '\0';
	X11WasmDStringFree(&external);
    }
    X11WasmFreeEncoding(browserEncoding);
    *convertedListPtr = convertedList;
    return Success;
}

int
BrowserTextListToTextProperty(
    Display *display,
    char **list,
    int count,
    XICCEncodingStyle style,
    XTextProperty *textPropReturn)
{
    Atom encoding;
    char **convertedList = NULL;
    int result;

    (void)display;
    if (textPropReturn == NULL) {
	return XNoMemory;
    }
    memset(textPropReturn, 0, sizeof(*textPropReturn));
    encoding = BrowserTextPropertyEncodingForStyle(style, list, count);
    if (encoding == None) {
	return XConverterNotFound;
    }
    result = BrowserConvertUtf8ListToEncoding(list, count, encoding,
	    &convertedList);
    if (result != Success) {
	return result;
    }
    result = BrowserRawTextListToTextProperty(convertedList, count, encoding,
	    textPropReturn);
    BrowserFreeTemporaryStringList(convertedList, count);
    return result;
}

int
XmbTextListToTextProperty(
    Display *display,
    char **list,
    int count,
    XICCEncodingStyle style,
    XTextProperty *textPropReturn)
{
    return BrowserTextListToTextProperty(display, list, count, style,
	    textPropReturn);
}

int
XwcTextListToTextProperty(
    Display *display,
    wchar_t **list,
    int count,
    XICCEncodingStyle style,
    XTextProperty *textPropReturn)
{
    char **utf8List = NULL;
    int result;
    int i;

    if ((list != NULL) && (count > 0)) {
	utf8List = (char **)ckalloc(sizeof(char *) * (size_t)count);
	for (i = 0; i < count; i++) {
	    utf8List[i] = BrowserUtf8FromWideString(list[i]);
	}
    }
    result = BrowserTextListToTextProperty(display, utf8List, count, style,
	    textPropReturn);
    if (utf8List != NULL) {
	for (i = 0; i < count; i++) {
	    ckfree(utf8List[i]);
	}
	ckfree(utf8List);
    }
    return result;
}

int
Xutf8TextListToTextProperty(
    Display *display,
    char **list,
    int count,
    XICCEncodingStyle style,
    XTextProperty *textPropReturn)
{
    return BrowserTextListToTextProperty(display, list, count, style,
	    textPropReturn);
}

static XModifierKeymap *
BrowserAllocModifierMap(
    int maxKeyPerMod)
{
    XModifierKeymap *mapPtr;
    size_t mapSize;

    if (maxKeyPerMod < 0) {
	return NULL;
    }
    mapPtr = (XModifierKeymap *)ckalloc(sizeof(XModifierKeymap));
    mapPtr->max_keypermod = maxKeyPerMod;
    if (maxKeyPerMod == 0) {
	mapPtr->modifiermap = NULL;
	return mapPtr;
    }
    mapSize = sizeof(KeyCode) * X11_WASM_MODIFIER_COUNT
	    * (size_t)maxKeyPerMod;
    mapPtr->modifiermap = (KeyCode *)ckalloc(mapSize);
    memset(mapPtr->modifiermap, 0, mapSize);
    return mapPtr;
}

static XModifierKeymap *
BrowserResizeModifierMap(
    XModifierKeymap *mapPtr,
    int maxKeyPerMod)
{
    XModifierKeymap *newMapPtr;
    int oldMaxKeyPerMod;
    int modifier;
    int copyCount;

    if ((mapPtr == NULL) || (maxKeyPerMod < 0)) {
	return mapPtr;
    }
    if (mapPtr->max_keypermod == maxKeyPerMod) {
	return mapPtr;
    }
    newMapPtr = BrowserAllocModifierMap(maxKeyPerMod);
    if (newMapPtr == NULL) {
	return mapPtr;
    }
    oldMaxKeyPerMod = mapPtr->max_keypermod;
    copyCount = (oldMaxKeyPerMod < maxKeyPerMod)
	    ? oldMaxKeyPerMod : maxKeyPerMod;
    if ((mapPtr->modifiermap != NULL) && (newMapPtr->modifiermap != NULL)
	    && (copyCount > 0)) {
	for (modifier = 0; modifier < X11_WASM_MODIFIER_COUNT; modifier++) {
	    memcpy(newMapPtr->modifiermap + modifier * maxKeyPerMod,
		    mapPtr->modifiermap + modifier * oldMaxKeyPerMod,
		    sizeof(KeyCode) * (size_t)copyCount);
	}
    }
    XFreeModifiermap(mapPtr);
    return newMapPtr;
}

XModifierKeymap *
XNewModifiermap(
    int maxKeysPerMod)
{
    return BrowserAllocModifierMap(maxKeysPerMod);
}

XModifierKeymap *
XInsertModifiermapEntry(
    XModifierKeymap *mapPtr,
    KeyCode keycode,
    int modifier)
{
    KeyCode *row;
    int i;
    int maxKeyPerMod;

    if ((mapPtr == NULL) || (keycode == 0)
	    || (modifier < 0) || (modifier >= X11_WASM_MODIFIER_COUNT)) {
	return mapPtr;
    }
    maxKeyPerMod = mapPtr->max_keypermod;
    row = (maxKeyPerMod > 0) ? mapPtr->modifiermap
	    + modifier * maxKeyPerMod : NULL;
    for (i = 0; i < maxKeyPerMod; i++) {
	if (row[i] == keycode) {
	    return mapPtr;
	}
    }
    for (i = 0; i < maxKeyPerMod; i++) {
	if (row[i] == 0) {
	    row[i] = keycode;
	    return mapPtr;
	}
    }
    mapPtr = BrowserResizeModifierMap(mapPtr, maxKeyPerMod + 1);
    if ((mapPtr != NULL) && (mapPtr->modifiermap != NULL)
	    && (mapPtr->max_keypermod > maxKeyPerMod)) {
	mapPtr->modifiermap[modifier * mapPtr->max_keypermod
		+ maxKeyPerMod] = keycode;
    }
    return mapPtr;
}

XModifierKeymap *
XDeleteModifiermapEntry(
    XModifierKeymap *mapPtr,
    KeyCode keycode,
    int modifier)
{
    KeyCode *row;
    int i, out;
    int maxKeyPerMod;

    if ((mapPtr == NULL) || (mapPtr->modifiermap == NULL)
	    || (modifier < 0) || (modifier >= X11_WASM_MODIFIER_COUNT)) {
	return mapPtr;
    }
    maxKeyPerMod = mapPtr->max_keypermod;
    row = mapPtr->modifiermap + modifier * maxKeyPerMod;
    out = 0;
    for (i = 0; i < maxKeyPerMod; i++) {
	if (row[i] != keycode) {
	    row[out++] = row[i];
	}
    }
    while (out < maxKeyPerMod) {
	row[out++] = 0;
    }
    return mapPtr;
}

XModifierKeymap *
XGetModifierMapping(
    Display *display)
{
    XModifierKeymap *mapPtr;
    X11WasmDisplayState *state = &x11wasm_browserDisplay;
    int maxKeyPerMod;
    size_t mapSize;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    (void)display;

    maxKeyPerMod = state->modifierMapMaxKeyPerMod;
    mapPtr = BrowserAllocModifierMap(maxKeyPerMod);
    if (mapPtr == NULL) {
	return NULL;
    }
    mapSize = sizeof(KeyCode) * X11_WASM_MODIFIER_COUNT
	    * (size_t)maxKeyPerMod;
    if (mapSize > 0) {
	memcpy(mapPtr->modifiermap, state->modifierMap, mapSize);
    }
    return mapPtr;
}

int
XFreeModifiermap(
    XModifierKeymap *mapPtr)
{
    if (mapPtr != NULL) {
	if (mapPtr->modifiermap != NULL) {
	    ckfree(mapPtr->modifiermap);
	}
	ckfree(mapPtr);
    }
    return Success;
}

static int
BrowserModifierRowHasKey(
    const KeyCode *map,
    int maxKeyPerMod,
    KeyCode keycode)
{
    int slot;

    for (slot = 0; slot < maxKeyPerMod; slot++) {
	if (map[slot] == keycode) {
	    return 1;
	}
    }
    return 0;
}

static int
BrowserModifierRowsDiffer(
    const KeyCode *oldRow,
    int oldMaxKeyPerMod,
    const KeyCode *newRow,
    int newMaxKeyPerMod)
{
    int slot;

    for (slot = 0; slot < oldMaxKeyPerMod; slot++) {
	KeyCode keycode = oldRow[slot];

	if ((keycode != 0) && !BrowserModifierRowHasKey(newRow,
		newMaxKeyPerMod, keycode)) {
	    return 1;
	}
    }
    for (slot = 0; slot < newMaxKeyPerMod; slot++) {
	KeyCode keycode = newRow[slot];

	if ((keycode != 0) && !BrowserModifierRowHasKey(oldRow,
		oldMaxKeyPerMod, keycode)) {
	    return 1;
	}
    }
    return 0;
}

int
BrowserKeycodeIsDown(
    KeyCode keycode, const char down[32])
{
    unsigned int index = ((unsigned int)keycode) >> 3;
    unsigned int mask = 1U << (((unsigned int)keycode) & 7U);

    if (index >= sizeof(x11wasm_browserDisplay.keymap)) {
	return 0;
    }
    return (((unsigned char)down[index] & mask) != 0);
}

static int
BrowserModifierRowHasDownKey(
    const KeyCode *row,
    int maxKeyPerMod, const char down[32])
{
    int slot;

    for (slot = 0; slot < maxKeyPerMod; slot++) {
	KeyCode keycode = row[slot];

	if ((keycode != 0) && BrowserKeycodeIsDown(keycode, down)) {
	    return 1;
	}
    }
    return 0;
}

void BrowserApplyTestModifier(KeyCode key, Bool press, Bool wasDown)
{
    int width = x11wasm_browserDisplay.modifierMapMaxKeyPerMod;
    unsigned state = x11wasm_browserDisplay.pointerState;
    for (int i = 0; i < X11_WASM_MODIFIER_COUNT; i++) {
        const KeyCode *row = x11wasm_browserDisplay.modifierMap + i * width;
        if (!BrowserModifierRowHasKey(row, width, key)) continue;
        unsigned mask = 1u << i;
        KeySym sym = BrowserKeySymForKeycodeLevel(key, 0);
        if (sym == XK_Caps_Lock || sym == XK_Shift_Lock || sym == XK_Num_Lock) {
            if (press && !wasDown) state ^= mask;
        } else if (BrowserModifierRowHasDownKey(row, width, x11wasm_browserDisplay.keymap)) state |= mask;
        else state &= ~mask;
    }
    if (state != x11wasm_browserDisplay.pointerState) {
        x11wasm_browserDisplay.pointerState = state;
        BrowserSyncPointerState();
    }
}

int
BrowserModifierMappingIsBusy(
    const XModifierKeymap *mapPtr, int oldMaxKeyPerMod,
    const KeyCode *oldMap, const char down[32])
{
    int modifier;
    int newMaxKeyPerMod = mapPtr->max_keypermod;

    for (modifier = 0; modifier < X11_WASM_MODIFIER_COUNT; modifier++) {
	const KeyCode *oldRow = (oldMaxKeyPerMod > 0)
		? oldMap + modifier * oldMaxKeyPerMod
		: NULL;
	const KeyCode *newRow = (newMaxKeyPerMod > 0)
		? mapPtr->modifiermap + modifier * newMaxKeyPerMod : NULL;

	if (!BrowserModifierRowsDiffer(oldRow, oldMaxKeyPerMod, newRow,
		newMaxKeyPerMod)) {
	    continue;
	}
	if (BrowserModifierRowHasDownKey(oldRow, oldMaxKeyPerMod, down)
		|| BrowserModifierRowHasDownKey(newRow, newMaxKeyPerMod, down)) {
	    return 1;
	}
    }
    return 0;
}

int
XSetModifierMapping(
    Display *display,
    XModifierKeymap *mapPtr)
{
    int maxKeyPerMod;
    int modifier;
    int slot;
    size_t mapSize;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if ((BrowserClientForDisplay(display) == NULL) || (mapPtr == NULL)
	    || (mapPtr->max_keypermod < 0)) {
	(void)XNoOp(display);
	return MappingFailed;
    }
    maxKeyPerMod = mapPtr->max_keypermod;
    if (maxKeyPerMod > X11_WASM_MODIFIER_MAP_MAX_KEYPERMOD) {
	(void)BrowserReportXError(display, BadLength, 0,
		X11_WASM_XREQ_SET_MODIFIER_MAPPING, 0);
	return MappingFailed;
    }
    if ((maxKeyPerMod > 0) && (mapPtr->modifiermap == NULL)) {
	(void)BrowserValueOrError(&display, 0, 0,
		X11_WASM_XREQ_SET_MODIFIER_MAPPING);
	return MappingFailed;
    }
    for (modifier = 0; modifier < X11_WASM_MODIFIER_COUNT; modifier++) {
	for (slot = 0; slot < maxKeyPerMod; slot++) {
	    KeyCode keycode = mapPtr->modifiermap[modifier * maxKeyPerMod
		    + slot];
	    int compareModifier;
	    int compareSlot;

	    if (keycode == 0) {
		continue;
	    }
	    if (!BrowserValueOrError(&display, keycode,
		    (keycode >= display->min_keycode)
		    && (keycode <= display->max_keycode),
		    X11_WASM_XREQ_SET_MODIFIER_MAPPING)) {
		return MappingFailed;
	    }
	    for (compareModifier = modifier;
		    compareModifier < X11_WASM_MODIFIER_COUNT;
		    compareModifier++) {
		int startSlot = (compareModifier == modifier) ? slot + 1 : 0;

		for (compareSlot = startSlot; compareSlot < maxKeyPerMod;
			compareSlot++) {
		    if (mapPtr->modifiermap[compareModifier * maxKeyPerMod
			    + compareSlot] == keycode) {
			(void)BrowserValueOrError(&display, keycode, 0,
				X11_WASM_XREQ_SET_MODIFIER_MAPPING);
			(void)XNoOp(display);
			return MappingFailed;
		    }
		}
	    }
	}
    }
    if (BrowserModifierMappingIsBusy(mapPtr, x11wasm_browserDisplay.modifierMapMaxKeyPerMod,
            x11wasm_browserDisplay.modifierMap, x11wasm_browserDisplay.keymap)) {
	(void)XNoOp(display);
	return MappingBusy;
    }
    x11wasm_browserDisplay.modifierMapMaxKeyPerMod = maxKeyPerMod;
    memset(x11wasm_browserDisplay.modifierMap, 0, sizeof(x11wasm_browserDisplay.modifierMap));
    mapSize = sizeof(KeyCode) * X11_WASM_MODIFIER_COUNT
	    * (size_t)maxKeyPerMod;
    if (mapSize > 0) {
	memcpy(x11wasm_browserDisplay.modifierMap, mapPtr->modifiermap, mapSize);
    }
    x11wasm_browserDisplay.modifierMapSerial++;
    (void)BrowserQueueMappingNotify(MappingModifier, 0, 0);
    return XNoOp(display);
}

int XDisplayKeycodes(Display *display, int *minReturn, int *maxReturn)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    if (minReturn != NULL) {
	*minReturn = display->min_keycode;
    }
    if (maxReturn != NULL) {
	*maxReturn = display->max_keycode;
    }
    return Success;
}
int XRefreshKeyboardMapping(XMappingEvent *event)
{
    BrowserInitDisplay();
    if (event == NULL) {
	return Success;
    }
    if (event->request == MappingKeyboard) {
	BrowserClearKeycodeRange((unsigned int)event->first_keycode,
		(unsigned int)event->count);
    } else if (event->request == MappingModifier) {
	BrowserInitModifierMap(&x11wasm_browserDisplay);
    }
    return Success;
}
