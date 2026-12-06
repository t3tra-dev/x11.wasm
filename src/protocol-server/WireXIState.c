#include "WireInt.h"
#include "extensions/XiInt.h"

static void GetKeyMapping(X11WasmWire *w, XDevice *device, const unsigned char *p)
{
    int width = 0;
    KeySym *map = XGetDeviceKeyMapping(w->display, device, p[5], p[6], &width);
    size_t count = (size_t)p[6] * width;
    if (count && !map) {
        WireError(w, BadAlloc, 0);
        return;
    }
    unsigned char *reply = WireXIReply(w, 4 * count);
    if (reply) {
        reply[8] = width;
        for (size_t i = 0; i < count; i++)
            PUT32(32 + i * 4, map[i]);
    }
    XFree(map);
}

static void ChangeKeyMapping(X11WasmWire *w, XDevice *device, const unsigned char *p, size_t n)
{
    size_t count = (size_t)p[6] * p[7];
    if (!WireTail(w, n, 8, count, 4))
        return;
    KeySym *map = count ? malloc(count * sizeof(*map)) : NULL;
    if (count && !map) {
        WireError(w, BadAlloc, 0);
        return;
    }
    for (size_t i = 0; i < count; i++)
        map[i] = U32(8 + i * 4);
    XChangeDeviceKeyMapping(w->display, device, p[5], p[6], map, p[7]);
    free(map);
}

static void GetModifierMapping(X11WasmWire *w, XDevice *device)
{
    XModifierKeymap *map = XGetDeviceModifierMapping(w->display, device);
    if (!map) {
        WireError(w, BadAlloc, 0);
        return;
    }
    size_t count = 8 * (size_t)map->max_keypermod;
    unsigned char *reply = WireXIReply(w, count);
    if (reply) {
        reply[8] = map->max_keypermod;
        for (size_t i = 0; i < count; ++i)
            reply[32 + i] = map->modifiermap[i];
    }
    XFreeModifiermap(map);
}

static void GetButtonMapping(X11WasmWire *w, XDevice *device)
{
    unsigned char map[UINT8_MAX];
    int count = XGetDeviceButtonMapping(w->display, device, map, sizeof(map));
    if (count < 0 || count > (int)sizeof(map)) {
        WireError(w, BadImplementation, 0);
        return;
    }
    unsigned char *reply = WireXIReply(w, count);
    if (reply) {
        reply[8] = count;
        memcpy(reply + 32, map, count);
    }
}

static size_t InputStateSize(const XInputClass *state)
{
    switch (state->class) {
    case KeyClass:
        return sizeof(xKeyState);
    case ButtonClass:
        return sizeof(xButtonState);
    case ValuatorClass:
        return sizeof(xValuatorState) + 4 * ((const XValuatorState *)state)->num_valuators;
    default:
        return 0;
    }
}

static void QueryState(X11WasmWire *w, XDevice *device)
{
    XDeviceState *snapshot = XQueryDeviceState(w->display, device);
    if (!snapshot) {
        WireError(w, BadAlloc, 0);
        return;
    }
    size_t total = 0;
    XInputClass *state = snapshot->data;
    for (int i = 0; i < snapshot->num_classes; i++) {
        size_t length = InputStateSize(state);
        if (!length || length > UINT8_MAX) {
            WireError(w, BadImplementation, state->class);
            goto done;
        }
        total += length;
        state = (XInputClass *)((char *)state + state->length);
    }
    unsigned char *reply = WireXIReply(w, total);
    if (!reply)
        goto done;
    reply[8] = snapshot->num_classes;
    unsigned char *entry = reply + 32;
    state = snapshot->data;
    for (int i = 0; i < snapshot->num_classes; i++) {
        size_t length = InputStateSize(state);
        entry[0] = state->class;
        entry[1] = length;
        switch (state->class) {
        case KeyClass: {
            const XKeyState *keys = (XKeyState *)state;
            entry[2] = keys->num_keys;
            memcpy(entry + 4, keys->keys, sizeof(keys->keys));
            break;
        }
        case ButtonClass: {
            const XButtonState *buttons = (XButtonState *)state;
            entry[2] = buttons->num_buttons;
            memcpy(entry + 4, buttons->buttons, sizeof(buttons->buttons));
            break;
        }
        case ValuatorClass: {
            const XValuatorState *axes = (XValuatorState *)state;
            entry[2] = axes->num_valuators;
            entry[3] = axes->mode;
            for (int j = 0; j < axes->num_valuators; j++)
                WirePut32(w, entry + 4 + 4 * j, axes->valuators[j]);
            break;
        }
        }
        entry += length;
        state = (XInputClass *)((char *)state + state->length);
    }
done:
    XFreeDeviceState(snapshot);
}

