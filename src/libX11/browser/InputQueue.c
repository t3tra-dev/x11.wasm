#include "PointerInputInt.h"
#include "browser/XInputHooks.h"

/* Frozen devices retain raw input. Window selection and coordinate
 * translation take place when input processing resumes under the then
 * active grab. A synthetic SendEvent never passes through this queue. */
typedef struct PendingInput {
    BrowserGrabInput input;
    Window ignoreGrabsThrough;
    struct PendingInput *next;
} PendingInput;

typedef struct {
    PendingInput *head, *tail;
    int step; /* SyncPointer, SyncKeyboard, SyncBoth, or -1 when disarmed. */
    BrowserGrabInput trigger;
} GrabDeviceState;

enum { BrowserPointerWarp = -1 };
static GrabDeviceState grabDevices[2] = {{.step = -1}, {.step = -1}};
static uint64_t inputOrder, dispatchOrder;
static int drainingInput;
static Window replayWindow;

static Display *
GrabOwner(BrowserGrabDevice grab)
{
    return grab == BrowserKeyboardDevice ? x11wasm_browserDisplay.keyboardGrabClient
            : x11wasm_browserDisplay.pointerGrabClient;
}

static int *
GrabModeForDevice(BrowserGrabDevice grab, BrowserGrabDevice device)
{
    if (grab == BrowserKeyboardDevice) {
        return device == BrowserKeyboardDevice ? &x11wasm_browserDisplay.keyboardGrabKeyboardMode
                : &x11wasm_browserDisplay.keyboardGrabPointerMode;
    }
    return device == BrowserKeyboardDevice ? &x11wasm_browserDisplay.pointerGrabKeyboardMode
            : &x11wasm_browserDisplay.pointerGrabPointerMode;
}

static int
FrozenBy(BrowserGrabDevice device, Display *client)
{
    for (int i = BrowserPointerDevice; i <= BrowserKeyboardDevice; i++) {
        Display *owner = GrabOwner(i);
        if (owner && (!client || owner == client) && *GrabModeForDevice(i, device) == GrabModeSync) {
            return 1;
        }
    }
    const BrowserXInputHooks *xi = BrowserXInputExtension();
    return !client && xi && xi->frozen(device);
}

int
BrowserHoldGrabInput(BrowserGrabDevice device, BrowserGrabInput *input)
{
    input->order = dispatchOrder ? dispatchOrder : ++inputOrder;
    if (!FrozenBy(device, NULL)) return 0;
    GrabDeviceState *queue = &grabDevices[device];
    PendingInput *pending = ckalloc(sizeof(*pending));
    pending->input = *input;
    if (!pending->input.time) pending->input.time = x11wasm_eventTime + 1;
    if ((int32_t)(pending->input.time - x11wasm_eventTime) > 0) {
        x11wasm_eventTime = pending->input.time;
    }
    pending->ignoreGrabsThrough = replayWindow;
    if (replayWindow) {
        /* Another client may still have the device frozen. Its eventual
         * thaw must reprocess this original input before the later ones. */
        pending->next = queue->head;
        queue->head = pending;
        if (!queue->tail) queue->tail = pending;
    } else {
        pending->next = NULL;
        if (queue->tail) queue->tail->next = pending;
        else queue->head = pending;
        queue->tail = pending;
    }
    return 1;
}

int
BrowserPhysicalPointerPosition(int *x, int *y)
{
    PendingInput *last = grabDevices[BrowserPointerDevice].tail;
    *x = last ? last->input.rootX : x11wasm_browserDisplay.pointerX;
    *y = last ? last->input.rootY : x11wasm_browserDisplay.pointerY;
    X11WasmResource *pending = last ? BrowserWindowResource(last->input.window) : NULL;
    return pending ? pending->screen : x11wasm_browserDisplay.pointerScreen;
}

void
BrowserResetGrabStep(BrowserGrabDevice device)
{
    grabDevices[device].trigger.type = 0;
    grabDevices[device].step = -1;
}

static void
ThawDevice(Display *client, BrowserGrabDevice device)
{
    for (int grab = BrowserPointerDevice; grab <= BrowserKeyboardDevice; grab++) {
        if (GrabOwner(grab) == client) *GrabModeForDevice(grab, device) = GrabModeAsync;
    }
    if (GrabOwner(device) == client) grabDevices[device].trigger.type = 0;
}

