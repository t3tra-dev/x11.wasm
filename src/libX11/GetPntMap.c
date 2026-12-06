#include "XlibInt.h"

KeySym *
XGetKeyboardMapping(
    Display *display,
    KeyCode firstKeycode,
    int keycodeCount,
    int *keysymsPerKeycodeReturn)
{
    BrowserFlushPixmapRequests(display);
    KeySym *mapping;
    int keysymsPerKeycode;
    int i;
    size_t total;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    keysymsPerKeycode = x11wasm_browserDisplay.keysymsPerKeycode;
    if (keysymsPerKeycodeReturn != NULL) {
	*keysymsPerKeycodeReturn = 0;
    }
    if ((keycodeCount <= 0)
	    || (firstKeycode < display->min_keycode)
	    || (keycodeCount
		    > display->max_keycode - (int)firstKeycode + 1)) {
	(void)BrowserReportXError(display, BadValue, (XID)firstKeycode,
		X11_WASM_XREQ_GET_KEYBOARD_MAPPING, 0);
	return NULL;
    }
    total = (size_t)keycodeCount * (size_t)keysymsPerKeycode;
    if (total > ((size_t)INT_MAX / sizeof(KeySym))) {
	(void)BrowserReportXError(display, BadAlloc, (XID)firstKeycode,
		X11_WASM_XREQ_GET_KEYBOARD_MAPPING, 0);
	return NULL;
    }
    mapping = (KeySym *)ckalloc(total * sizeof(KeySym));
    for (i = 0; i < keycodeCount; i++) {
	unsigned int keycode = (unsigned int)firstKeycode + (unsigned int)i;

	for (int level = 0; level < keysymsPerKeycode; level++) {
	    mapping[i * keysymsPerKeycode + level] =
		    BrowserKeySymForKeycodeLevel(keycode, level);
	}
    }
    if (keysymsPerKeycodeReturn != NULL) {
	*keysymsPerKeycodeReturn = keysymsPerKeycode;
    }
    return mapping;
}

int
XGetPointerMapping(
    Display *display,
    unsigned char *mapReturn,
    int nmap)
{
    BrowserFlushPixmapRequests(display);
    int count;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    count = (BrowserClientForDisplay(display) != NULL)
	    ? x11wasm_browserDisplay.pointerMapCount : 0;
    if ((BrowserClientForDisplay(display) != NULL) && (mapReturn != NULL)
	    && (nmap > 0)) {
	int copyCount = (nmap < count) ? nmap : count;

	memcpy(mapReturn, x11wasm_browserDisplay.pointerMap, (size_t)copyCount);
    }
    (void)XNoOp(display);
    return count;
}
