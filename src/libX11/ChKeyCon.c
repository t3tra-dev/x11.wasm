#include "XlibInt.h"

static int
BrowserKeyboardPercentIsValid(
    int value)
{
    return (value == -1) || ((value >= 0) && (value <= 100));
}

static int
BrowserKeyboardAutoRepeatModeIsValid(
    int mode)
{
    return (mode == AutoRepeatModeOff) || (mode == AutoRepeatModeOn)
	    || (mode == AutoRepeatModeDefault);
}

static void
BrowserSetKeyBit(
    char bits[32],
    unsigned int keycode,
    int enabled)
{
    unsigned int index;
    unsigned char mask;

    if (keycode > X11_WASM_MAX_KEYCODE) {
	return;
    }
    index = keycode >> 3;
    mask = (unsigned char)(1U << (keycode & 7U));
    if (enabled) {
	bits[index] = (char)((unsigned char)bits[index] | mask);
    } else {
	bits[index] = (char)((unsigned char)bits[index] & ~mask);
    }
}

int
XChangeKeyboardControl(
    Display *display,
    unsigned long valueMask,
    XKeyboardControl *values)
{
    unsigned long validMask = KBKeyClickPercent | KBBellPercent | KBBellPitch
	    | KBBellDuration | KBLed | KBLedMode | KBKey
	    | KBAutoRepeatMode;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (!BrowserValueOrError(&display, (long)(valueMask & ~validMask),
	    (valueMask & ~validMask) == 0UL,
	    X11_WASM_XREQ_CHANGE_KEYBOARD_CONTROL)) {
	return Success;
    }
    if ((valueMask != 0UL) && (values == NULL)) {
	(void)BrowserValueOrError(&display, 0, 0,
		X11_WASM_XREQ_CHANGE_KEYBOARD_CONTROL);
	return Success;
    }
    if (valueMask == 0UL) {
	return XNoOp(display);
    }
    if ((valueMask & KBKeyClickPercent)
	    && !BrowserValueOrError(&display, values->key_click_percent,
		    BrowserKeyboardPercentIsValid(values->key_click_percent),
		    X11_WASM_XREQ_CHANGE_KEYBOARD_CONTROL)) {
	return Success;
    }
    if ((valueMask & KBBellPercent)
	    && !BrowserValueOrError(&display, values->bell_percent,
		    BrowserKeyboardPercentIsValid(values->bell_percent),
		    X11_WASM_XREQ_CHANGE_KEYBOARD_CONTROL)) {
	return Success;
    }
    if ((valueMask & KBBellPitch)
	    && !BrowserValueOrError(&display, values->bell_pitch,
		    values->bell_pitch >= -1,
		    X11_WASM_XREQ_CHANGE_KEYBOARD_CONTROL)) {
	return Success;
    }
    if ((valueMask & KBBellDuration)
	    && !BrowserValueOrError(&display, values->bell_duration,
		    values->bell_duration >= -1,
		    X11_WASM_XREQ_CHANGE_KEYBOARD_CONTROL)) {
	return Success;
    }
    if (((valueMask & KBLed) && !(valueMask & KBLedMode))
	    || ((valueMask & KBKey) && !(valueMask & KBAutoRepeatMode))) {
	(void)BrowserReportXError(display, BadMatch, 0,
		X11_WASM_XREQ_CHANGE_KEYBOARD_CONTROL, 0);
	return Success;
    }
    if ((valueMask & KBLed)
	    && !BrowserValueOrError(&display, values->led,
		    (values->led >= 1) && (values->led <= 32),
		    X11_WASM_XREQ_CHANGE_KEYBOARD_CONTROL)) {
	return Success;
    }
    if ((valueMask & KBLedMode)
	    && !BrowserValueOrError(&display, values->led_mode,
		    (values->led_mode == LedModeOff)
		    || (values->led_mode == LedModeOn),
		    X11_WASM_XREQ_CHANGE_KEYBOARD_CONTROL)) {
	return Success;
    }
    if ((valueMask & KBKey)
	    && !BrowserValueOrError(&display, values->key,
		    (values->key >= display->min_keycode)
		    && (values->key <= display->max_keycode),
		    X11_WASM_XREQ_CHANGE_KEYBOARD_CONTROL)) {
	return Success;
    }
    if ((valueMask & KBAutoRepeatMode)
	    && !BrowserValueOrError(&display, values->auto_repeat_mode,
		    BrowserKeyboardAutoRepeatModeIsValid(
			    values->auto_repeat_mode),
		    X11_WASM_XREQ_CHANGE_KEYBOARD_CONTROL)) {
	return Success;
    }

    if (BrowserClientForDisplay(display) != NULL) {
	if (valueMask & KBKeyClickPercent) {
	    x11wasm_browserDisplay.keyClickPercent =
		    (values->key_click_percent == -1) ? 0
		    : values->key_click_percent;
	}
	if (valueMask & KBBellPercent) {
	    x11wasm_browserDisplay.bellPercent =
		    (values->bell_percent == -1) ? 50 : values->bell_percent;
	}
	if (valueMask & KBBellPitch) {
	    x11wasm_browserDisplay.bellPitch =
		    (values->bell_pitch == -1) ? 400
		    : (unsigned int)values->bell_pitch;
	}
	if (valueMask & KBBellDuration) {
	    x11wasm_browserDisplay.bellDuration =
		    (values->bell_duration == -1) ? 100
		    : (unsigned int)values->bell_duration;
	}
	if (valueMask & KBLedMode) {
	    unsigned long ledMask = (valueMask & KBLed)
		    ? 1UL << (values->led - 1) : 0xffffffffUL;

	    if (values->led_mode == LedModeOn) {
		x11wasm_browserDisplay.ledMask |= ledMask;
	    } else {
		x11wasm_browserDisplay.ledMask &= ~ledMask;
	    }
	}
	if (valueMask & KBAutoRepeatMode) {
	    int repeatOn = values->auto_repeat_mode != AutoRepeatModeOff;

	    if (valueMask & KBKey) {
		BrowserSetKeyBit(x11wasm_browserDisplay.autoRepeats,
			(unsigned int)values->key, repeatOn);
	    } else {
		x11wasm_browserDisplay.globalAutoRepeat = repeatOn
			? AutoRepeatModeOn : AutoRepeatModeOff;
	    }
	}
    }
    return XNoOp(display);
}
