#include "WireInt.h"
#include "extensions/XIEvents.h"

/* Use the XI1 wire structures only on aligned, native-order storage. */
typedef union {
    unsigned char bytes[32];
    deviceKeyButtonPointer input;
    deviceValuator axes;
    deviceFocus focus;
    deviceStateNotify state;
    deviceKeyStateNotify keys;
    deviceButtonStateNotify buttons;
    deviceMappingNotify mapping;
    changeDeviceNotify change;
} XiPacket;

typedef union {
    XEvent event;
    XDeviceKeyEvent key;
    XDeviceButtonEvent button;
    XDeviceMotionEvent motion;
    XProximityNotifyEvent proximity;
    XDeviceFocusChangeEvent focus;
    XDeviceStateNotifyEvent state;
    XDeviceMappingEvent mapping;
    XChangeDeviceNotifyEvent change;
} XiEvent;

_Static_assert(sizeof(XiPacket) == 32, "XI1 has fixed-size event packets");
_Static_assert(sizeof(XiEvent) == sizeof(XEvent), "XI1 events must fit the Xlib queue");

static int XiType(const XiPacket *packet)
{
    return (packet->bytes[0] & 0x7f) - BROWSER_XI_EVENT;
}

static int NeedsSwap(const X11WasmWire *w)
{
    const unsigned short one = 1;
    return w->msb == *(const unsigned char *)&one;
}

/* Only meaningful multi-byte fields are swapped. In particular, bitmaps,
 * individual bytes and unused padding survive a synthetic send unchanged. */
static void ReverseFields(unsigned char *p, unsigned size, unsigned count)
{
    for (unsigned i = 0; i < count; ++i, p += size) {
        for (unsigned j = 0; j < size / 2; j++) {
            unsigned char t = p[j];
            p[j] = p[size - j - 1];
            p[size - j - 1] = t;
        }
    }
}

static void SwapPacket(XiPacket *packet)
{
    unsigned char *p = packet->bytes;
    ReverseFields(p + 2, 2, 1);
    switch (XiType(packet)) {
    case XI_DeviceKeyPress:
    case XI_DeviceKeyRelease:
    case XI_DeviceButtonPress:
    case XI_DeviceButtonRelease:
    case XI_DeviceMotionNotify:
    case XI_ProximityIn:
    case XI_ProximityOut:
        ReverseFields(p + 4, 4, 4);
        ReverseFields(p + 20, 2, 5);
        break;
    case XI_DeviceValuator:
        ReverseFields(p + 4, 2, 1);
        ReverseFields(p + 8, 4, 6);
        break;
    case XI_DeviceStateNotify:
        ReverseFields(p + 4, 4, 1);
        ReverseFields(p + 20, 4, 3);
        break;
    case XI_DeviceFocusIn:
    case XI_DeviceFocusOut:
        ReverseFields(p + 4, 4, 2);
        break;
    case XI_DeviceMappingNotify:
        ReverseFields(p + 8, 4, 1);
        break;
    case XI_ChangeDeviceNotify:
        ReverseFields(p + 4, 4, 1);
        break;
    }
}

/* All four public XI input structures share a common initial sequence through
 * state. Their detail fields have different types and proximity omits detail,
 * so address the tail through the actual event variant. */
typedef struct {
    Bool *sameScreen;
    unsigned *state;
    unsigned char *count, *first;
    int *values;
} InputAxes;

static InputAxes AxesFor(XiEvent *e, int type)
{
#define AXES(member) (InputAxes){ &e->member.same_screen, &e->member.device_state, \
        &e->member.axes_count, &e->member.first_axis, e->member.axis_data }
    switch (type) {
    case XI_DeviceKeyPress: case XI_DeviceKeyRelease: return AXES(key);
    case XI_DeviceButtonPress: case XI_DeviceButtonRelease: return AXES(button);
    case XI_DeviceMotionNotify: return AXES(motion);
    default: return AXES(proximity);
    }
#undef AXES
}

