#include "XlibInt.h"

int
XGetKeyboardControl(
    Display *display,
    XKeyboardState *valuesReturn)
{
    BrowserFlushPixmapRequests(display);
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if ((BrowserClientForDisplay(display) != NULL) && (valuesReturn != NULL)) {
	valuesReturn->key_click_percent = x11wasm_browserDisplay.keyClickPercent;
	valuesReturn->bell_percent = x11wasm_browserDisplay.bellPercent;
	valuesReturn->bell_pitch = x11wasm_browserDisplay.bellPitch;
	valuesReturn->bell_duration = x11wasm_browserDisplay.bellDuration;
	valuesReturn->led_mask = x11wasm_browserDisplay.ledMask;
	valuesReturn->global_auto_repeat = x11wasm_browserDisplay.globalAutoRepeat;
	memcpy(valuesReturn->auto_repeats, x11wasm_browserDisplay.autoRepeats,
		sizeof(valuesReturn->auto_repeats));
    } else if (valuesReturn != NULL) {
	memset(valuesReturn, 0, sizeof(*valuesReturn));
    }
    return XNoOp(display);
}