static void GetControl(X11WasmWire *w, XDevice *device, int control)
{
    XDeviceControl *state = XGetDeviceControl(w->display, device, control);
    if (!state) {
        WireError(w, BadAlloc, 0);
        return;
    }
    if (state->control != DEVICE_RESOLUTION) {
        WireError(w, BadImplementation, state->control);
    } else {
        const XDeviceResolutionState *axes = (XDeviceResolutionState *)state;
        size_t bytes = sizeof(xDeviceResolutionState) + 12 * (size_t)axes->num_valuators;
        unsigned char *reply = WireXIReply(w, bytes);
        if (reply) {
            PUT16(32, DEVICE_RESOLUTION);
            PUT16(34, bytes);
            PUT32(36, axes->num_valuators);
            size_t offset = 40;
            const int *vectors[] = {axes->resolutions, axes->min_resolutions, axes->max_resolutions};
            for (size_t v = 0; v < 3; v++)
                for (int i = 0; i < axes->num_valuators; i++, offset += 4)
                    PUT32(offset, vectors[v][i]);
        }
    }
    XFreeDeviceControl(state);
}

static void ChangeControl(X11WasmWire *w, XDevice *device, const unsigned char *p, size_t n)
{
    int control = U16(4);
    if (n < 12 || U16(10) != n - 8) {
        WireError(w, BadLength, 0);
        return;
    }
    if (control != U16(8)) {
        WireError(w, BadValue, U16(8));
        return;
    }
    if (control != DEVICE_RESOLUTION) {
        XDeviceControl generic = {.control = control, .length = sizeof(generic)};
        WireXIStatus(w, XChangeDeviceControl(w->display, device, control, &generic));
        return;
    }
    if (n < 16) {
        WireError(w, BadLength, 0);
        return;
    }
    if (!WireTail(w, n, 16, p[13], 4))
        return;
    int values[UINT8_MAX];
    for (int i = 0; i < p[13]; i++)
        values[i] = (int32_t)U32(16 + 4 * i);
    XDeviceResolutionControl resolution = {
        .control = control, .length = sizeof(resolution), .first_valuator = p[12],
        .num_valuators = p[13], .resolutions = values,
    };
    WireXIStatus(w, XChangeDeviceControl(w->display, device, control, (XDeviceControl *)&resolution));
}

static size_t FeedbackSize(const XFeedbackState *state)
{
    switch (state->class) {
    case KbdFeedbackClass: return sizeof(xKbdFeedbackState);
    case PtrFeedbackClass: return sizeof(xPtrFeedbackState);
    case BellFeedbackClass: return sizeof(xBellFeedbackState);
    case LedFeedbackClass: return sizeof(xLedFeedbackState);
    case IntegerFeedbackClass: return sizeof(xIntegerFeedbackState);
    case StringFeedbackClass:
        return sizeof(xStringFeedbackState) + 4 * (size_t)((const XStringFeedbackState *)state)->num_syms_supported;
    default: return 0;
    }
}