static unsigned PackInput(XiEvent *e, XiPacket packets[2], int type)
{
    deviceKeyButtonPointer *p = &packets[0].input;
    deviceValuator *v = &packets[1].axes;
    InputAxes axes = AxesFor(e, type);
    p->deviceid = e->key.deviceid & DEVICE_BITS;
    p->time = e->key.time;
    p->root = e->key.root;
    p->event = e->key.window;
    p->child = e->key.subwindow;
    p->root_x = e->key.x_root;
    p->root_y = e->key.y_root;
    p->event_x = e->key.x;
    p->event_y = e->key.y;
    p->state = e->key.state;
    p->same_screen = *axes.sameScreen;
    if (type == XI_DeviceKeyPress || type == XI_DeviceKeyRelease) p->detail = e->key.keycode;
    else if (type == XI_DeviceButtonPress || type == XI_DeviceButtonRelease) p->detail = e->button.button;
    else if (type == XI_DeviceMotionNotify) p->detail = e->motion.is_hint;

    if (!*axes.count && !*axes.state && type != XI_DeviceMotionNotify)
        return 1;
    v->type = BROWSER_XI_EVENT + XI_DeviceValuator;
    v->deviceid = p->deviceid;
    v->device_state = *axes.state;
    v->first_valuator = *axes.first;
    v->num_valuators = *axes.count > 6 ? 6 : *axes.count;
    memcpy(packets[1].bytes + 8, axes.values, v->num_valuators * 4);
    p->deviceid |= MORE_EVENTS;
    return 2;
}

static void UnpackInput(XiEvent *e, const XiPacket *packet, const XiPacket *continuation, int type)
{
    const deviceKeyButtonPointer *p = &packet->input;
    InputAxes axes = AxesFor(e, type);
    e->key.deviceid = p->deviceid & DEVICE_BITS;
    e->key.time = p->time;
    e->key.root = p->root;
    e->key.window = p->event;
    e->key.subwindow = p->child;
    e->key.x_root = p->root_x;
    e->key.y_root = p->root_y;
    e->key.x = p->event_x;
    e->key.y = p->event_y;
    e->key.state = p->state;
    *axes.sameScreen = p->same_screen;
    if (type == XI_DeviceKeyPress || type == XI_DeviceKeyRelease) e->key.keycode = p->detail;
    else if (type == XI_DeviceButtonPress || type == XI_DeviceButtonRelease) e->button.button = p->detail;
    else if (type == XI_DeviceMotionNotify) e->motion.is_hint = p->detail;
    if (continuation) {
        const deviceValuator *v = &continuation->axes;
        *axes.state = v->device_state;
        *axes.first = v->first_valuator;
        *axes.count = v->num_valuators > 6 ? 6 : v->num_valuators;
        memcpy(axes.values, continuation->bytes + 8, 4 * *axes.count);
    }
}

/* Xlib stores state classes in a 64-byte event payload. Each one must fit
 * before any continuation of its bitmap or axis values is interpreted. */
