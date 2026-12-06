#include "XlibInt.h"

Status
BrowserLookupStatus(
    int length,
    KeySym keySym)
{
    int hasChars = (length > 0);
    int hasKeySym = (keySym != NoSymbol);

    if (hasChars && hasKeySym) {
	return XLookupBoth;
    }
    if (hasChars) {
	return XLookupChars;
    }
    if (hasKeySym) {
	return XLookupKeySym;
    }
    return XLookupNone;
}

static int
BrowserLookupReboundKeySymRequired(
    KeySym keySym,
    unsigned int state,
    const unsigned char **stringPtr)
{
    X11WasmKeyBinding *bindingPtr;
    unsigned int modifierState = state & (ShiftMask | LockMask | ControlMask
	    | Mod1Mask | Mod2Mask | Mod3Mask | Mod4Mask | Mod5Mask);

    if (stringPtr != NULL) {
	*stringPtr = NULL;
    }
    for (bindingPtr = x11wasm_keyBindingList; bindingPtr != NULL;
	    bindingPtr = bindingPtr->nextPtr) {
	if ((bindingPtr->keySym == keySym)
		&& (bindingPtr->state == modifierState)) {
	    if (stringPtr != NULL) {
		*stringPtr = bindingPtr->string;
	    }
	    return bindingPtr->length;
	}
    }
    return -1;
}

int
BrowserLookupUtf8String(
    XKeyPressedEvent *event,
    char *buffer,
    int bytes,
    KeySym *keySymReturn,
    Status *statusReturn)
{
    int index = ((event != NULL) && (event->state & ShiftMask)) ? 1 : 0;
    KeySym sym = XLookupKeysym(event, index);
    const unsigned char *rebound = NULL;
    unsigned int codepoint = 0;
    unsigned char latin1;
    int required = 0;
    int length;

    if (keySymReturn != NULL) {
	*keySymReturn = sym;
    }
    required = BrowserLookupReboundKeySymRequired(sym,
	    (event != NULL) ? event->state : 0U, &rebound);
    if (required >= 0) {
	if (required == 0) {
	    if (statusReturn != NULL) {
		*statusReturn = BrowserLookupStatus(0, sym);
	    }
	    return 0;
	}
	if ((buffer == NULL) || (bytes < required)) {
	    if (statusReturn != NULL) {
		*statusReturn = XBufferOverflow;
	    }
	    return required;
	}
	memcpy(buffer, rebound, (size_t)required);
	if (statusReturn != NULL) {
	    *statusReturn = BrowserLookupStatus(required, sym);
	}
	return required;
    }
    if (BrowserIsUnicodeKeySym(sym)) {
	codepoint = ((unsigned int)sym & 0x00ffffffU);
	required = BrowserUtf8CodepointLength(codepoint);
    } else if (BrowserLatin1FromKeySym(sym, &latin1)) {
	if ((event != NULL) && (event->state & ControlMask)) {
	    latin1 = BrowserApplyControlModifier(latin1);
	}
	codepoint = (unsigned int)latin1;
	required = BrowserUtf8CodepointLength(codepoint);
    }
    if (required <= 0) {
	if (statusReturn != NULL) {
	    *statusReturn = BrowserLookupStatus(0, sym);
	}
	return 0;
    }
    if ((buffer == NULL) || (bytes < required)) {
	if (statusReturn != NULL) {
	    *statusReturn = XBufferOverflow;
	}
	return required;
    }
    length = BrowserUtf8FromCodepoint(codepoint, buffer, bytes);
    if (statusReturn != NULL) {
	*statusReturn = BrowserLookupStatus(length, sym);
    }
    return length;
}

int
BrowserIsSyntheticKeyEvent(
    XKeyPressedEvent *event)
{
    if ((event == NULL)
	    || ((event->type != KeyPress) && (event->type != KeyRelease))) {
	return 0;
    }
    if ((event->serial == 0) || (event->root != None)) {
	return 0;
    }
    return (event->time == CurrentTime) || (event->x_root == -1)
	    || (event->y_root == -1);
}

