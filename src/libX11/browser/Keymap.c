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

void BrowserApplyTestModifier(KeyCode key)
{
    int width = x11wasm_browserDisplay.modifierMapMaxKeyPerMod;
    unsigned state = x11wasm_browserDisplay.pointerState;
    for (int i = 0; i < X11_WASM_MODIFIER_COUNT; i++) {
        const KeyCode *row = x11wasm_browserDisplay.modifierMap + i * width;
        if (!BrowserModifierRowHasKey(row, width, key)) continue;
        unsigned mask = 1u << i;
        /* Core modifiers reflect the down keys in their assigned row. */
        if (BrowserModifierRowHasDownKey(row, width, x11wasm_browserDisplay.keymap)) state |= mask;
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
BrowserLatin1FromKeySym(
    KeySym keySym,
    unsigned char *bytePtr)
{
    unsigned char byte;

    if ((keySym >= 0x20) && (keySym <= 0xff)) {
	byte = (unsigned char)keySym;
    } else {
	switch (keySym) {
	case XK_BackSpace:
	    byte = '\b';
	    break;
	case XK_Tab:
	case XK_KP_Tab:
	case XK_ISO_Left_Tab:
	    byte = '\t';
	    break;
	case XK_Linefeed:
	    byte = '\n';
	    break;
	case XK_Clear:
	    byte = '\v';
	    break;
	case XK_Return:
	case XK_KP_Enter:
	    byte = '\r';
	    break;
	case XK_Escape:
	    byte = 0x1b;
	    break;
	case XK_Delete:
	case XK_KP_Delete:
	    byte = 0x7f;
	    break;
	case XK_KP_Space:
	    byte = ' ';
	    break;
	case XK_KP_Multiply:
	    byte = '*';
	    break;
	case XK_KP_Add:
	    byte = '+';
	    break;
	case XK_KP_Separator:
	    byte = ',';
	    break;
	case XK_KP_Subtract:
	    byte = '-';
	    break;
	case XK_KP_Decimal:
	    byte = '.';
	    break;
	case XK_KP_Divide:
	    byte = '/';
	    break;
	case XK_KP_0:
	case XK_KP_1:
	case XK_KP_2:
	case XK_KP_3:
	case XK_KP_4:
	case XK_KP_5:
	case XK_KP_6:
	case XK_KP_7:
	case XK_KP_8:
	case XK_KP_9:
	    byte = (unsigned char)('0' + (keySym - XK_KP_0));
	    break;
	case XK_KP_Equal:
	    byte = '=';
	    break;
	default:
	    return 0;
	}
    }
    if (bytePtr != NULL) {
	*bytePtr = byte;
    }
    return 1;
}

KeySym
BrowserKeySymFromCodepoint(
    unsigned int codepoint)
{
    if (codepoint <= 0xffU) {
	return (KeySym)codepoint;
    }
    if (codepoint <= 0x10ffffU) {
	return (KeySym)(X11_WASM_UNICODE_KEYSYM_BASE | codepoint);
    }
    return NoSymbol;
}

unsigned int BrowserKnownKeycodeForKeySym(KeySym keySym);
unsigned int BrowserAsciiKeycodeFromKeySym(KeySym keySym);

static void
BrowserSetModifierKey(
    KeyCode *map,
    int index,
    int slot,
    KeySym keySym)
{
    const int maxKeyPerMod = 2;
    KeyCode keycode;

    if ((index < 0) || (index >= 8) || (slot < 0)
	    || (slot >= maxKeyPerMod)) {
	return;
    }
    keycode = (KeyCode)BrowserKnownKeycodeForKeySym(keySym);
    if (keycode == 0) {
	keycode = (KeyCode)BrowserAsciiKeycodeFromKeySym(keySym);
    }
    if (keycode == 0) {
	keycode = (KeyCode)keySym;
    }
    map[index * maxKeyPerMod + slot] = keycode;
}

void
BrowserFillDefaultModifierMap(KeyCode *map)
{
    memset(map, 0, 2 * X11_WASM_MODIFIER_COUNT * sizeof(*map));
    BrowserSetModifierKey(map, ShiftMapIndex, 0, XK_Shift_L);
    BrowserSetModifierKey(map, ShiftMapIndex, 1, XK_Shift_R);
    BrowserSetModifierKey(map, LockMapIndex, 0, XK_Caps_Lock);
    BrowserSetModifierKey(map, ControlMapIndex, 0, XK_Control_L);
    BrowserSetModifierKey(map, ControlMapIndex, 1, XK_Control_R);
    BrowserSetModifierKey(map, Mod1MapIndex, 0, XK_Alt_L);
    BrowserSetModifierKey(map, Mod1MapIndex, 1, XK_Alt_R);
    BrowserSetModifierKey(map, Mod2MapIndex, 0, XK_Num_Lock);
    BrowserSetModifierKey(map, Mod4MapIndex, 0, XK_Meta_L);
    BrowserSetModifierKey(map, Mod4MapIndex, 1, XK_Meta_R);
    BrowserSetModifierKey(map, Mod5MapIndex, 0, XK_Mode_switch);
}

void
BrowserInitModifierMap(X11WasmDisplayState *state)
{
    state->modifierMapMaxKeyPerMod = 2;
    BrowserFillDefaultModifierMap(state->modifierMap);
    state->modifierMapSerial++;
}

void
BrowserInitKeyboardMap(
    X11WasmDisplayState *state)
{
    state->keysymsPerKeycode = X11_WASM_KEYSYMS_PER_KEYCODE;
    memset(state->keycodeMap, 0, sizeof(state->keycodeMap));
    memset(state->keycodeMapExplicit, 0, sizeof(state->keycodeMapExplicit));
    state->nextSyntheticKeycode = X11_WASM_SYNTHETIC_KEYCODE_START;
    state->keyboardMapSerial++;
    BrowserInitModifierMap(state);
}

int
BrowserIsUnicodeKeySym(
    KeySym keySym)
{
    return (((unsigned int)keySym & 0xff000000U)
	    == X11_WASM_UNICODE_KEYSYM_BASE);
}

void
BrowserRememberKeycode(
    unsigned int keycode,
    KeySym keySym)
{
    if ((keycode <= X11_WASM_MAX_KEYCODE) && (keySym != NoSymbol)) {
	if (x11wasm_browserDisplay.keycodeMapExplicit[keycode]) {
	    return;
	}
	if (x11wasm_browserDisplay.keycodeMap[keycode][0] == keySym) {
	    return;
	}
	x11wasm_browserDisplay.keycodeMap[keycode][0] = keySym;
	x11wasm_browserDisplay.keycodeMap[keycode][1] = NoSymbol;
	x11wasm_browserDisplay.keyboardMapSerial++;
    }
}

static KeySym *
BrowserKeycodeLevelSlot(unsigned int keycode, int level)
{
    X11WasmDisplayState *state = &x11wasm_browserDisplay;

    if (level < X11_WASM_KEYSYMS_PER_KEYCODE) {
	return &state->keycodeMap[keycode][level];
    }
    return &state->extraKeycodeLevels[level - X11_WASM_KEYSYMS_PER_KEYCODE][keycode];
}

int
BrowserSetKeycodeMapping(
    unsigned int keycode,
    const KeySym *keysyms,
    int keysymsPerKeycode)
{
    int level;
    int changed = 0;

    if ((keycode < X11_WASM_MIN_KEYCODE) || (keycode > X11_WASM_MAX_KEYCODE)
	    || (keysyms == NULL) || (keysymsPerKeycode <= 0)) {
	return 0;
    }
    for (level = 0; level < x11wasm_browserDisplay.keysymsPerKeycode; level++) {
	KeySym *slot = BrowserKeycodeLevelSlot(keycode, level);
	KeySym keySym = (level < keysymsPerKeycode)
		? keysyms[level] : NoSymbol;

	if (*slot != keySym) {
	    *slot = keySym;
	    changed = 1;
	}
    }
    if (!x11wasm_browserDisplay.keycodeMapExplicit[keycode]) {
	x11wasm_browserDisplay.keycodeMapExplicit[keycode] = 1;
	changed = 1;
    }
    return changed;
}

void
BrowserClearKeycodeRange(
    unsigned int firstKeycode,
    unsigned int count)
{
    unsigned int first;
    unsigned int last;
    unsigned int keycode;

    if (count == 0) {
	return;
    }
    first = (firstKeycode < X11_WASM_MIN_KEYCODE)
	    ? X11_WASM_MIN_KEYCODE : firstKeycode;
    if (first > X11_WASM_MAX_KEYCODE) {
	return;
    }
    last = firstKeycode + count - 1;
    if ((last < firstKeycode) || (last > X11_WASM_MAX_KEYCODE)) {
	last = X11_WASM_MAX_KEYCODE;
    }
    for (keycode = first; keycode <= last; keycode++) {
	if (!x11wasm_browserDisplay.keycodeMapExplicit[keycode]) {
	    x11wasm_browserDisplay.keycodeMap[keycode][0] = NoSymbol;
	    x11wasm_browserDisplay.keycodeMap[keycode][1] = NoSymbol;
	}
    }
    x11wasm_browserDisplay.keyboardMapSerial++;
}

unsigned int
BrowserKnownKeycodeForKeySym(
    KeySym keySym)
{
    switch (keySym) {
    case XK_Shift_L:
	return X11_WASM_KEYCODE_SHIFT;
    case XK_Shift_R:
	return X11_WASM_KEYCODE_SHIFT_RIGHT;
    case XK_Control_L:
	return X11_WASM_KEYCODE_CONTROL;
    case XK_Control_R:
	return X11_WASM_KEYCODE_CONTROL_RIGHT;
    case XK_Alt_L:
	return X11_WASM_KEYCODE_ALT;
    case XK_Alt_R:
	return X11_WASM_KEYCODE_ALT_RIGHT;
    case XK_Caps_Lock:
    case XK_Shift_Lock:
	return X11_WASM_KEYCODE_CAPS_LOCK;
    case XK_Meta_L:
	return X11_WASM_KEYCODE_META;
    case XK_Meta_R:
	return X11_WASM_KEYCODE_META_RIGHT;
    case XK_Num_Lock:
	return X11_WASM_KEYCODE_NUM_LOCK;
    case XK_Mode_switch:
	return X11_WASM_KEYCODE_MODE_SWITCH;
    default:
	return 0;
    }
}

KeySym
BrowserKnownKeySymForKeycode(
    unsigned int keycode)
{
    switch (keycode) {
    case X11_WASM_KEYCODE_SHIFT:
	return XK_Shift_L;
    case X11_WASM_KEYCODE_SHIFT_RIGHT:
	return XK_Shift_R;
    case X11_WASM_KEYCODE_CONTROL:
	return XK_Control_L;
    case X11_WASM_KEYCODE_CONTROL_RIGHT:
	return XK_Control_R;
    case X11_WASM_KEYCODE_ALT:
	return XK_Alt_L;
    case X11_WASM_KEYCODE_ALT_RIGHT:
	return XK_Alt_R;
    case X11_WASM_KEYCODE_CAPS_LOCK:
	return XK_Caps_Lock;
    case X11_WASM_KEYCODE_META:
	return XK_Meta_L;
    case X11_WASM_KEYCODE_META_RIGHT:
	return XK_Meta_R;
    case X11_WASM_KEYCODE_NUM_LOCK:
	return XK_Num_Lock;
    case X11_WASM_KEYCODE_MODE_SWITCH:
	return XK_Mode_switch;
    default:
	return NoSymbol;
    }
}

static int
BrowserCanAssignKeycode(
    unsigned int keycode)
{
    return keycode >= X11_WASM_MIN_KEYCODE && keycode <= X11_WASM_MAX_KEYCODE
	    && !x11wasm_browserDisplay.keycodeMapExplicit[keycode]
	    && BrowserKnownKeySymForKeycode(keycode) == NoSymbol
	    && BrowserBaseAsciiKeySymForKeycode(keycode) == NoSymbol;
}

unsigned int
BrowserNextSyntheticKeycode(void)
{
    unsigned int start = x11wasm_browserDisplay.nextSyntheticKeycode;

    do {
	unsigned int keycode = x11wasm_browserDisplay.nextSyntheticKeycode++;

	if (x11wasm_browserDisplay.nextSyntheticKeycode > X11_WASM_MAX_KEYCODE) {
	    x11wasm_browserDisplay.nextSyntheticKeycode = X11_WASM_SYNTHETIC_KEYCODE_START;
	}
	if (BrowserCanAssignKeycode(keycode)) {
	    return keycode;
	}
    } while (x11wasm_browserDisplay.nextSyntheticKeycode != start);
    return 0;
}

KeySym
BrowserUnshiftedAsciiKeySym(
    KeySym keySym)
{
    if ((keySym >= XK_A) && (keySym <= XK_Z)) {
	return keySym + (XK_a - XK_A);
    }
    if (((keySym >= XK_a) && (keySym <= XK_z))
	    || ((keySym >= XK_0) && (keySym <= XK_9))
	    || (keySym == XK_space)) {
	return keySym;
    }
    switch (keySym) {
    case XK_exclam: return XK_1;
    case XK_at: return XK_2;
    case XK_numbersign: return XK_3;
    case XK_dollar: return XK_4;
    case XK_percent: return XK_5;
    case XK_asciicircum: return XK_6;
    case XK_ampersand: return XK_7;
    case XK_asterisk: return XK_8;
    case XK_parenleft: return XK_9;
    case XK_parenright: return XK_0;
    case XK_minus:
    case XK_underscore:
	return XK_minus;
    case XK_equal:
    case XK_plus:
	return XK_equal;
    case XK_bracketleft:
    case XK_braceleft:
	return XK_bracketleft;
    case XK_bracketright:
    case XK_braceright:
	return XK_bracketright;
    case XK_backslash:
    case XK_bar:
	return XK_backslash;
    case XK_semicolon:
    case XK_colon:
	return XK_semicolon;
    case XK_apostrophe:
    case XK_quotedbl:
	return XK_apostrophe;
    case XK_comma:
    case XK_less:
	return XK_comma;
    case XK_period:
    case XK_greater:
	return XK_period;
    case XK_slash:
    case XK_question:
	return XK_slash;
    case XK_grave:
    case XK_asciitilde:
	return XK_grave;
    default:
	return NoSymbol;
    }
}

KeySym
BrowserShiftedAsciiKeySym(
    KeySym baseKeySym)
{
    if ((baseKeySym >= XK_a) && (baseKeySym <= XK_z)) {
	return baseKeySym - (XK_a - XK_A);
    }
    switch (baseKeySym) {
    case XK_1: return XK_exclam;
    case XK_2: return XK_at;
    case XK_3: return XK_numbersign;
    case XK_4: return XK_dollar;
    case XK_5: return XK_percent;
    case XK_6: return XK_asciicircum;
    case XK_7: return XK_ampersand;
    case XK_8: return XK_asterisk;
    case XK_9: return XK_parenleft;
    case XK_0: return XK_parenright;
    case XK_minus: return XK_underscore;
    case XK_equal: return XK_plus;
    case XK_bracketleft: return XK_braceleft;
    case XK_bracketright: return XK_braceright;
    case XK_backslash: return XK_bar;
    case XK_semicolon: return XK_colon;
    case XK_apostrophe: return XK_quotedbl;
    case XK_comma: return XK_less;
    case XK_period: return XK_greater;
    case XK_slash: return XK_question;
    case XK_grave: return XK_asciitilde;
    case XK_space: return XK_space;
    default:
	return NoSymbol;
    }
}

unsigned int
BrowserAsciiKeycodeFromKeySym(
    KeySym keySym)
{
    KeySym baseKeySym = BrowserUnshiftedAsciiKeySym(keySym);

    if (baseKeySym == NoSymbol) {
	return 0;
    }
    if ((baseKeySym >= XK_a) && (baseKeySym <= XK_z)) {
	return (unsigned int)(baseKeySym - (XK_a - XK_A));
    }
    switch (baseKeySym) {
    case XK_minus: return X11_WASM_KEYCODE_MINUS;
    case XK_equal: return X11_WASM_KEYCODE_EQUAL;
    case XK_bracketleft: return X11_WASM_KEYCODE_BRACKET_LEFT;
    case XK_bracketright: return X11_WASM_KEYCODE_BRACKET_RIGHT;
    case XK_backslash: return X11_WASM_KEYCODE_BACKSLASH;
    case XK_semicolon: return X11_WASM_KEYCODE_SEMICOLON;
    case XK_apostrophe: return X11_WASM_KEYCODE_APOSTROPHE;
    case XK_comma: return X11_WASM_KEYCODE_COMMA;
    case XK_period: return X11_WASM_KEYCODE_PERIOD;
    case XK_slash: return X11_WASM_KEYCODE_SLASH;
    case XK_grave: return X11_WASM_KEYCODE_GRAVE;
    default:
	break;
    }
    return (unsigned int)baseKeySym;
}

KeySym
BrowserBaseAsciiKeySymForKeycode(
    unsigned int keycode)
{
    if ((keycode >= XK_A) && (keycode <= XK_Z)) {
	return (KeySym)(keycode + (XK_a - XK_A));
    }
    if ((keycode >= XK_a) && (keycode <= XK_z)) {
	return (KeySym)keycode;
    }
    if (((keycode >= XK_0) && (keycode <= XK_9))
	    || (keycode == XK_space)) {
	return (KeySym)keycode;
    }
    switch (keycode) {
    case X11_WASM_KEYCODE_MINUS: return XK_minus;
    case X11_WASM_KEYCODE_EQUAL: return XK_equal;
    case X11_WASM_KEYCODE_BRACKET_LEFT: return XK_bracketleft;
    case X11_WASM_KEYCODE_BRACKET_RIGHT: return XK_bracketright;
    case X11_WASM_KEYCODE_BACKSLASH: return XK_backslash;
    case X11_WASM_KEYCODE_SEMICOLON: return XK_semicolon;
    case X11_WASM_KEYCODE_APOSTROPHE: return XK_apostrophe;
    case X11_WASM_KEYCODE_COMMA: return XK_comma;
    case X11_WASM_KEYCODE_PERIOD: return XK_period;
    case X11_WASM_KEYCODE_SLASH: return XK_slash;
    case X11_WASM_KEYCODE_GRAVE: return XK_grave;
    default:
	break;
    }
    return NoSymbol;
}

KeySym
BrowserLookupDeviceKeySym(
    unsigned int keycode, int index, int width,
    const KeySym base[256][2], const unsigned char explicitMap[256],
    const KeySym (*extra)[256])
{
    KeySym baseKeySym = BrowserBaseAsciiKeySymForKeycode(keycode);
    KeySym knownKeySym;

    if (index < 0 || index >= width
	    || keycode > X11_WASM_MAX_KEYCODE) {
	return NoSymbol;
    }
    if (index >= X11_WASM_KEYSYMS_PER_KEYCODE
	    || explicitMap[keycode]) {
	return index < X11_WASM_KEYSYMS_PER_KEYCODE ? base[keycode][index]
                : extra[index - X11_WASM_KEYSYMS_PER_KEYCODE][keycode];
    }
    if (baseKeySym != NoSymbol) {
	if (index & 1) {
	    KeySym shiftedKeySym = BrowserShiftedAsciiKeySym(baseKeySym);

	    if (shiftedKeySym != NoSymbol) {
		return shiftedKeySym;
	    }
	}
	return baseKeySym;
    }
    knownKeySym = BrowserKnownKeySymForKeycode(keycode);
    if (knownKeySym != NoSymbol) {
	return knownKeySym;
    }
    if ((keycode <= X11_WASM_MAX_KEYCODE)
	    && (index == 0)
	    && (base[keycode][0] != NoSymbol)) {
	return base[keycode][0];
    }
    if ((keycode >= X11_WASM_MIN_KEYCODE)
	    && (keycode <= X11_WASM_MAX_KEYCODE)) {
	return (KeySym)keycode;
    }
    return NoSymbol;
}

KeySym
BrowserKeySymForKeycodeLevel(unsigned int keycode, int index)
{
    X11WasmDisplayState *s = &x11wasm_browserDisplay;
    return BrowserLookupDeviceKeySym(keycode, index, s->keysymsPerKeycode,
            s->keycodeMap, s->keycodeMapExplicit, s->extraKeycodeLevels);
}

unsigned int
BrowserKeycodeFromKeySym(
    KeySym keySym)
{
    unsigned int keycode;
    int level;

    if (keySym == NoSymbol) {
	return 0;
    }
    for (keycode = X11_WASM_MIN_KEYCODE; keycode <= X11_WASM_MAX_KEYCODE;
	    keycode++) {
	if (!x11wasm_browserDisplay.keycodeMapExplicit[keycode]) {
	    continue;
	}
	for (level = 0; level < x11wasm_browserDisplay.keysymsPerKeycode; level++) {
	    if (BrowserKeySymForKeycodeLevel(keycode, level) == keySym) {
		return keycode;
	    }
	}
    }
    for (keycode = X11_WASM_MIN_KEYCODE; keycode <= X11_WASM_MAX_KEYCODE;
	    keycode++) {
	if (x11wasm_browserDisplay.keycodeMap[keycode][0] == keySym
		&& BrowserCanAssignKeycode(keycode)) {
	    return keycode;
	}
    }
    keycode = BrowserKnownKeycodeForKeySym(keySym);
    if (keycode == 0) {
	keycode = BrowserAsciiKeycodeFromKeySym(keySym);
    }
    if (keycode != 0) {
	if (x11wasm_browserDisplay.keycodeMapExplicit[keycode]) {
	    return 0;
	}
	for (level = 0; level < X11_WASM_KEYSYMS_PER_KEYCODE; level++) {
	    if (BrowserKeySymForKeycodeLevel(keycode, level) == keySym) {
		BrowserRememberKeycode(keycode, keySym);
		return keycode;
	    }
	}
    }
    keycode = (unsigned int)keySym & 0xffU;
    if (BrowserIsUnicodeKeySym(keySym) || !BrowserCanAssignKeycode(keycode)) {
	keycode = BrowserNextSyntheticKeycode();
    }
    if (keycode == 0) {
	return 0;
    }
    BrowserRememberKeycode(keycode, keySym);
    return keycode;
}

unsigned int
BrowserNormalizeKeycode(
    unsigned int keycode,
    KeySym keySym)
{
    if ((keycode < X11_WASM_MIN_KEYCODE)
	    || (keycode > X11_WASM_MAX_KEYCODE)) {
	return BrowserKeycodeFromKeySym(keySym);
    }
    BrowserRememberKeycode(keycode, keySym);
    return keycode;
}
