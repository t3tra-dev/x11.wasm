/* XI 1.x device state and controls shared by direct and wire clients. */
#include "XIDevice.h"
#include "XIEvents.h"
#include "XIFeedback.h"

typedef struct {
    int64_t time;
    int axes[BrowserXIAxes];
} MotionSample;

typedef struct {
    int initialized, mode;
    int position[BrowserXIAxes], resolutions[BrowserXIAxes];
    Window focus;
    int revert;
    Time focusTime;
    unsigned char keys[32], physicalButtons;
    MotionSample motion[X11_WASM_MOTION_BUFFER_SIZE];
    unsigned int motionNext, motionCount;
} DeviceState;

typedef struct {
    XButtonState buttons;
    XValuatorState axes;
    int values[BrowserXIAxes];
} PointerStateReply;

/* A timestamp on the wire names the nearest 32-bit epoch. No input can
 * precede the first epoch of this server's lifetime. */
static int64_t motionClock;
static int haveMotionClock;

static int64_t
ResolveMotionTime(Time time, int64_t now)
{
    return time == CurrentTime ? now : now + (int32_t)((uint32_t)time - (uint32_t)now);
}

static int64_t
MotionClock(void)
{
    uint32_t now = BrowserRequestEffectiveTime(CurrentTime);
    if (!haveMotionClock) {
        haveMotionClock = 1;
        motionClock = now;
    } else {
        int64_t observed = ResolveMotionTime(now, motionClock);
        if (observed > motionClock) motionClock = observed;
    }
    return motionClock;
}

static int coreAxes[2] = {0, 1};
static DeviceState devices[BROWSER_XI_KEYBOARD + 1];

static DeviceState *
State(XID id)
{
    DeviceState *s;
    if (!BrowserXiIsKeyboard(id) && !BrowserXiIsPointer(id)) return NULL;
    s = &devices[id];
    if (!s->initialized) {
        s->initialized = 1;
        s->focus = FollowKeyboard;
        s->revert = RevertToNone;
        s->mode = Absolute;
        s->resolutions[0] = s->resolutions[1] = 100;
    }
    return s;
}

static DeviceState *
Require(Display *d, XDevice *dev, int minor, int pointer)
{
    XID id = dev ? dev->device_id : None;
    if (!BrowserXiRequireDevice(d, id, minor)) return NULL;
    if (pointer && !BrowserXiIsPointer(id)) {
        BrowserXiError(d, BadMatch, id, minor);
        return NULL;
    }
    return State(id);
}

void
BrowserXIDeviceReset(void)
{
    haveMotionClock = 0;
    BrowserXIResetInput();
    coreAxes[0] = 0;
    coreAxes[1] = 1;
    BrowserXIResetDeviceMaps();
    memset(devices, 0, sizeof(devices));
}

void
BrowserXIDeviceSetKey(XID id, unsigned int key, int down)
{
    DeviceState *s = State(id);
    if (!s || !BrowserXiIsKeyboard(id) || key < X11_WASM_MIN_KEYCODE || key > 255) return;
    if (down) s->keys[key >> 3] |= 1u << (key & 7);
    else s->keys[key >> 3] &= ~(1u << (key & 7));
}

int
BrowserXIDeviceKeyDown(XID id, unsigned int key)
{
    DeviceState *s = State(id);
    if (!s || key > X11_WASM_MAX_KEYCODE) return 0;
    const unsigned char *keys = id == BrowserXiCoreKeyboard
            ? (const unsigned char *)x11wasm_browserDisplay.keymap : s->keys;
    return (keys[key >> 3] & (1u << (key & 7))) != 0;
}

void
BrowserXIDeviceSetButton(XID id, unsigned int physical, int down)
{
    DeviceState *s = State(id);
    if (!s || !BrowserXiIsPointer(id) || physical < 1 || physical > BrowserXIButtons) return;
    if (down) s->physicalButtons |= 1u << physical;
    else s->physicalButtons &= ~(1u << physical);
}

int
BrowserXIDeviceButtonDown(XID id, unsigned int physical)
{
    DeviceState *s = State(id);
    return s && physical <= BrowserXIButtons && (s->physicalButtons & (1u << physical));
}

