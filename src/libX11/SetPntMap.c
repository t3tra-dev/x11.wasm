#include "XlibInt.h"

int
XChangeKeyboardMapping(
    Display *display,
    int firstKeycode,
    int keysymsPerKeycode,
    KeySym *keysyms,
    int numCodes)
{
    BrowserFlushPixmapRequests(display);
    int i;
    X11WasmDisplayState *state = &x11wasm_browserDisplay;
    int changed = 0;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if ((keysymsPerKeycode <= 0) || (keysymsPerKeycode > 255)
	    || (numCodes <= 0)
	    || (firstKeycode < display->min_keycode)
	    || (numCodes > display->max_keycode - firstKeycode + 1)
	    || (keysyms == NULL)) {
	(void)BrowserReportXError(display, BadValue, (XID)firstKeycode,
		X11_WASM_XREQ_CHANGE_KEYBOARD_MAPPING, 0);
	return Success;
    }
    if (keysymsPerKeycode > state->keysymsPerKeycode) {
	int oldLevels = state->keysymsPerKeycode - X11_WASM_KEYSYMS_PER_KEYCODE;
	int newLevels = keysymsPerKeycode - X11_WASM_KEYSYMS_PER_KEYCODE;
	KeySym (*levels)[256] = realloc(state->extraKeycodeLevels,
		newLevels * sizeof(*levels));

	if (!levels) {
	    (void)BrowserReportXError(display, BadAlloc, (XID)firstKeycode,
		    X11_WASM_XREQ_CHANGE_KEYBOARD_MAPPING, 0);
	    return Success;
	}
	memset(levels + oldLevels, 0, (newLevels - oldLevels) * sizeof(*levels));
	state->extraKeycodeLevels = levels;
	state->keysymsPerKeycode = keysymsPerKeycode;
    }
    for (i = 0; i < numCodes; i++) {
	changed += BrowserSetKeycodeMapping((unsigned int)firstKeycode
		+ (unsigned int)i, keysyms + i * keysymsPerKeycode,
		keysymsPerKeycode);
    }
    if (changed > 0) {
	x11wasm_browserDisplay.keyboardMapSerial++;
    }
    (void)BrowserQueueMappingNotify(MappingKeyboard, firstKeycode, numCodes);
    return XNoOp(display);
}

static int
BrowserPointerMappingIsBusy(
    const unsigned char *map,
    int nmap)
{
    int i;

    for (i = 0; i < nmap; i++) {
	unsigned int oldMask;
	unsigned int newMask;

	if (map[i] == x11wasm_browserDisplay.pointerMap[i]) {
	    continue;
	}
	oldMask = BrowserPointerButtonMask(x11wasm_browserDisplay.pointerMap[i]);
	newMask = BrowserPointerButtonMask(map[i]);
	if (x11wasm_browserDisplay.pointerState & (oldMask | newMask)) {
	    return 1;
	}
    }
    return 0;
}

int
XSetPointerMapping(
    Display *display,
    _Xconst unsigned char *map,
    int nmap)
{
    BrowserFlushPixmapRequests(display);
    int i;
    int j;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if ((BrowserClientForDisplay(display) == NULL)
	    || ((nmap > 0) && (map == NULL))) {
	(void)XNoOp(display);
	return MappingFailed;
    }
    if (!BrowserValueOrError(&display, nmap,
	    nmap == x11wasm_browserDisplay.pointerMapCount,
	    X11_WASM_XREQ_SET_POINTER_MAPPING)) {
	/* Xlib reports the X error to its handler; no status reply was received. */
	return MappingSuccess;
    }
    for (i = 0; i < nmap; i++) {
	if (map[i] == 0) {
	    continue;
	}
	for (j = i + 1; j < nmap; j++) {
	    if (map[i] == map[j]) {
		(void)BrowserValueOrError(&display, (long)map[i], 0,
			X11_WASM_XREQ_SET_POINTER_MAPPING);
		return MappingSuccess;
	    }
	}
    }
    if (BrowserPointerMappingIsBusy(map, nmap)) {
	(void)XNoOp(display);
	return MappingBusy;
    }
    memcpy(x11wasm_browserDisplay.pointerMap, map, (size_t)nmap);
    (void)BrowserQueueMappingNotify(MappingPointer, 0, 0);
    (void)XNoOp(display);
    return MappingSuccess;
}