int
BrowserCoreFrozenBy(Display *client, int keyboard)
{
    return FrozenBy(keyboard ? BrowserKeyboardDevice : BrowserPointerDevice, client);
}

void
BrowserCoreThawForXI(Display *client, int pointer, int keyboard)
{
    if (pointer) ThawDevice(client, BrowserPointerDevice);
    if (keyboard) ThawDevice(client, BrowserKeyboardDevice);
    BrowserSyncPointerGrabState();
    BrowserSyncKeyboardGrabState();
}

void
BrowserHoldInputProcessing(void)
{
    drainingInput++;
}

void
BrowserReleaseInputProcessing(void)
{
    drainingInput--;
    BrowserResumeGrabbedInput();
}

void
BrowserGrabInputDelivered(BrowserGrabDevice device, const BrowserGrabInput *input, int delivered)
{
    Display *owner = GrabOwner(device);
    if (!delivered || !owner) return;
    const BrowserXInputHooks *xi = BrowserXInputExtension();
    if (xi) xi->grabReported(owner, device == BrowserKeyboardDevice);
    GrabDeviceState *grab = &grabDevices[device];
    if (grab->step >= 0) {
        *GrabModeForDevice(device, device) = GrabModeSync;
        if (grab->step == SyncBoth) {
            BrowserGrabDevice other = device == BrowserPointerDevice ? BrowserKeyboardDevice : BrowserPointerDevice;
            *GrabModeForDevice(device, other) = GrabModeSync;
            if (GrabOwner(other) == owner) grabDevices[other].step = -1;
        }
        grab->step = -1;
        BrowserSyncPointerGrabState();
        BrowserSyncKeyboardGrabState();
    }
    if (*GrabModeForDevice(device, device) == GrabModeSync) {
        grab->trigger = *input;
        grab->trigger.testInput = 0; /* Replaying a delivered event must not toggle a modifier again. */
        if (!grab->trigger.time) grab->trigger.time = x11wasm_eventTime;
    }
}

int
BrowserReplaySkipsGrab(Window grabWindow)
{
    return replayWindow && BrowserWindowInTree(replayWindow, grabWindow);
}

static void
BrowserApplyPointerWarp(Window root, int x, int y, Time time)
{
    unsigned int state = x11wasm_browserDisplay.pointerState;
    (void)BrowserQueuePointerEventFields(MotionNotify, root,
	    0, state, x, y, time, 0);
    (void)X11WasmJsWarpPointer(x11wasm_browserDisplay.pointerX,
	    x11wasm_browserDisplay.pointerY, (unsigned int)x11wasm_browserDisplay.pointerWindow,
	    (unsigned int)x11wasm_eventTime);
}

void
BrowserQueuePointerWarp(Window root, int x, int y)
{
    if (!BrowserDeferPointerInput(BrowserPointerWarp, root, 0, 0, x, y, CurrentTime))
	BrowserApplyPointerWarp(root, x, y, CurrentTime);
}

static void
DispatchGrabInput(const BrowserGrabInput *input)
{
    uint64_t previousOrder = dispatchOrder;
    dispatchOrder = input->order;
    switch (input->type) {
    case BrowserPointerWarp:
        BrowserApplyPointerWarp(input->window, input->rootX, input->rootY, input->time);
        break;
    case KeyPress:
    case KeyRelease:
        if (input->testInput) {
            BrowserQueueTestKeyInput(input->type, input->window, input->detail,
                    input->rootX, input->rootY, input->time);
        } else if (input->pinned) {
            BrowserQueueKeyEventFieldsAtWindow(input->type, input->window, input->detail,
                    input->keysym, input->state, input->rootX, input->rootY, input->time, input->ime);
        } else {
            BrowserQueueKeyEventFields(input->type, input->window, input->detail,
                    input->keysym, input->state, input->rootX, input->rootY, input->time, input->ime);
        }
        break;
    case EnterNotify:
    case LeaveNotify:
        X11WasmQueueCrossingEvent(input->type, input->window, input->state,
                input->rootX, input->rootY, input->time);
        break;
    case X11_WASM_BROWSER_WHEEL_EVENT:
        X11WasmQueueWheelEvent(input->window, input->detail, input->state,
                input->rootX, input->rootY, input->time);
        break;
    default:
        if (input->testInput) {
            BrowserQueueTestPointerInput(input->type, input->window, input->detail,
                    input->state, input->rootX, input->rootY, input->time);
        } else {
            BrowserQueueCorePointerInput(input->type, input->window, input->detail,
                    input->state, input->rootX, input->rootY, input->time);
        }
    }
    dispatchOrder = previousOrder;
}