unsigned int
BrowserXIDeviceButtonState(XID id)
{
    unsigned int mask = 0;
    for (unsigned int i = 1; i <= BrowserXIButtons; i++) {
        unsigned int logical = BrowserXIDeviceButton(id, i);
        if (logical >= 1 && logical <= 5 && BrowserXIDeviceButtonDown(id, i))
            mask |= Button1Mask << (logical - 1);
    }
    return mask;
}

void
BrowserXIDeviceSetPosition(XID id, int x, int y, Time time)
{
    DeviceState *s = State(id);
    MotionSample *sample;
    int coords[] = { x, y };
    if (!s || !BrowserXiIsPointer(id)) return;
    sample = &s->motion[s->motionNext];
    sample->time = ResolveMotionTime(time, MotionClock());
    if (sample->time > motionClock) motionClock = sample->time;
    for (int i = 0; i < BrowserXIAxes; i++) {
        int64_t v = coords[i];
        if (s->mode == Relative) v -= s->position[i];
        sample->axes[i] = v < INT_MIN ? INT_MIN : v > INT_MAX ? INT_MAX : (int)v;
        s->position[i] = coords[i];
    }
    s->motionNext = (s->motionNext + 1) % X11_WASM_MOTION_BUFFER_SIZE;
    if (s->motionCount < X11_WASM_MOTION_BUFFER_SIZE) s->motionCount++;
}

int
BrowserXIDeviceAxis(XID id, int axis)
{
    DeviceState *s = State(id);
    return s && axis >= 0 && axis < BrowserXIAxes ? s->position[axis] : 0;
}

int
BrowserXIDeviceMode(XID id)
{
    DeviceState *s = State(id);
    return s ? s->mode : Relative;
}

int
BrowserXIDeviceResolution(XID id, int axis)
{
    DeviceState *s = State(id);
    return s && axis >= 0 && axis < BrowserXIAxes ? s->resolutions[axis] : 0;
}

static void
FillButtons(XID id, char vector[32])
{
    memset(vector, 0, 32);
    for (unsigned int i = 1; i <= BrowserXIButtons; i++) {
        unsigned int logical = BrowserXIDeviceButton(id, i);
        if (logical && BrowserXIDeviceButtonDown(id, i))
            vector[logical >> 3] |= 1u << (logical & 7);
    }
}

static void
FillKeyState(DeviceState *s, XKeyState *k)
{
    k->class = KeyClass;
    k->length = sizeof(*k);
    k->num_keys = X11_WASM_MAX_KEYCODE - X11_WASM_MIN_KEYCODE + 1;
    memcpy(k->keys, s->keys, sizeof(k->keys));
}

static void
FillButtonState(XID id, XButtonState *b)
{
    b->class = ButtonClass;
    b->length = sizeof(*b);
    b->num_buttons = BrowserXIButtons;
    FillButtons(id, b->buttons);
}

void
BrowserXIDeviceSnapshot(XID id, XDeviceStateNotifyEvent *event)
{
    DeviceState *s = State(id);
    event->num_classes = 0;
    if (!s) return;
    if (BrowserXiIsKeyboard(id)) {
        XKeyState keys;
        FillKeyState(s, &keys);
        /* KeyStateNotify extends the initial 32 bits to a full 256-bit vector. */
        if (keys.num_keys > 32) keys.num_keys = 256;
        memcpy(event->data, &keys, sizeof(keys));
        event->num_classes = 1;
    } else {
        XButtonState buttons;
        XValuatorStatus axes = { .class = ValuatorClass, .length = sizeof(axes),
            .num_valuators = BrowserXIAxes, .mode = s->mode };
        _Static_assert(sizeof(buttons) + sizeof(axes) <= sizeof(event->data),
                "XI state must fit a DeviceStateNotify event");
        FillButtonState(id, &buttons);
        memcpy(axes.valuators, s->position, sizeof(s->position));
        memcpy(event->data, &buttons, sizeof(buttons));
        memcpy(event->data + sizeof(buttons), &axes, sizeof(axes));
        event->num_classes = 2;
    }
}

