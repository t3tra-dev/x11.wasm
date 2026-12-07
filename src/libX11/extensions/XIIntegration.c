#include "browser/EventInt.h"
#include "browser/XInputHooks.h"
#include "extensions/XIDevice.h"
#include "extensions/XIEvents.h"
#include "extensions/XIFeedback.h"
#include "extensions/XIGrabs.h"
#include "protocol-server/WireInt.h"

static int PointerInput(int type, unsigned detail, unsigned state, int x, int y, Time time)
{
    XID id = BrowserXiCorePointer == BROWSER_XI_POINTER ? BROWSER_XI_CORE_POINTER : BROWSER_XI_POINTER;
    int offset = type == MotionNotify ? XI_DeviceMotionNotify :
            (type == ButtonPress ? XI_DeviceButtonPress : XI_DeviceButtonRelease);
    int axes[] = { x, y };
    return BrowserXIInput(id, BROWSER_XI_EVENT + offset, detail, state, x, y, time, 0, 2, axes);
}

static int KeyInput(int type, unsigned code, unsigned state, int x, int y, Time time)
{
    XID id = BrowserXiCoreKeyboard == BROWSER_XI_KEYBOARD ? BROWSER_XI_CORE_KEYBOARD : BROWSER_XI_KEYBOARD;
    int offset = type == KeyPress ? XI_DeviceKeyPress : XI_DeviceKeyRelease;
    return BrowserXIInput(id, BROWSER_XI_EVENT + offset, code, state, x, y, time, 0, 0, NULL);
}

static XID CoreDevice(BrowserGrabDevice device)
{
    return device == BrowserKeyboardDevice ? BrowserXiCoreKeyboard : BrowserXiCorePointer;
}

static int GrabStatus(Display *display, BrowserGrabDevice device)
{
    return BrowserXIGrabStatus(display, CoreDevice(device));
}

static int Frozen(BrowserGrabDevice device)
{
    return BrowserXIIsFrozen(CoreDevice(device));
}

static void Enter(Window window, Time time)
{
    for (XID id = BROWSER_XI_CORE_POINTER; id <= BROWSER_XI_KEYBOARD; ++id) {
        if (id == BrowserXiCorePointer || id == BrowserXiCoreKeyboard) continue;
        BrowserXIResetMotionHint(NULL, id);
        BrowserXIStateNotify(id, window, time);
    }
}

void BrowserXIFocusTransition(XID device, Window from, Window to, Time time, int mode)
{
    if (from == FollowKeyboard) from = x11wasm_browserDisplay.focusWindow;
    if (to == FollowKeyboard) to = x11wasm_browserDisplay.focusWindow;
    BrowserQueueDeviceFocusPath(device, from, to, time, mode);
}

static void CoreFocus(Window from, Window to, Time time, int mode)
{
    if (mode != NotifyNormal && mode != NotifyWhileGrabbed) return;
    for (XID id = BROWSER_XI_CORE_POINTER; id <= BROWSER_XI_KEYBOARD; ++id) {
        if (id != BrowserXiCorePointer && id != BrowserXiCoreKeyboard &&
                BrowserXIDeviceRawFocus(id) == FollowKeyboard)
            BrowserXIFocusTransition(id, from, to, time, mode);
    }
}

static void DeviceFocus(XID device, Window window, int type, int detail, Time time, int mode)
{
    XEvent event = {0};
    XDeviceFocusChangeEvent *focus = (XDeviceFocusChangeEvent *)&event;
    focus->type = BROWSER_XI_EVENT + (type == FocusIn ? XI_DeviceFocusIn : XI_DeviceFocusOut);
    focus->deviceid = device;
    focus->window = window;
    focus->mode = mode;
    focus->detail = detail;
    focus->time = BrowserRequestEffectiveTime(time);
    BrowserXINotify(device, window, &event);
    if (type == FocusIn) BrowserXIStateNotify(device, window, focus->time);
}

static void UnmapWindow(Window window)
{
    BrowserXIUnmapInputWindow(window);
    BrowserXIDeviceRevertFocus(window);
}

static void CloseClient(BrowserClient *client)
{
    BrowserXICloseInputClient(client->display);
    client->xiOpenDevices = 0;
}

static void Reset(void)
{
    BrowserXiCorePointer = BROWSER_XI_CORE_POINTER;
    BrowserXiCoreKeyboard = BROWSER_XI_CORE_KEYBOARD;
    BrowserXIDeviceReset();
    BrowserXIResetFeedback();
}

static const char *ErrorText(int code)
{
    switch (code) {
    case BROWSER_XI_ERROR + XI_BadDevice: return "XI_BadDevice (invalid Device parameter)";
    case BROWSER_XI_ERROR + XI_BadEvent: return "XI_BadEvent (invalid Event parameter)";
    case BROWSER_XI_ERROR + XI_BadMode: return "XI_BadMode (invalid Mode parameter)";
    case BROWSER_XI_ERROR + XI_DeviceBusy: return "XI_DeviceBusy";
    case BROWSER_XI_ERROR + XI_BadClass: return "XI_BadClass (invalid Class parameter)";
    default: return NULL;
    }
}

static int ErrorCode(const char *name, int *code)
{
    /* XErrorDB names an extension error by its zero-based offset. */
    if (strncmp(name, INAME ".", sizeof(INAME))) return 0;
    const char *offset = name + sizeof(INAME);
    if (offset[0] < '0' || offset[0] > '0' + XI_BadClass || offset[1]) return 0;
    *code = BROWSER_XI_ERROR + offset[0] - '0';
    return 1;
}

int X11WasmInstallXInput(void)
{
    static const X11WasmExtensionInfo info = {INAME, BROWSER_XI_OPCODE, BROWSER_XI_EVENT, BROWSER_XI_ERROR};
    static const BrowserXInputHooks hooks = {
        .pointerInput = PointerInput,
        .keyInput = KeyInput,
        .grabStatus = GrabStatus,
        .frozen = Frozen,
        .grabReported = BrowserXICoreGrabReported,
        .grabEnded = BrowserXICoreGrabEnded,
        .enter = Enter,
        .coreFocus = CoreFocus,
        .deviceFocus = DeviceFocus,
        .unmapWindow = UnmapWindow,
        .destroyWindow = BrowserXIDestroyInputWindow,
        .closeClient = CloseClient,
        .reset = Reset,
        .writeEvent = WireXIWriteEvent,
        .errorText = ErrorText,
        .errorCode = ErrorCode,
        .fakeDeviceInput = BrowserXIFakeDeviceInput,
    };
    return X11WasmRegisterExtension(&info, WireXI, &hooks);
}