void
BrowserResumeGrabbedInput(void)
{
    if (drainingInput) return;
    drainingInput++;
    Time now = x11wasm_eventTime;
    for (;;) {
        GrabDeviceState *next = NULL;
        for (int i = BrowserPointerDevice; i <= BrowserKeyboardDevice; i++) {
            GrabDeviceState *queue = &grabDevices[i];
            if (queue->head && !FrozenBy(i, NULL)
                    && (!next || queue->head->input.order < next->head->input.order)) {
                next = queue;
            }
        }
        if (!next) break;
        PendingInput *entry = next->head;
        next->head = entry->next;
        if (!next->head) next->tail = NULL;
        replayWindow = entry->ignoreGrabsThrough;
        DispatchGrabInput(&entry->input);
        replayWindow = None;
        ckfree(entry);
    }
    if ((int32_t)(now - x11wasm_eventTime) > 0) x11wasm_eventTime = now;
    drainingInput--;
}

void
BrowserAllowGrabbedInput(Display *client, int mode)
{
    if (mode == SyncBoth || mode == AsyncBoth) {
        if (!FrozenBy(BrowserPointerDevice, client) || !FrozenBy(BrowserKeyboardDevice, client)) return;
        for (int i = BrowserPointerDevice; i <= BrowserKeyboardDevice; i++) {
            ThawDevice(client, i);
            if (GrabOwner(i) == client) grabDevices[i].step = mode == SyncBoth ? SyncBoth : -1;
        }
    } else {
        BrowserGrabDevice device = (mode == AsyncKeyboard || mode == SyncKeyboard || mode == ReplayKeyboard)
                ? BrowserKeyboardDevice : BrowserPointerDevice;
        if (!FrozenBy(device, client)) return;
        if (mode != AsyncKeyboard && mode != AsyncPointer && GrabOwner(device) != client) return;
        GrabDeviceState *grab = &grabDevices[device];
        if (mode == ReplayPointer || mode == ReplayKeyboard) {
            if (!grab->trigger.type || *GrabModeForDevice(device, device) != GrabModeSync) return;
            BrowserGrabInput input = grab->trigger;
            Window released = device == BrowserPointerDevice ? x11wasm_browserDisplay.pointerGrabWindow
                    : x11wasm_browserDisplay.keyboardGrabWindow;
            Time now = x11wasm_eventTime;
            drainingInput++;
            ThawDevice(client, device);
            if (device == BrowserPointerDevice) {
                x11wasm_browserDisplay.pointerCaptureWindow = None;
                BrowserDeactivatePointerGrab();
            } else {
                BrowserDeactivateKeyboardGrab();
            }
            replayWindow = released;
            DispatchGrabInput(&input);
            replayWindow = None;
            if ((int32_t)(now - x11wasm_eventTime) > 0) x11wasm_eventTime = now;
            drainingInput--;
        } else {
            ThawDevice(client, device);
            if (GrabOwner(device) == client) grab->step = mode == SyncPointer || mode == SyncKeyboard ? mode : -1;
        }
    }
    BrowserSyncPointerGrabState();
    BrowserSyncKeyboardGrabState();
    BrowserResumeGrabbedInput();
}

/* External button events carry physical button masks. Recover that state for
 * synthetic input even after SetPointerMapping, and include frozen input. */
unsigned int BrowserPhysicalInputState(void)
{
    unsigned state = x11wasm_browserDisplay.pointerState & 0xff;
    for (unsigned button = Button1; button <= Button5; button++) {
        if (x11wasm_browserDisplay.pointerState
                & BrowserPointerButtonMask(BrowserMappedPointerButton(button)))
            state |= BrowserPointerButtonMask(button);
    }
    for (PendingInput *p = grabDevices[BrowserPointerDevice].head; p; p = p->next) {
        const BrowserGrabInput *input = &p->input;
        if (input->type == ButtonPress || input->type == ButtonRelease)
            state = BrowserPointerPostStateForButtonEvent(input->type, input->detail, input->state);
    }
    return state;
}