XDeviceState *
XQueryDeviceState(Display *d, XDevice *dev)
{
    BROWSER_XI_REQUEST(d, NULL);
    DeviceState *s = Require(d, dev, X_QueryDeviceState, 0);
    XDeviceState *result;
    int pointer;
    if (!s) return NULL;
    pointer = BrowserXiIsPointer(dev->device_id);
    size_t extra = pointer ? sizeof(PointerStateReply) : sizeof(XKeyState);
    result = calloc(1, sizeof(*result) + extra);
    if (!result) {
        BrowserXiError(d, BadAlloc, dev->device_id, X_QueryDeviceState);
        return NULL;
    }
    result->device_id = dev->device_id;
    result->num_classes = pointer ? 2 : 1;
    result->data = (XInputClass *)(result + 1);
    if (pointer) {
        PointerStateReply *reply = (PointerStateReply *)result->data;
        XValuatorState *v = &reply->axes;
        FillButtonState(dev->device_id, &reply->buttons);
        reply->buttons.length = offsetof(PointerStateReply, axes);
        v->class = ValuatorClass;
        v->length = sizeof(*reply) - reply->buttons.length;
        v->num_valuators = BrowserXIAxes;
        v->mode = s->mode;
        v->valuators = reply->values;
        memcpy(v->valuators, s->position, sizeof(s->position));
    } else {
        FillKeyState(s, (XKeyState *)result->data);
    }
    BrowserXIResetMotionHint(d, dev->device_id);
    return result;
}

void XFreeDeviceState(XDeviceState *state) { free(state); }

int
XSetDeviceMode(Display *d, XDevice *dev, int mode)
{
    BROWSER_XI_REQUEST(d, NoSuchExtension);
    DeviceState *s = Require(d, dev, X_SetDeviceMode, 1);
    if (!s) return Success;
    if (mode != Relative && mode != Absolute)
        return BrowserXiError(d, BROWSER_XI_ERROR + XI_BadMode, mode, X_SetDeviceMode);
    if (BrowserXIGrabStatus(d, dev->device_id) == AlreadyGrabbed) return AlreadyGrabbed;
    if (s->mode != mode) {
        s->mode = mode;
        s->motionCount = s->motionNext = 0;
    }
    return Success;
}

static int
AxisRange(int first, int count)
{
    return first >= 0 && first <= BrowserXIAxes && count >= 0 && count <= BrowserXIAxes - first;
}

int
XSetDeviceValuators(Display *d, XDevice *dev, int *values, int first, int count)
{
    BROWSER_XI_REQUEST(d, NoSuchExtension);
    DeviceState *s = Require(d, dev, X_SetDeviceValuators, 1);
    if (!s) return Success;
    if (!AxisRange(first, count) || (count && !values))
        return BrowserXiError(d, BadValue, first, X_SetDeviceValuators);
    if (BrowserXIGrabStatus(d, dev->device_id) == AlreadyGrabbed) return AlreadyGrabbed;
    if (count) memcpy(s->position + first, values, count * sizeof(*values));
    return Success;
}

XDeviceControl *
XGetDeviceControl(Display *d, XDevice *dev, int control)
{
    BROWSER_XI_REQUEST(d, NULL);
    DeviceState *s = Require(d, dev, X_GetDeviceControl, 0);
    XDeviceResolutionState *r;
    if (!s) return NULL;
    if (control != DEVICE_RESOLUTION || !BrowserXiIsPointer(dev->device_id)) {
        BrowserXiError(d, control != DEVICE_RESOLUTION ? BadValue : BadMatch, control, X_GetDeviceControl);
        return NULL;
    }
    r = calloc(1, sizeof(*r) + 3 * sizeof(s->resolutions));
    if (!r) {
        BrowserXiError(d, BadAlloc, dev->device_id, X_GetDeviceControl);
        return NULL;
    }
    r->control = control;
    r->length = sizeof(*r) + 3 * sizeof(s->resolutions);
    r->num_valuators = BrowserXIAxes;
    r->resolutions = (int *)(r + 1);
    r->min_resolutions = r->resolutions + BrowserXIAxes;
    r->max_resolutions = r->min_resolutions + BrowserXIAxes;
    memcpy(r->resolutions, s->resolutions, sizeof(s->resolutions));
    for (int i = 0; i < BrowserXIAxes; i++) r->max_resolutions[i] = 10000;
    return (XDeviceControl *)r;
}

