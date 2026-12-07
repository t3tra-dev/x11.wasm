#include "XIEvents.h"
#include "XIDevice.h"
#include "XIGrabs.h"

#define EVENT_BIT(offset) (1u << (offset))
#define CLASS_BIT(value) (1u << (16 + (value)))

/* Each client selects independently. A NULL client stores the window's
 * do-not-propagate mask, which outlives the client that set it. */
typedef struct XiSelection {
    Window window;
    XID device;
    Display *client;
    unsigned mask;
    Bool hinted;
    struct XiSelection *next;
} XiSelection;

static XiSelection *selections;

static XiSelection **
SelectionLink(Window window, XID device, Display *client)
{
    XiSelection **link = &selections;
    while (*link && !((*link)->window == window && (*link)->device == device
            && (*link)->client == client))
        link = &(*link)->next;
    return link;
}

static void
ChangeSelection(Window window, XID device, Display *client, unsigned mask)
{
    XiSelection **link = SelectionLink(window, device, client);
    XiSelection *s = *link;
    if (mask) {
        if (!s) {
            s = ckalloc(sizeof(*s));
            *s = (XiSelection){ .window = window, .device = device, .client = client };
            *link = s;
        }
        s->mask = mask;
        s->hinted = False;
    } else if (s) {
        *link = s->next;
        ckfree(s);
    }
}

static int
ClassBit(XID id, int type)
{
    if (id == BrowserXiCorePointer || id == BrowserXiCoreKeyboard ||
            (!BrowserXiIsPointer(id) && !BrowserXiIsKeyboard(id))) return -1;
    if (type == _noExtensionEvent) return 0;
    if (type >= _devicePointerMotionHint && type <= _deviceOwnerGrabButton)
        return BrowserXiIsPointer(id) ? (int)CLASS_BIT(type) : -1;
    int offset = type - BROWSER_XI_EVENT;
    switch (offset) {
    case XI_DeviceKeyPress:
    case XI_DeviceKeyRelease:
        if (!BrowserXiIsKeyboard(id)) return -1;
        break;
    case XI_DeviceButtonPress:
    case XI_DeviceButtonRelease:
    case XI_DeviceMotionNotify:
        if (!BrowserXiIsPointer(id)) return -1;
        break;
    case XI_DeviceFocusIn:
    case XI_DeviceFocusOut:
        /* Both XI1 event classes select DeviceFocusChange. Queries expose
         * both classes, and delivery retains the original event type. */
        return EVENT_BIT(XI_DeviceFocusIn) | EVENT_BIT(XI_DeviceFocusOut);
    case XI_DeviceStateNotify:
    case XI_DeviceMappingNotify:
    case XI_ChangeDeviceNotify:
        break;
    default:
        return -1;
    }
    return (int)EVENT_BIT(offset);
}

static int
ParseClass(Display *display, XEventClass cls, XID required, int minor, unsigned *mask)
{
    XID id = cls >> 8;
    int bit = ClassBit(id, cls & 255);
    if (bit < 0 || (required && id != required))
        return BrowserXiError(display, BROWSER_XI_ERROR + XI_BadClass, cls, minor);
    *mask |= (unsigned)bit;
    return 1;
}

int
BrowserXIClassMask(Display *display, XID id, int count, const XEventClass *classes,
        int minor, unsigned *mask)
{
    *mask = 0;
    if (count < 0 || (count && !classes))
        return BrowserXiError(display, BadValue, count, minor);
    for (int i = 0; i < count; i++)
        if (!ParseClass(display, classes[i], id, minor, mask)) return 0;
    return 1;
}

