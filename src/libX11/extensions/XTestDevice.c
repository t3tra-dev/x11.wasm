#include "XTestDevice.h"
#include "XIDevice.h"
#include "XIEvents.h"
#include <X11/extensions/xtestproto.h>

static void DeviceInputError(Display *display, int code, XID value)
{
    BrowserReportXError(display, code, value, X11_WASM_XTEST_MAJOR_OPCODE, X_XTestFakeInput);
}

int BrowserXIFakeDeviceInput(const BrowserXTestDeviceCallbacks *callbacks, Display *d,
        XID id, int type, unsigned detail, int first, int count, const int *axes, uint32_t delay)
{
    BrowserInitDisplay();
    int offset = type - BROWSER_XI_EVENT;
    int key = offset == XI_DeviceKeyPress || offset == XI_DeviceKeyRelease;
    int button = offset == XI_DeviceButtonPress || offset == XI_DeviceButtonRelease;
    int motion = offset == XI_DeviceMotionNotify;
    int pointer = BrowserXiIsPointer(id);
    if (!pointer && !BrowserXiIsKeyboard(id)) {
        DeviceInputError(d, BROWSER_XI_ERROR + XI_BadDevice, id);
        return 1;
    }
    if (!((key && !pointer) || ((button || motion) && pointer))) {
        /* Neither browser device advertises a proximity class. */
        DeviceInputError(d, BadValue, type);
        return 1;
    }
    if ((key && (detail < X11_WASM_MIN_KEYCODE || detail > X11_WASM_MAX_KEYCODE))
            || (button && (!detail || detail > BrowserXIButtons)) || (motion && detail > 1)) {
        DeviceInputError(d, BadValue, detail);
        return 1;
    }
    if (motion && !count) {
        DeviceInputError(d, BadLength, 0);
        return 1;
    }
    if (first < 0 || first > BrowserXIAxes || (!motion && first)
            || count < 0 || count > BrowserXIAxes - first
            || (count && (!pointer || !axes))) {
        DeviceInputError(d, BadValue, first);
        return 1;
    }
    if (!callbacks->delay(d, delay)) return 0;
    int px, py, normalized[BrowserXIAxes];
    BrowserPhysicalPointerPosition(&px, &py);
    int coords[] = {px, py};
    for (int i = 0; i < count; i++) {
        int axis = first + i;
        int output = axis == BrowserXICoreAxis(0) ? 0 : 1;
        int64_t value = axes[i];
        if (motion && detail) {
            value += id == BrowserXiCorePointer ? coords[output] : BrowserXIDeviceAxis(id, axis);
        }
        normalized[i] = value < INT_MIN ? INT_MIN : value > INT_MAX ? INT_MAX : (int)value;
        if (id == BrowserXiCorePointer) coords[output] = normalized[i];
    }
    if (id == BrowserXiCoreKeyboard || id == BrowserXiCorePointer) {
        if (motion)
            return callbacks->coreInput(d, MotionNotify, False, None, coords[0], coords[1], 0);
        return callbacks->coreInput(d, KeyPress + offset - XI_DeviceKeyPress, detail, None, 0, 0, 0);
    }
    BrowserResetScreenSaverForInput();
    (void)BrowserXIInput(id, type, detail, x11wasm_browserDisplay.pointerState, px, py,
            CurrentTime, first, count, normalized);
    return 1;
}