void XFreeDeviceControl(XDeviceControl *r) { free(r); }

int
XChangeDeviceControl(Display *d, XDevice *dev, int control, XDeviceControl *c)
{
    BROWSER_XI_REQUEST(d, NoSuchExtension);
    DeviceState *s = Require(d, dev, X_ChangeDeviceControl, 0);
    XDeviceResolutionControl *r = (XDeviceResolutionControl *)c;
    if (!s) return Success;
    if (control != DEVICE_RESOLUTION)
        return BrowserXiError(d, BadValue, control, X_ChangeDeviceControl);
    /* libXi encodes the wire control header from the control argument. */
    if (!c || !BrowserXiIsPointer(dev->device_id))
        return BrowserXiError(d, BadMatch, control, X_ChangeDeviceControl);
    if (!AxisRange(r->first_valuator, r->num_valuators) || (r->num_valuators && !r->resolutions))
        return BrowserXiError(d, BadValue, r->first_valuator, X_ChangeDeviceControl);
    for (int i = 0; i < r->num_valuators; i++)
        if (r->resolutions[i] < 0 || r->resolutions[i] > 10000)
            return BrowserXiError(d, BadValue, r->resolutions[i], X_ChangeDeviceControl);
    if (BrowserXIGrabStatus(d, dev->device_id) == AlreadyGrabbed) return AlreadyGrabbed;
    if (r->num_valuators)
        memcpy(s->resolutions + r->first_valuator, r->resolutions, r->num_valuators * sizeof(int));
    return Success;
}

XDeviceTimeCoord *
XGetDeviceMotionEvents(Display *d, XDevice *dev, Time start, Time stop,
        int *nevents, int *mode, int *axes)
{
    BROWSER_XI_REQUEST(d, NULL);
    DeviceState *s = Require(d, dev, X_GetDeviceMotionEvents, 1);
    XDeviceTimeCoord *result = NULL;
    unsigned int n = 0;
    if (nevents) *nevents = 0;
    if (!s) return NULL;
    if (mode) *mode = s->mode;
    if (axes) *axes = BrowserXIAxes;
    BrowserXIResetMotionHint(d, dev->device_id);
    int64_t now = MotionClock();
    int64_t first = ResolveMotionTime(start, now);
    int64_t last = ResolveMotionTime(stop, now);
    if (last > now) last = now;
    if (first < 0 || first > last || !s->motionCount) return NULL;
    for (unsigned int i = 0; i < s->motionCount; i++) {
        unsigned int at = (s->motionNext + X11_WASM_MOTION_BUFFER_SIZE - s->motionCount + i)
                % X11_WASM_MOTION_BUFFER_SIZE;
        MotionSample *sample = &s->motion[at];
        if (sample->time < first || sample->time > last) continue;
        if (!result) {
            result = malloc(s->motionCount * (sizeof(*result) + sizeof(sample->axes)));
            if (!result) {
                BrowserXiError(d, BadAlloc, dev->device_id, X_GetDeviceMotionEvents);
                return NULL;
            }
        }
        result[n].time = (uint32_t)sample->time;
        result[n].data = (int *)(result + s->motionCount) + n * BrowserXIAxes;
        memcpy(result[n].data, sample->axes, sizeof(sample->axes));
        n++;
    }
    if (nevents) *nevents = n;
    return result;
}

void XFreeDeviceMotionEvents(XDeviceTimeCoord *events) { free(events); }


Window
BrowserXIDeviceRawFocus(XID id)
{
    DeviceState *s = State(id);
    return s ? s->focus : None;
}

Window
BrowserXIDeviceFocus(XID id)
{
    Window focus = BrowserXIDeviceRawFocus(id);
    if (focus == FollowKeyboard) focus = x11wasm_browserDisplay.focusWindow;
    return focus == PointerRoot ? x11wasm_browserDisplay.rootWindow : focus;
}

static void
ChangeFocus(XID id, DeviceState *s, Window focus, Time time)
{
    Window old = s->focus;
    s->focus = focus;
    if (old != focus)
        BrowserXIFocusTransition(id, old, focus, time,
                BrowserXIGrabStatus(NULL, id) == AlreadyGrabbed ? NotifyWhileGrabbed : NotifyNormal);
}