static int
ChangeClasses(Display *display, Window window, int count, const XEventClass *classes,
        int minor, int mode)
{
    if (!BrowserWindowResource(window)) return BrowserXiError(display, BadWindow, window, minor);
    Bool selecting = minor == X_SelectExtensionEvent;
    if (!selecting && mode != AddToList && mode != DeleteFromList)
        return BrowserXiError(display, BROWSER_XI_ERROR + XI_BadMode, mode, minor);
    if (count < 0 || (count && !classes)) return BrowserXiError(display, BadValue, count, minor);
    unsigned masks[BROWSER_XI_KEYBOARD + 1] = {0};
    unsigned devices = 0;
    for (int i = 0; i < count; i++) {
        XID id = classes[i] >> 8;
        unsigned mask = 0;
        if (!ParseClass(display, classes[i], 0, minor, &mask)) return 0;
        if (!selecting && (mask & ~(EVENT_BIT(XI_DeviceKeyPress) | EVENT_BIT(XI_DeviceKeyRelease)
                | EVENT_BIT(XI_DeviceButtonPress) | EVENT_BIT(XI_DeviceButtonRelease)
                | EVENT_BIT(XI_DeviceMotionNotify))))
            return BrowserXiError(display, BROWSER_XI_ERROR + XI_BadClass, classes[i], minor);
        masks[id] |= mask;
        devices |= 1u << id;
    }
    if (selecting) {
        unsigned grab = CLASS_BIT(_deviceButtonGrab);
        unsigned press = EVENT_BIT(XI_DeviceButtonPress);
        for (XiSelection *s = selections; s; s = s->next) {
            if (s->window != window || !s->client || s->client == display) continue;
            unsigned mask = masks[s->device];
            if (((s->mask & grab) && (mask & (grab | press)))
                    || ((mask & grab) && (s->mask & (grab | press))))
                return BrowserXiError(display, BadAccess, window, minor);
        }
    }
    for (XID id = BROWSER_XI_CORE_POINTER; id <= BROWSER_XI_KEYBOARD; id++) {
        if (!(devices & (1u << id))) continue;
        unsigned mask = masks[id];
        if (!selecting) {
            XiSelection *old = *SelectionLink(window, id, NULL);
            unsigned previous = old ? old->mask : 0;
            mask = mode == AddToList ? previous | mask : previous & ~mask;
        }
        ChangeSelection(window, id, selecting ? display : NULL, mask);
    }
    return Success;
}

int
XSelectExtensionEvent(Display *display, Window window, XEventClass *classes, int count)
{
    BROWSER_XI_REQUEST(display, NoSuchExtension);
    return ChangeClasses(display, window, count, classes, X_SelectExtensionEvent, 0);
}

int
XChangeDeviceDontPropagateList(Display *display, Window window, int count, XEventClass *classes, int mode)
{
    BROWSER_XI_REQUEST(display, NoSuchExtension);
    return ChangeClasses(display, window, count, classes, X_ChangeDeviceDontPropagateList, mode);
}

static int
ListClasses(Window window, Display *client, Bool all, XEventClass *out)
{
    int n = 0;
    for (XiSelection *s = selections; s; s = s->next) {
        if (s->window != window || (all ? !s->client : s->client != client)) continue;
        for (int i = 0; i <= 16 + _deviceOwnerGrabButton; i++) {
            if (!(s->mask & (1u << i))) continue;
            if (out) out[n] = (s->device << 8) | (i >= 16 ? i - 16 : BROWSER_XI_EVENT + i);
            n++;
        }
    }
    return n;
}

static XEventClass *
CopyClasses(Window window, Display *client, Bool all, int *count)
{
    *count = ListClasses(window, client, all, NULL);
    if (!*count) return NULL;
    XEventClass *list = ckalloc(*count * sizeof(*list));
    ListClasses(window, client, all, list);
    return list;
}

int
XGetSelectedExtensionEvents(Display *display, Window window, int *count, XEventClass **list,
        int *allCount, XEventClass **all)
{
    BROWSER_XI_REQUEST(display, NoSuchExtension);
    *count = *allCount = 0;
    *list = *all = NULL;
    if (!BrowserWindowResource(window)) {
        BrowserXiError(display, BadWindow, window, X_GetSelectedExtensionEvents);
        return BadWindow;
    }
    *list = CopyClasses(window, display, False, count);
    *all = CopyClasses(window, NULL, True, allCount);
    return Success;
}

XEventClass *
XGetDeviceDontPropagateList(Display *display, Window window, int *count)
{
    BROWSER_XI_REQUEST(display, NULL);
    *count = 0;
    if (!BrowserWindowResource(window)) {
        BrowserXiError(display, BadWindow, window, X_GetDeviceDontPropagateList);
        return NULL;
    }
    return CopyClasses(window, NULL, False, count);
}

