#include "XlibInt.h"

KeyCode XKeysymToKeycode(Display *display, KeySym keySym)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    (void)display;
    return (KeyCode)BrowserKeycodeFromKeySym(keySym);
}

KeySym XKeycodeToKeysym(Display *display, unsigned int keycode, int index)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    (void)display;
    return BrowserKeySymForKeycodeLevel(keycode, index);
}

KeySym XLookupKeysym(XKeyEvent *event, int index)
{
    BrowserInitDisplay();
    return (event != NULL) ? BrowserKeySymForKeycodeLevel(event->keycode,
	    index) : NoSymbol;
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

void
XConvertCase(
    KeySym sym,
    KeySym *lowerReturn,
    KeySym *upperReturn)
{
    KeySym lower = sym;
    KeySym upper = sym;

    if ((sym >= XK_A) && (sym <= XK_Z)) {
	lower = sym + (XK_a - XK_A);
    } else if ((sym >= XK_a) && (sym <= XK_z)) {
	upper = sym - (XK_a - XK_A);
    } else if ((sym >= XK_Agrave) && (sym <= XK_Odiaeresis)) {
	lower = sym + (XK_agrave - XK_Agrave);
    } else if ((sym >= XK_agrave) && (sym <= XK_odiaeresis)) {
	upper = sym - (XK_agrave - XK_Agrave);
    } else if ((sym >= XK_Ooblique) && (sym <= XK_Thorn)) {
	lower = sym + (XK_oslash - XK_Ooblique);
    } else if ((sym >= XK_oslash) && (sym <= XK_thorn)) {
	upper = sym - (XK_oslash - XK_Ooblique);
    }

    if (lowerReturn != NULL) {
	*lowerReturn = lower;
    }
    if (upperReturn != NULL) {
	*upperReturn = upper;
    }
}