int
XGetDeviceFocus(Display *d, XDevice *dev, Window *focus, int *revert, Time *time)
{
    BROWSER_XI_REQUEST(d, NoSuchExtension);
    DeviceState *s = Require(d, dev, X_GetDeviceFocus, 0);
    if (!s) return Success;
    if (focus) *focus = s->focus;
    if (revert) *revert = s->revert;
    if (time) *time = s->focusTime;
    return Success;
}

int
XSetDeviceFocus(Display *d, XDevice *dev, Window focus, int revert, Time time)
{
    BROWSER_XI_REQUEST(d, NoSuchExtension);
    DeviceState *s = Require(d, dev, X_SetDeviceFocus, 0);
    if (!s) return Success;
    if (revert < RevertToNone || revert > RevertToFollowKeyboard)
        return BrowserXiError(d, BadValue, revert, X_SetDeviceFocus);
    if (focus != None && focus != FollowKeyboard && focus != PointerRoot) {
        X11WasmResource *win = BrowserWindowResource(focus);
        if (!win) return BrowserXiError(d, BadWindow, focus, X_SetDeviceFocus);
        if (!BrowserResourceIsVisible(win))
            return BrowserXiError(d, BadMatch, focus, X_SetDeviceFocus);
    }
    if (BrowserRequestTimeIsValid(time, s->focusTime)) {
        if (time == CurrentTime) {
            /* Advance the server clock to this focus request, even if it
             * generates no event for any current subscriber. */
            if (++x11wasm_eventTime == CurrentTime) ++x11wasm_eventTime;
        }
        s->focusTime = BrowserRequestEffectiveTime(time);
        s->revert = revert;
        ChangeFocus(dev->device_id, s, focus, s->focusTime);
    }
    return Success;
}

void
BrowserXIDeviceRevertFocus(Window window)
{
    for (XID id = BROWSER_XI_CORE_POINTER; id <= BROWSER_XI_KEYBOARD; id++) {
        DeviceState *s = &devices[id];
        if (!s->initialized || id == BrowserXiCoreKeyboard || id == BrowserXiCorePointer ||
                s->focus == None || s->focus == PointerRoot || s->focus == FollowKeyboard ||
                !BrowserWindowInTree(s->focus, window)) continue;
        Window focus = None;
        switch (s->revert) {
        case RevertToParent:
            for (X11WasmResource *w = BrowserWindowResource(window);
                    (w = BrowserWindowParentResource(w)) != NULL;) {
                if (BrowserResourceIsVisible(w)) {
                    focus = w->id;
                    break;
                }
            }
            s->revert = RevertToNone;
            break;
        case RevertToPointerRoot: focus = PointerRoot; break;
        case RevertToFollowKeyboard: focus = FollowKeyboard; break;
        }
        ChangeFocus(id, s, focus, BrowserRequestEffectiveTime(CurrentTime));
    }
}

void
BrowserXIDeviceMappingNotify(XID id, int request, int first, int count)
{
    XEvent event = {0};
    XDeviceMappingEvent *m = (XDeviceMappingEvent *)&event;
    m->type = BROWSER_XI_EVENT + XI_DeviceMappingNotify;
    m->deviceid = id;
    m->time = BrowserRequestEffectiveTime(CurrentTime);
    m->request = request;
    m->first_keycode = first;
    m->count = count;
    BrowserXINotify(id, None, &event);
}

static void
CoreDeviceChanged(XID id, int request)
{
    XEvent event = {0};
    XChangeDeviceNotifyEvent *e = (XChangeDeviceNotifyEvent *)&event;
    e->type = BROWSER_XI_EVENT + XI_ChangeDeviceNotify;
    e->deviceid = id;
    e->time = BrowserRequestEffectiveTime(CurrentTime);
    e->request = request;
    BrowserXINotify(id, None, &event);
    if (request == NewPointer)
        BrowserQueueMappingNotify(MappingPointer, 0, 0);
    else
        BrowserQueueMappingNotify(MappingKeyboard, X11_WASM_MIN_KEYCODE,
                X11_WASM_MAX_KEYCODE - X11_WASM_MIN_KEYCODE + 1);
}