static void
CleanupInput(Display *client, XID id, Window window, Bool destroy)
{
    XiSelection **link = &selections;
    while (*link) {
        XiSelection *s = *link;
        if ((client && s->client == client && (!id || s->device == id))
                || (destroy && s->window == window)) {
            *link = s->next;
            ckfree(s);
        } else {
            link = &s->next;
        }
    }
    BrowserXICleanupGrabs(client, id, window, destroy);
}

void BrowserXICloseInputDevice(Display *display, XID id) { CleanupInput(display, id, None, False); }
void BrowserXICloseInputClient(Display *display) { CleanupInput(display, 0, None, False); }
void BrowserXIDestroyInputWindow(Window window) { CleanupInput(NULL, 0, window, True); }
void BrowserXIUnmapInputWindow(Window window) { BrowserXICleanupGrabs(NULL, 0, window, False); }

void
BrowserXIResetInput(void)
{
    while (selections) {
        XiSelection *s = selections;
        selections = s->next;
        ckfree(s);
    }
    BrowserXIResetGrabs();
}

Window
BrowserXIEventTarget(const XiRawInput *input, Window *limit)
{
    Window focus = BrowserXIDeviceRawFocus(input->device);
    if (focus == FollowKeyboard) focus = x11wasm_browserDisplay.focusWindow;
    if (focus == PointerRoot) focus = input->root;
    if (limit) *limit = focus;
    return BrowserWindowInTree(input->pointer, focus) &&
            BrowserWindowResource(input->pointer) ? input->pointer : focus;
}

Window
BrowserXIInputTarget(XID id, int x, int y, Window *limit)
{
    Window pointer = BrowserHitTestRoot(x, y, NULL, NULL);
    XiRawInput input = { .device = id, .root = BrowserRootForWindow(pointer), .pointer = pointer };
    return BrowserXIEventTarget(&input, limit);
}

/* Find the first interested window. Suppression removes only the affected
 * classes, so the remaining classes can still propagate to a parent. */
static Window
SelectedTarget(XID id, Window window, Window limit, Bool propagate, unsigned *mask)
{
    for (X11WasmResource *p = BrowserWindowResource(window); p && *mask; p = BrowserWindowParentResource(p)) {
        unsigned blocked = 0;
        for (XiSelection *s = selections; s; s = s->next) {
            if (s->window != p->id || s->device != id) continue;
            if (!s->client) blocked = s->mask;
            else if (s->mask & *mask) return p->id;
        }
        if (!propagate || p->id == limit) break;
        *mask &= ~blocked;
    }
    return None;
}

int
BrowserXIRouteSynthetic(Display *display, XDevice *device, Window dest, Bool propagate,
        int count, XEventClass *list, void (*deliver)(Display *, void *), void *ctx)
{
    int minor = X_SendExtensionEvent;
    XID id = device ? device->device_id : 0;
    if (!BrowserXiRequireDevice(display, id, minor)) return 0;
    if (propagate != True && propagate != False)
        return BrowserXiError(display, BadValue, propagate, minor);
    unsigned mask;
    if (!BrowserXIClassMask(display, id, count, list, minor, &mask)) return 0;
    Window limit = None;
    if (dest == PointerWindow) {
        dest = BrowserHitTestRoot(x11wasm_browserDisplay.pointerX, x11wasm_browserDisplay.pointerY, NULL, NULL);
    } else if (dest == InputFocus) {
        dest = BrowserXIInputTarget(id, x11wasm_browserDisplay.pointerX, x11wasm_browserDisplay.pointerY, &limit);
        if (!dest) return 1;
    }
    X11WasmResource *window = BrowserWindowResource(dest);
    if (!window) return BrowserXiError(display, BadWindow, dest, minor);
    if (!mask) {
        BrowserClient *owner = window == &x11wasm_browserDisplay.rootResource ?
                &x11wasm_primaryClient : BrowserClientForId(window->clientSerial);
        if (owner) deliver(owner->display, ctx);
        return 1;
    }
    dest = SelectedTarget(id, dest, limit, propagate, &mask);
    for (XiSelection *s = selections; s; s = s->next)
        if (s->window == dest && s->device == id && s->client && (s->mask & mask))
            deliver(s->client, ctx);
    return 1;
}

static void
DeliverSynthetic(Display *recipient, void *ctx)
{
    BrowserEnqueue(BrowserClientForDisplay(recipient), ctx, 0, 0);
}