static unsigned PackState(const XDeviceStateNotifyEvent *e, XiPacket packets[4])
{
    deviceStateNotify *p = &packets[0].state;
    unsigned count = 1;
    size_t offset = 0;
    p->deviceid = e->deviceid & DEVICE_BITS;
    p->time = e->time;
    for (int i = 0; i < e->num_classes; i++) {
        if (offset + sizeof(XInputClass) > sizeof(e->data)) return 0;
        XInputClass header;
        memcpy(&header, e->data + offset, sizeof(header));
        if (header.length < sizeof(header) || header.length > sizeof(e->data) - offset ||
            header.class > ValuatorClass || (p->classes_reported & (1u << header.class)))
            return 0;
        p->classes_reported |= 1u << header.class;
        const char *data = e->data + offset;
        if (header.class == ValuatorClass) {
            XValuatorStatus v;
            if (header.length < sizeof(v)) return 0;
            memcpy(&v, data, sizeof(v));
            unsigned axes = v.num_valuators > 6 ? 6 : v.num_valuators;
            p->classes_reported |= (v.mode & 3) << ModeBitsShift;
            p->num_valuators = axes > 3 ? 3 : axes;
            memcpy(packets[0].bytes + 20, v.valuators, 4 * p->num_valuators);
            if (axes > 3) {
                XiPacket *tail = &packets[count++];
                tail->axes.type = BROWSER_XI_EVENT + XI_DeviceValuator;
                tail->axes.num_valuators = axes - 3;
                tail->axes.first_valuator = 3;
                memcpy(tail->bytes + 8, v.valuators + 3, 4 * (axes - 3));
            }
        } else {
            unsigned char bits[32];
            int number;
            if (header.class == KeyClass) {
                XKeyStatus k;
                if (header.length < sizeof(k)) return 0;
                memcpy(&k, data, sizeof(k));
                number = k.num_keys;
                memcpy(bits, k.keys, sizeof(bits));
                memcpy(p->keys, bits, 4);
                p->num_keys = number > 32 ? 32 : number;
            } else {
                XButtonStatus b;
                if (header.length < sizeof(b)) return 0;
                memcpy(&b, data, sizeof(b));
                number = b.num_buttons;
                memcpy(bits, b.buttons, sizeof(bits));
                memcpy(p->buttons, bits, 4);
                p->num_buttons = number > 32 ? 32 : number;
            }
            if (number > 32) {
                XiPacket *tail = &packets[count++];
                tail->bytes[0] = BROWSER_XI_EVENT + (header.class == KeyClass
                        ? XI_DeviceKeystateNotify : XI_DeviceButtonstateNotify);
                memcpy(tail->bytes + 4, bits + 4, 28);
            }
        }
        offset += header.length;
    }
    for (unsigned i = 0; i < count; i++)
        packets[i].bytes[1] = (p->deviceid & DEVICE_BITS) | (i + 1 < count ? MORE_EVENTS : 0);
    return count;
}

/* A state event may carry keys, buttons or a valuator class. The protocol
 * splits class combinations which exceed XDeviceStateNotifyEvent::data. */
static int UnpackState(XDeviceStateNotifyEvent *e, const XiPacket *packets, unsigned count)
{
    const deviceStateNotify *p = &packets[0].state;
    size_t offset = 0;
    e->deviceid = p->deviceid & DEVICE_BITS;
    e->time = p->time;
    for (int class = KeyClass; class <= ValuatorClass; class++) {
        if (!(p->classes_reported & (1 << class))) continue;
        size_t size = class == KeyClass ? sizeof(XKeyStatus) :
                class == ButtonClass ? sizeof(XButtonStatus) : sizeof(XValuatorStatus);
        if (size > sizeof(e->data) - offset) return 0;
        if (class == ValuatorClass) {
            XValuatorStatus v = {.class = ValuatorClass, .length = sizeof(v),
                    .mode = p->classes_reported >> ModeBitsShift};
            v.num_valuators = p->num_valuators > 3 ? 3 : p->num_valuators;
            memcpy(v.valuators, packets[0].bytes + 20, v.num_valuators * 4);
            for (unsigned j = 1; j < count; j++) {
                if (XiType(&packets[j]) != XI_DeviceValuator) continue;
                unsigned n = packets[j].axes.num_valuators;
                if (n > 6 - v.num_valuators) n = 6 - v.num_valuators;
                memcpy(v.valuators + v.num_valuators, packets[j].bytes + 8, n * 4);
                v.num_valuators += n;
            }
            memcpy(e->data + offset, &v, sizeof(v));
        } else {
            int isKey = class == KeyClass;
            unsigned n = isKey ? p->num_keys : p->num_buttons;
            unsigned char bits[32] = {0};
            memcpy(bits, isKey ? p->keys : p->buttons, 4);
            for (unsigned j = 1; j < count; j++) {
                if (XiType(&packets[j]) == (isKey ? XI_DeviceKeystateNotify : XI_DeviceButtonstateNotify)) {
                    n = 256;
                    memcpy(bits + 4, packets[j].bytes + 4, 28);
                }
            }
            if (isKey) {
                XKeyStatus k = {.class = KeyClass, .length = sizeof(k), .num_keys = n};
                memcpy(k.keys, bits, sizeof(bits));
                memcpy(e->data + offset, &k, sizeof(k));
            } else {
                XButtonStatus b = {.class = ButtonClass, .length = sizeof(b), .num_buttons = n};
                memcpy(b.buttons, bits, sizeof(bits));
                memcpy(e->data + offset, &b, sizeof(b));
            }
        }
        e->num_classes++;
        offset += size;
    }
    return 1;
}