static int
CoreGrabStatus(Display *d, XID next, XID old)
{
    int result = BrowserXIGrabStatus(d, next);
    X11WasmDisplayState *s = &x11wasm_browserDisplay;
    Display *grab = old == BrowserXiCorePointer ? s->pointerGrabClient : s->keyboardGrabClient;
    Display *other = old == BrowserXiCorePointer ? s->keyboardGrabClient : s->pointerGrabClient;
    int mode = old == BrowserXiCorePointer ? s->keyboardGrabPointerMode : s->pointerGrabKeyboardMode;
    if (result == AlreadyGrabbed || (grab && grab != d)) return AlreadyGrabbed;
    if (result == GrabFrozen || (other && other != d && mode == GrabModeSync)) return GrabFrozen;
    return BrowserXIGrabStatus(d, old);
}

int
XChangeKeyboardDevice(Display *d, XDevice *dev)
{
    BROWSER_XI_REQUEST(d, NoSuchExtension);
    DeviceState *s = Require(d, dev, X_ChangeKeyboardDevice, 0);
    if (!s) return Success;
    XID id = dev->device_id, previous = BrowserXiCoreKeyboard;
    if (!BrowserXiIsKeyboard(id))
        return BrowserXiError(d, BadMatch, id, X_ChangeKeyboardDevice);
    int status = CoreGrabStatus(d, id, previous);
    if (status != GrabSuccess) return status;
    DeviceState *old = State(previous);
    old->focus = x11wasm_browserDisplay.focusWindow;
    old->revert = x11wasm_browserDisplay.focusRevertTo;
    old->focusTime = x11wasm_browserDisplay.focusTime;
    memcpy(old->keys, x11wasm_browserDisplay.keymap, sizeof(old->keys));
    memcpy(x11wasm_browserDisplay.keymap, s->keys, sizeof(s->keys));
    BrowserXISwitchDeviceMaps(previous, id);
    BrowserXISwitchCoreFeedback(previous, id);
    BrowserXiCoreKeyboard = id;
    CoreDeviceChanged(id, NewKeyboard);
    return Success;
}


int BrowserXICoreAxis(int output) { return output == 1 ? coreAxes[1] : coreAxes[0]; }

int
XChangePointerDevice(Display *d, XDevice *dev, int xaxis, int yaxis)
{
    BROWSER_XI_REQUEST(d, NoSuchExtension);
    DeviceState *s = Require(d, dev, X_ChangePointerDevice, 1);
    if (!s) return Success;
    XID id = dev->device_id, previous = BrowserXiCorePointer;
    if (!AxisRange(xaxis, 1) || !AxisRange(yaxis, 1) || xaxis == yaxis)
        return BrowserXiError(d, BadMatch, id, X_ChangePointerDevice);
    int status = CoreGrabStatus(d, id, previous);
    if (status != GrabSuccess) return status;
    DeviceState *old = State(previous);
    old->position[coreAxes[0]] = x11wasm_browserDisplay.pointerX;
    old->position[coreAxes[1]] = x11wasm_browserDisplay.pointerY;
    old->physicalButtons = 0;
    for (int i = 0; i < BrowserXIButtons; i++) {
        int button = x11wasm_browserDisplay.pointerMap[i];
        if (button >= 1 && button <= 5 && (x11wasm_browserDisplay.pointerState &
                (Button1Mask << (button - 1)))) old->physicalButtons |= 1u << (i + 1);
    }
    x11wasm_browserDisplay.pointerState &= ~(Button1Mask | Button2Mask | Button3Mask | Button4Mask | Button5Mask);
    x11wasm_browserDisplay.pointerState |= BrowserXIDeviceButtonState(id);
    old->focus = FollowKeyboard;
    old->revert = RevertToNone;
    coreAxes[0] = xaxis;
    coreAxes[1] = yaxis;
    BrowserXISwitchDeviceMaps(previous, id);
    BrowserXISwitchCoreFeedback(previous, id);
    BrowserXiCorePointer = id;
    CoreDeviceChanged(id, NewPointer);
    return Success;
}