Status
XSendExtensionEvent(Display *display, XDevice *device, Window window, Bool propagate,
        int count, XEventClass *classes, XEvent *event)
{
    if (!event || event->type < BROWSER_XI_EVENT + XI_DeviceKeyPress ||
            event->type > BROWSER_XI_EVENT + XI_ChangeDeviceNotify) return 0;
    BROWSER_XI_REQUEST(display, NoSuchExtension);
    XEvent copy = *event;
    copy.xany.send_event = True;
    BrowserXIRouteSynthetic(display, device, window, propagate, count, classes, DeliverSynthetic, &copy);
    return 1;
}

void
BrowserXIResetMotionHint(Display *client, XID id)
{
    for (XiSelection *s = selections; s; s = s->next)
        if ((!client || s->client == client) && s->device == id) s->hinted = False;
}

void
BrowserXINotify(XID id, Window window, XEvent *event)
{
    unsigned bit = EVENT_BIT(event->type - BROWSER_XI_EVENT);
    for (XiSelection *s = selections; s; s = s->next) {
        if (!s->client || s->device != id || !(s->mask & bit)) continue;
        if (window && s->window != window) continue;
        /* The selecting window is a delivery address. State and mapping
         * notifications have no window field in their wire representation. */
        BrowserEnqueue(BrowserClientForDisplay(s->client), event, 0, 0);
    }
}

void
BrowserXIStateNotify(XID id, Window window, Time time)
{
    unsigned bit = EVENT_BIT(XI_DeviceStateNotify);
    for (XiSelection *s = selections; s; s = s->next) {
        if (!s->client || s->device != id || s->window != window || !(s->mask & bit)) continue;
        XEvent event = {0};
        XDeviceStateNotifyEvent *state = (XDeviceStateNotifyEvent *)&event;
        state->type = BROWSER_XI_EVENT + XI_DeviceStateNotify;
        state->deviceid = id;
        state->time = time;
        BrowserXIDeviceSnapshot(id, state);
        BrowserXINotify(id, window, &event);
        return;
    }
}

static unsigned
InputMask(int offset, unsigned state)
{
    unsigned mask = EVENT_BIT(offset);
    if (offset == XI_DeviceMotionNotify) {
        for (int button = 1; button <= 5; button++) {
            if (state & BrowserPointerButtonMask(button))
                mask |= CLASS_BIT(button) | CLASS_BIT(_deviceButtonMotion);
        }
    }
    return mask;
}

static int
QueueInput(XEvent *event, Window target, Display *client, unsigned selection, XiSelection *s)
{
    XDeviceKeyEvent *ev = (XDeviceKeyEvent *)event;
    ev->window = target;
    ev->same_screen = BrowserRootForWindow(target) == ev->root;
    ev->x = ev->y = 0;
    ev->subwindow = None;
    if (ev->same_screen) {
        BrowserWindowCoordinatesFromRoot(target, ev->x_root, ev->y_root, &ev->x, &ev->y);
        X11WasmResource *child = BrowserFindTopVisibleChildAt(BrowserWindowResource(target), ev->x, ev->y);
        ev->subwindow = child ? child->id : None;
    }
    if (event->type == BROWSER_XI_EVENT + XI_DeviceMotionNotify) {
        XDeviceMotionEvent *motion = (XDeviceMotionEvent *)event;
        Bool hint = (selection & CLASS_BIT(_devicePointerMotionHint)) != 0;
        if (hint && s && s->hinted) return 0;
        motion->is_hint = hint ? NotifyHint : NotifyNormal;
        if (hint && s) s->hinted = True;
    }
    return BrowserEnqueue(BrowserClientForDisplay(client), event, 0, 0);
}