static int IsInput(int type)
{
    return (type >= XI_DeviceKeyPress && type <= XI_DeviceMotionNotify) ||
            type == XI_ProximityIn || type == XI_ProximityOut;
}

static unsigned PackEvent(XiEvent *e, XiPacket packets[4])
{
    int type = e->event.type - BROWSER_XI_EVENT;
    if (IsInput(type)) return PackInput(e, packets, type);
    XiPacket *p = &packets[0];
    switch (type) {
    case XI_DeviceFocusIn:
    case XI_DeviceFocusOut:
        p->focus.detail = e->focus.detail;
        p->focus.window = e->focus.window;
        p->focus.time = e->focus.time;
        p->focus.mode = e->focus.mode;
        p->focus.deviceid = e->focus.deviceid;
        return 1;
    case XI_DeviceStateNotify:
        return PackState(&e->state, packets);
    case XI_DeviceMappingNotify:
        p->mapping.request = e->mapping.request;
        p->mapping.firstKeyCode = e->mapping.first_keycode;
        p->mapping.count = e->mapping.count;
        p->mapping.time = e->mapping.time;
        p->mapping.deviceid = e->mapping.deviceid;
        return 1;
    case XI_ChangeDeviceNotify:
        p->change.request = e->change.request;
        p->change.time = e->change.time;
        p->change.deviceid = e->change.deviceid;
        return 1;
    default:
        return 0;
    }
}

static int UnpackEvent(XiEvent *e, const XiPacket *p, unsigned count)
{
    int type = XiType(p);
    e->event.type = BROWSER_XI_EVENT + type;
    e->event.xany.send_event = True;
    if (IsInput(type)) {
        UnpackInput(e, p, count > 1 && XiType(p + 1) == XI_DeviceValuator ? p + 1 : NULL, type);
        return 1;
    }
    switch (type) {
    case XI_DeviceFocusIn:
    case XI_DeviceFocusOut:
        e->focus.detail = p->focus.detail;
        e->focus.window = p->focus.window;
        e->focus.time = p->focus.time;
        e->focus.mode = p->focus.mode;
        e->focus.deviceid = p->focus.deviceid & DEVICE_BITS;
        return 1;
    case XI_DeviceMappingNotify:
        e->mapping.request = p->mapping.request;
        e->mapping.first_keycode = p->mapping.firstKeyCode;
        e->mapping.count = p->mapping.count;
        e->mapping.time = p->mapping.time;
        e->mapping.deviceid = p->mapping.deviceid & DEVICE_BITS;
        return 1;
    case XI_ChangeDeviceNotify:
        e->change.request = p->change.request;
        e->change.time = p->change.time;
        e->change.deviceid = p->change.deviceid & DEVICE_BITS;
        return 1;
    case XI_DeviceStateNotify:
        return UnpackState(&e->state, p, count);
    default:
        return 0;
    }
}

static void WritePackets(X11WasmWire *w, const XiPacket *packets, unsigned count, unsigned long serial)
{
    unsigned char *out = WirePacket(w, count * 32);
    if (!out) return;
    for (unsigned i = 0; i < count; i++) {
        XiPacket packet = packets[i];
        packet.input.sequenceNumber = serial;
        if (NeedsSwap(w)) SwapPacket(&packet);
        memcpy(out + i * 32, packet.bytes, 32);
    }
}

