#ifndef X11WASM_BROWSER_POINTER_INPUT_INT_H
#define X11WASM_BROWSER_POINTER_INPUT_INT_H

#include "XlibInt.h"

static inline int
BrowserDeferPointerInput(int type, Window window, int detail, unsigned int state,
        int x, int y, Time time)
{
    BrowserGrabInput input = {type, window, detail, state, x, y, time};
    return BrowserHoldGrabInput(BrowserPointerDevice, &input);
}

static inline unsigned int
BrowserMappedPointerButton(
    unsigned int button)
{
    if ((button >= Button1)
	    && (button <= (unsigned int)x11wasm_browserDisplay.pointerMapCount)) {
	return x11wasm_browserDisplay.pointerMap[button - Button1];
    }
    return button;
}

static inline unsigned int
BrowserPointerPostStateForButtonEvent(
    int type,
    unsigned int button,
    unsigned int state)
{
    unsigned int mask = BrowserPointerButtonMask(button);

    if (type == ButtonPress) {
	return state | mask;
    }
    if (type == ButtonRelease) {
	return state & ~mask;
    }
    return state;
}

#endif