int
BrowserXIDeliverInput(const XiRawInput *input, Display *grabClient, Window grabWindow,
        Bool ownerEvents, unsigned grabMask, Bool applyState)
{
    int offset = input->type - BROWSER_XI_EVENT;
    XID id = input->device;
    Bool key = offset == XI_DeviceKeyPress || offset == XI_DeviceKeyRelease;
    Bool button = offset == XI_DeviceButtonPress || offset == XI_DeviceButtonRelease;
    unsigned state = BrowserXIDeviceModifiers(id) | BrowserXIDeviceButtonState(id);
    unsigned mask = InputMask(offset, state);
    Window limit, natural = BrowserXIEventTarget(input, &limit);
    unsigned selected = mask;
    Window target = SelectedTarget(id, natural, limit, True, &selected);
    XEvent event = {0};
    XDeviceKeyEvent *ev = (XDeviceKeyEvent *)&event;
    ev->type = input->type;
    ev->deviceid = id;
    ev->root = input->root;
    ev->time = input->time;
    ev->x_root = input->rootX;
    ev->y_root = input->rootY;
    ev->state = input->coreState;
    ev->device_state = state;
    ev->keycode = button ? BrowserXIDeviceButton(id, input->detail) : input->detail;
    if (BrowserXiIsPointer(id)) {
        int axes[2] = {BrowserXIDeviceAxis(id, 0), BrowserXIDeviceAxis(id, 1)};
        for (int i = 0; i < input->axesCount; i++) axes[input->firstAxis + i] = input->axes[i];
        if (offset == XI_DeviceMotionNotify && BrowserXIDeviceMode(id) == Relative) {
            ev->axes_count = input->axesCount;
            ev->first_axis = input->firstAxis;
            for (int i = 0; i < input->axesCount; i++) {
                int axis = input->firstAxis + i;
                int64_t delta = (int64_t)axes[axis] - BrowserXIDeviceAxis(id, axis);
                ev->axis_data[i] = delta < INT_MIN ? INT_MIN : delta > INT_MAX ? INT_MAX : (int)delta;
            }
        } else if (BrowserXIDeviceMode(id) == Absolute) {
            ev->axes_count = 2;
            memcpy(ev->axis_data, axes, sizeof(axes));
        }
        if (applyState && input->axesCount)
            BrowserXIDeviceSetPosition(id, axes[0], axes[1], input->time);
    }
    if (applyState) {
        if (key) BrowserXIDeviceSetKey(id, input->detail, offset == XI_DeviceKeyPress);
        if (button) BrowserXIDeviceSetButton(id, input->detail, offset == XI_DeviceButtonPress);
    }
    if (key || button) BrowserXIResetMotionHint(NULL, id);
    if (button && !ev->keycode) return 0;
    if (grabClient) {
        XiSelection *s = *SelectionLink(target, id, grabClient);
        if (ownerEvents && s && (s->mask & selected))
            return QueueInput(&event, target, grabClient, s->mask, s);
        if (!(grabMask & mask)) return 0;
        return QueueInput(&event, grabWindow, grabClient, grabMask, *SelectionLink(grabWindow, id, grabClient));
    }
    int delivered = 0;
    for (XiSelection *s = selections; s; s = s->next) {
        if (!s->client || s->window != target || s->device != id || !(s->mask & selected)) continue;
        delivered += QueueInput(&event, target, s->client, s->mask, s);
        if (offset == XI_DeviceButtonPress && (s->mask & CLASS_BIT(_deviceButtonGrab)))
            BrowserXIImplicitGrab(s->client, id, target,
                    (s->mask & CLASS_BIT(_deviceOwnerGrabButton)) != 0, s->mask, input->time);
    }
    return delivered;
}

int
BrowserXIInput(XID id, int type, unsigned detail, unsigned coreState, int rootX, int rootY,
        Time time, int firstAxis, int axesCount, const int *axes)
{
    int offset = type - BROWSER_XI_EVENT;
    if (offset < XI_DeviceKeyPress || offset > XI_DeviceMotionNotify || ClassBit(id, type) < 0)
        return 0;
    if (axesCount < 0 || axesCount > 2 || firstAxis < 0 || firstAxis > 2 - axesCount
            || (axesCount && (!axes || !BrowserXiIsPointer(id)))) return 0;
    if (time == CurrentTime) time = x11wasm_eventTime + 1;
    if ((int32_t)(time - x11wasm_eventTime) > 0) x11wasm_eventTime = time;
    XiRawInput input = { .device = id, .type = type, .detail = detail, .coreState = coreState,
        .rootX = rootX, .rootY = rootY, .time = time, .firstAxis = firstAxis, .axesCount = axesCount };
    input.pointer = BrowserHitTestRoot(rootX, rootY, NULL, NULL);
    input.root = BrowserRootForWindow(input.pointer);
    if (axesCount) memcpy(input.axes, axes, axesCount * sizeof(*axes));
    return BrowserXIHandleInput(&input);
}