int WireXIWriteEvent(X11WasmWire *w, const XEvent *event)
{
    if (event->type < BROWSER_XI_EVENT || event->type > BROWSER_XI_EVENT + XI_DeviceButtonstateNotify)
        return 0;
    XiEvent e = {.event = *event};
    XiPacket packets[4] = {0};
    unsigned count = PackEvent(&e, packets);
    if (count) {
        packets[0].bytes[0] = event->type | (event->xany.send_event ? 0x80 : 0);
        WritePackets(w, packets, count, event->xany.serial);
    }
    return 1;
}

typedef struct {
    XiPacket *packets;
    unsigned count;
} Synthetic;

static int IsContinuation(int type)
{
    return type == XI_DeviceValuator || type == XI_DeviceKeystateNotify ||
            type == XI_DeviceButtonstateNotify;
}

static void DeliverSynthetic(Display *display, void *context)
{
    Synthetic *synthetic = context;
    BrowserClient *client = BrowserClientForDisplay(display);
    if (client->wire) {
        /* Preserve both packet boundaries and uninterpreted event contents.
         * The sender's event list need not originate in libXi. */
        WireDrainEvents(client->wire);
        WritePackets(client->wire, synthetic->packets, synthetic->count, client->wire->sequence);
        return;
    }
    for (unsigned i = 0; i < synthetic->count;) {
        XiPacket *p = &synthetic->packets[i];
        unsigned end = i + 1;
        while (end < synthetic->count && IsContinuation(XiType(&synthetic->packets[end])))
            end++;
        XiEvent e = {0};
        if (UnpackEvent(&e, p, end - i)) {
            BrowserEnqueue(client, &e.event, 0, 0);
            /* Xlib exposes at most six axes per event. Each further
             * DeviceValuator produces a second copy with its own first_axis. */
            if (IsInput(XiType(p))) {
                for (unsigned j = i + 2; j < end; j++) {
                    if (XiType(&synthetic->packets[j]) != XI_DeviceValuator) continue;
                    UnpackInput(&e, p, &synthetic->packets[j], XiType(p));
                    BrowserEnqueue(client, &e.event, 0, 0);
                }
            }
        }
        i = end;
    }
}

void WireXISendEvent(X11WasmWire *w, const unsigned char *p, size_t n)
{
    if (n < 16) {
        WireError(w, BadLength, 0);
        return;
    }
    unsigned nevents = p[12], nclasses = U16(10);
    size_t eventsEnd = 16 + 32 * nevents;
    if (n != eventsEnd + 4 * nclasses) {
        WireError(w, BadLength, 0);
        return;
    }
    if (!nevents) {
        WireError(w, BadValue, 0);
        return;
    }
    XiPacket *packets = malloc(sizeof(*packets) * nevents);
    XEventClass *classes = nclasses ? malloc(sizeof(*classes) * nclasses) : NULL;
    if (!packets || (nclasses && !classes)) {
        WireError(w, BadAlloc, 0);
    } else {
        for (unsigned i = 0; i < nevents; i++) {
            memcpy(packets[i].bytes, p + 16 + 32 * i, 32);
            int type = packets[i].bytes[0];
            if (type < BROWSER_XI_EVENT || type > BROWSER_XI_EVENT + XI_DeviceButtonstateNotify) {
                WireError(w, BadValue, type);
                goto done;
            }
            if (NeedsSwap(w)) SwapPacket(&packets[i]);
        }
        packets[0].bytes[0] |= 0x80;
        for (unsigned i = 0; i < nclasses; i++)
            classes[i] = U32(eventsEnd + 4 * i);
        XDevice device = {.device_id = p[8]};
        Synthetic ctx = {.packets = packets, .count = nevents};
        BrowserXIRouteSynthetic(w->display, &device, U32(4), p[9], nclasses, classes,
                DeliverSynthetic, &ctx);
    }
done:
    free(classes);
    free(packets);
}