int
BrowserICAllowsLookup(
    XIC inputContext,
    XKeyPressedEvent *event)
{
    XEvent eventCopy;
    Window focusWindow;
    long eventMask;

    if (inputContext == NULL) {
	return 1;
    }
    if ((event != NULL)
	    && (event->send_event || BrowserIsSyntheticKeyEvent(event))) {
	return 1;
    }
    if (event == NULL) {
	return 0;
    }
    memset(&eventCopy, 0, sizeof(eventCopy));
    eventCopy.xkey = *event;
    eventMask = BrowserEventMask(&eventCopy);
    if ((eventMask == NoEventMask)
	    || ((inputContext->filterEvents & eventMask) == 0)) {
	return 0;
    }
    focusWindow = (inputContext->focusWindow != None)
	    ? inputContext->focusWindow : inputContext->clientWindow;
    if ((event->window == None) || (focusWindow == None)) {
	return 0;
    }
    /* Lookup operates on a previously delivered event. Its IC may have
     * lost the keyboard focus by the time the client consumes that event. */
    if (event->window == focusWindow) {
	return 1;
    }
    if ((event->type == KeyPress) || (event->type == KeyRelease)) {
	Window grabWindow = x11wasm_browserDisplay.keyboardGrabWindow;

	if (!BrowserWindowCanReceiveEvents(grabWindow)) {
	    grabWindow = BrowserGetGrabWindow();
	}
	if (BrowserWindowCanReceiveEvents(grabWindow)
		&& (event->window == grabWindow)) {
	    return (event->window == focusWindow)
		    || (inputContext->focused
			    && (x11wasm_focusedInputContext == inputContext));
	}
    }
    return 0;
}

int
BrowserIMSupportsStyle(
    XIM inputMethod,
    XIMStyle style)
{
    unsigned short i;

    if (inputMethod == NULL) {
	return 0;
    }
    for (i = 0; i < inputMethod->styleCount; i++) {
	if (inputMethod->styles[i] == style) {
	    return 1;
	}
    }
    return 0;
}

Window
BrowserInputContextWindow(
    XIC inputContext)
{
    if (inputContext == NULL) {
	return None;
    }
    return (inputContext->focusWindow != None)
	    ? inputContext->focusWindow : inputContext->clientWindow;
}

void
BrowserSyncInputContext(
    XIC inputContext)
{
    int hasSpot = 0;
    int spotRootX = 0;
    int spotRootY = 0;
    int fontPixelSize = 14;
    const char *fontFamily = "sans-serif";
    XFontSet fontSet;
    Window window;

    if ((inputContext == NULL) || !inputContext->focused
	    || (x11wasm_focusedInputContext != inputContext)) {
	return;
    }
    window = BrowserInputContextWindow(inputContext);
    if ((window == None) || (BrowserWindowResource(window) == NULL)) {
	(void)X11WasmJsSetInputContext(1, 0, 0, 0, 0, 0,
		0, 0, 14, "sans-serif", 0, 0xffffffUL);
	return;
    }
    hasSpot = inputContext->preedit.hasSpotLocation
	    && ((inputContext->inputStyle & XIMPreeditPosition) != 0);
    if (hasSpot) {
	BrowserWindowRootOffset(window, &spotRootX, &spotRootY);
	spotRootX += inputContext->preedit.spotLocation.x;
	spotRootY += inputContext->preedit.spotLocation.y;
    }
    fontSet = inputContext->preedit.hasFontSet
	    ? inputContext->preedit.fontSet : NULL;
    if ((fontSet != NULL) && (fontSet->fontStruct != NULL)) {
	X11WasmResource *fontPtr = BrowserFindServerResource(fontSet->fontStruct->fid);

	if ((fontPtr != NULL) && (fontPtr->type == X11_WASM_RESOURCE_FONT)) {
	    fontPixelSize = fontPtr->fontPixelSize;
	    fontFamily = fontPtr->fontFamily;
	}
    }
    (void)X11WasmJsSetInputContext(1, BrowserJsXId(window), hasSpot,
	    spotRootX, spotRootY, (unsigned int)(uintptr_t)inputContext,
	    inputContext->preedit.spotLocation.x,
	    inputContext->preedit.spotLocation.y, fontPixelSize, fontFamily,
	    inputContext->preedit.hasForeground
		    ? inputContext->preedit.foreground : 0,
	    inputContext->preedit.hasBackground
		    ? inputContext->preedit.background : 0xffffffUL);
}

void
BrowserClearInputContext(
    void)
{
    (void)X11WasmJsSetInputContext(0, 0, 0, 0, 0, 0,
	    0, 0, 14, "sans-serif", 0, 0xffffffUL);
}