static void PutFeedback(X11WasmWire *w, unsigned char *reply, const XFeedbackState *state)
{
    reply[0] = state->class;
    reply[1] = state->id;
    PUT16(2, FeedbackSize(state));
    switch (state->class) {
    case KbdFeedbackClass: {
        const XKbdFeedbackState *kbd = (const XKbdFeedbackState *)state;
        PUT16(4, kbd->pitch);
        PUT16(6, kbd->duration);
        PUT32(8, kbd->led_mask);
        PUT32(12, kbd->led_mask);
        reply[16] = kbd->global_auto_repeat;
        reply[17] = kbd->click;
        reply[18] = kbd->percent;
        memcpy(reply + 20, kbd->auto_repeats, sizeof(kbd->auto_repeats));
        break;
    }
    case PtrFeedbackClass: {
        const XPtrFeedbackState *ptr = (const XPtrFeedbackState *)state;
        PUT16(6, ptr->accelNum);
        PUT16(8, ptr->accelDenom);
        PUT16(10, ptr->threshold);
        break;
    }
    case BellFeedbackClass: {
        const XBellFeedbackState *bell = (const XBellFeedbackState *)state;
        reply[4] = bell->percent;
        PUT16(8, bell->pitch);
        PUT16(10, bell->duration);
        break;
    }
    case LedFeedbackClass: {
        const XLedFeedbackState *led = (const XLedFeedbackState *)state;
        PUT32(4, led->led_mask);
        PUT32(8, led->led_values);
        break;
    }
    case IntegerFeedbackClass: {
        const XIntegerFeedbackState *integer = (const XIntegerFeedbackState *)state;
        PUT32(4, integer->resolution);
        PUT32(8, integer->minVal);
        PUT32(12, integer->maxVal);
        break;
    }
    case StringFeedbackClass: {
        const XStringFeedbackState *str = (const XStringFeedbackState *)state;
        PUT16(4, str->max_symbols);
        PUT16(6, str->num_syms_supported);
        for (int i = 0; i < str->num_syms_supported; i++)
            PUT32(8 + 4 * i, str->syms_supported[i]);
        break;
    }
    }
}

static void GetFeedback(X11WasmWire *w, XDevice *device)
{
    int count = 0;
    XFeedbackState *list = XGetFeedbackControl(w->display, device, &count);
    if (!list) {
        WireError(w, BadAlloc, 0);
        return;
    }
    size_t total = 0;
    XFeedbackState *state = list;
    for (int i = 0; i < count; i++) {
        size_t length = FeedbackSize(state);
        if (!length || length > UINT16_MAX) {
            WireError(w, BadImplementation, state->class);
            goto done;
        }
        total += length;
        state = (XFeedbackState *)((char *)state + state->length);
    }
    unsigned char *reply = WireXIReply(w, total);
    if (reply) {
        PUT16(8, count);
        size_t offset = 32;
        state = list;
        for (int i = 0; i < count; i++) {
            PutFeedback(w, reply + offset, state);
            offset += FeedbackSize(state);
            state = (XFeedbackState *)((char *)state + state->length);
        }
    }
done:
    XFreeFeedbackList(list);
}

static void ChangeFeedback(X11WasmWire *w, XDevice *device, const unsigned char *p, size_t n)
{
    if (n < 16 || U16(14) != n - 12) {
        WireError(w, BadLength, 0);
        return;
    }
    int feedbackClass = p[9];
    if (p[12] != feedbackClass) {
        WireError(w, BadValue, p[12]);
        return;
    }
    unsigned long mask = U32(4);
    int id = p[13];
    /* The inner length is a byte count; check it before reading class-specific fields. */
    size_t length = n - 12;
    p += 12;
    switch (feedbackClass) {
    case KbdFeedbackClass: {
        if (length != sizeof(xKbdFeedbackCtl))
            break;
        XKbdFeedbackControl f = {
            .class = feedbackClass, .length = sizeof(f), .id = id, .key = p[4],
            .auto_repeat_mode = p[5], .click = (int8_t)p[6], .percent = (int8_t)p[7],
            .pitch = I16(8), .duration = I16(10), .led_mask = U32(12), .led_value = U32(16),
        };
        XChangeFeedbackControl(w->display, device, mask, (XFeedbackControl *)&f);
        return;
    }
    case PtrFeedbackClass: {
        if (length != sizeof(xPtrFeedbackCtl))
            break;
        XPtrFeedbackControl f = {
            .class = feedbackClass, .length = sizeof(f), .id = id, .accelNum = I16(6),
            .accelDenom = I16(8), .threshold = I16(10),
        };
        XChangeFeedbackControl(w->display, device, mask, (XFeedbackControl *)&f);
        return;
    }
    case BellFeedbackClass: {
        if (length != sizeof(xBellFeedbackCtl))
            break;
        XBellFeedbackControl f = {
            .class = feedbackClass, .length = sizeof(f), .id = id, .percent = (int8_t)p[4],
            .pitch = I16(8), .duration = I16(10),
        };
        XChangeFeedbackControl(w->display, device, mask, (XFeedbackControl *)&f);
        return;
    }
    case LedFeedbackClass: {
        if (length != sizeof(xLedFeedbackCtl))
            break;
        XLedFeedbackControl f = {
            .class = feedbackClass, .length = sizeof(f), .id = id,
            .led_mask = U32(4), .led_values = U32(8),
        };
        XChangeFeedbackControl(w->display, device, mask, (XFeedbackControl *)&f);
        return;
    }
    case IntegerFeedbackClass: {
        if (length != sizeof(xIntegerFeedbackCtl))
            break;
        XIntegerFeedbackControl f = {
            .class = feedbackClass, .length = sizeof(f), .id = id, .int_to_display = (int32_t)U32(4),
        };
        XChangeFeedbackControl(w->display, device, mask, (XFeedbackControl *)&f);
        return;
    }
    case StringFeedbackClass: {
        if (length < sizeof(xStringFeedbackCtl))
            break;
        int count = U16(6);
        if (!WireTail(w, length, sizeof(xStringFeedbackCtl), count, 4))
            return;
        KeySym *syms = count ? malloc((size_t)count * sizeof(*syms)) : NULL;
        if (count && !syms) {
            WireError(w, BadAlloc, 0);
            return;
        }
        for (int i = 0; i < count; i++)
            syms[i] = U32(8 + 4 * i);
        XStringFeedbackControl f = {
            .class = feedbackClass, .length = sizeof(f), .id = id,
            .num_keysyms = count, .syms_to_display = syms,
        };
        XChangeFeedbackControl(w->display, device, mask, (XFeedbackControl *)&f);
        free(syms);
        return;
    }
    default: {
        XFeedbackControl f = {.class = feedbackClass, .length = sizeof(f), .id = id};
        XChangeFeedbackControl(w->display, device, mask, &f);
        return;
    }
    }
    WireError(w, BadLength, 0);
}

void WireXIState(X11WasmWire *w, const unsigned char *p, size_t n)
{
    XDevice device = {.device_id = p[4]};
    switch (p[1]) {
    case X_GetFeedbackControl:
        GetFeedback(w, &device);
        break;
    case X_ChangeFeedbackControl:
        device.device_id = p[8];
        ChangeFeedback(w, &device, p, n);
        break;
    case X_GetDeviceKeyMapping:
        GetKeyMapping(w, &device, p);
        break;
    case X_ChangeDeviceKeyMapping:
        ChangeKeyMapping(w, &device, p, n);
        break;
    case X_GetDeviceModifierMapping:
        GetModifierMapping(w, &device);
        break;
    case X_SetDeviceModifierMapping: {
        if (!WireTail(w, n, 8, p[5] * 8, 1))
            return;
        XModifierKeymap *map = XNewModifiermap(p[5]);
        if (!map) {
            WireError(w, BadAlloc, 0);
            return;
        }
        for (size_t i = 0; i < (size_t)p[5] * 8; ++i)
            map->modifiermap[i] = p[8 + i];
        WireXIStatus(w, XSetDeviceModifierMapping(w->display, &device, map));
        XFreeModifiermap(map);
        break;
    }
    case X_GetDeviceButtonMapping:
        GetButtonMapping(w, &device);
        break;
    case X_SetDeviceButtonMapping: {
        if (!WireTail(w, n, 8, p[5], 1))
            return;
        int status = XSetDeviceButtonMapping(w->display, &device, (unsigned char *)(p + 8), p[5]);
        /* XI sends this status before the mapping notification it generated. */
        unsigned char *reply = WireReplyBeforeEvents(w, 0);
        if (reply) {
            reply[1] = p[1];
            reply[8] = status;
        }
        break;
    }
    case X_QueryDeviceState:
        QueryState(w, &device);
        break;
    case X_DeviceBell:
        XDeviceBell(w->display, &device, p[6], p[5], (int8_t)p[7]);
        break;
    case X_SetDeviceValuators: {
        if (!WireTail(w, n, 8, p[6], 4))
            return;
        int values[UINT8_MAX];
        for (int i = 0; i < p[6]; i++)
            values[i] = (int32_t)U32(8 + 4 * i);
        WireXIStatus(w, XSetDeviceValuators(w->display, &device, values, p[5], p[6]));
        break;
    }
    case X_GetDeviceControl:
        device.device_id = p[6];
        GetControl(w, &device, U16(4));
        break;
    case X_ChangeDeviceControl:
        device.device_id = p[6];
        ChangeControl(w, &device, p, n);
        break;
    default:
        WireError(w, BadRequest, 0);
        break;
    }
}
