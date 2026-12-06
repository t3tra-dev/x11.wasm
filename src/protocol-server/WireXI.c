#include "WireInt.h"
#include "extensions/XiInt.h"

/* A negative entry denotes a request with a counted tail. Validate the fixed
 * header before looking at counts, then check the exact padded length. */
#define FIXED(name) [X_##name] = sz_x##name##Req
#define VARIABLE(name) [X_##name] = -sz_x##name##Req
static const signed char xiRequestBytes[] = {
    VARIABLE(GetExtensionVersion), FIXED(ListInputDevices), FIXED(OpenDevice),
    FIXED(CloseDevice), FIXED(SetDeviceMode), VARIABLE(SelectExtensionEvent),
    FIXED(GetSelectedExtensionEvents), VARIABLE(ChangeDeviceDontPropagateList),
    FIXED(GetDeviceDontPropagateList), FIXED(GetDeviceMotionEvents),
    FIXED(ChangeKeyboardDevice), FIXED(ChangePointerDevice), VARIABLE(GrabDevice),
    FIXED(UngrabDevice), VARIABLE(GrabDeviceKey), FIXED(UngrabDeviceKey),
    VARIABLE(GrabDeviceButton), FIXED(UngrabDeviceButton), FIXED(AllowDeviceEvents),
    FIXED(GetDeviceFocus), FIXED(SetDeviceFocus), FIXED(GetFeedbackControl),
    [X_ChangeFeedbackControl] = -(sz_xChangeFeedbackControlReq + 4),
    FIXED(GetDeviceKeyMapping), VARIABLE(ChangeDeviceKeyMapping),
    FIXED(GetDeviceModifierMapping), VARIABLE(SetDeviceModifierMapping),
    FIXED(GetDeviceButtonMapping), VARIABLE(SetDeviceButtonMapping), FIXED(QueryDeviceState),
    VARIABLE(SendExtensionEvent), FIXED(DeviceBell), VARIABLE(SetDeviceValuators),
    FIXED(GetDeviceControl), [X_ChangeDeviceControl] = -(sz_xChangeDeviceControlReq + 4)
};
#undef FIXED
#undef VARIABLE

unsigned char *WireXIReply(X11WasmWire *w, size_t extra)
{
    unsigned char *reply = WireReply(w, extra);
    if (reply)
        reply[1] = w->minor;
    return reply;
}

void WireXIStatus(X11WasmWire *w, int status)
{
    unsigned char *reply = WireXIReply(w, 0);
    if (reply)
        reply[8] = status;
}

static size_t EncodeClass(X11WasmWire *w, XAnyClassPtr c, unsigned char *out)
{
    size_t size;
    switch (c->class) {
    case KeyClass: {
        XKeyInfo *keys = (XKeyInfo *)c;
        size = sizeof(xKeyInfo);
        if (out) {
            out[2] = keys->min_keycode;
            out[3] = keys->max_keycode;
            WirePut16(w, out + 4, keys->num_keys);
        }
        break;
    }
    case ButtonClass:
        size = sizeof(xButtonInfo);
        if (out)
            WirePut16(w, out + 2, ((XButtonInfo *)c)->num_buttons);
        break;
    case ValuatorClass: {
        XValuatorInfo *v = (XValuatorInfo *)c;
        size = sizeof(xValuatorInfo) + (size_t)v->num_axes * sizeof(xAxisInfo);
        if (size > UINT8_MAX)
            return 0;
        if (out) {
            out[2] = v->num_axes;
            out[3] = v->mode;
            WirePut32(w, out + 4, v->motion_buffer);
            for (unsigned i = 0; i < v->num_axes; ++i) {
                unsigned char *axis = out + sizeof(xValuatorInfo) + i * sizeof(xAxisInfo);
                WirePut32(w, axis, v->axes[i].resolution);
                WirePut32(w, axis + 4, v->axes[i].min_value);
                WirePut32(w, axis + 8, v->axes[i].max_value);
            }
        }
        break;
    }
    default:
        return 0;
    }
    if (out) {
        out[0] = c->class;
        out[1] = size;
    }
    return size;
}

static void ListDevices(X11WasmWire *w)
{
    int count = 0;
    XDeviceInfo *list = XListInputDevices(w->display, &count);
    if (!list || count < 0 || count > UINT8_MAX) {
        WireError(w, BadAlloc, 0);
        if (list)
            XFreeDeviceList(list);
        return;
    }
    size_t classBytes = 0, nameBytes = 1; /* XI1 appends a NUL after the last STRING8. */
    for (int i = 0; i < count; ++i) {
        size_t len = strlen(list[i].name);
        if (len > UINT8_MAX || list[i].num_classes > UINT8_MAX)
            goto badInfo;
        nameBytes += 1 + len;
        XAnyClassPtr c = list[i].inputclassinfo;
        for (int j = 0; j < list[i].num_classes; ++j) {
            size_t bytes = EncodeClass(w, c, NULL);
            if (!bytes)
                goto badInfo;
            classBytes += bytes;
            c = (XAnyClassPtr)((char *)c + c->length);
        }
    }
    size_t deviceBytes = (size_t)count * sizeof(xDeviceInfo);
    unsigned char *reply = WireXIReply(w, deviceBytes + classBytes + nameBytes);
    if (reply) {
        reply[8] = count;
        unsigned char *device = reply + 32;
        unsigned char *classInfo = device + deviceBytes;
        unsigned char *name = classInfo + classBytes;
        for (int i = 0; i < count; ++i, device += sizeof(xDeviceInfo)) {
            WirePut32(w, device, list[i].type);
            device[4] = list[i].id;
            device[5] = list[i].num_classes;
            device[6] = list[i].use;
            XAnyClassPtr c = list[i].inputclassinfo;
            for (int j = 0; j < list[i].num_classes; ++j) {
                classInfo += EncodeClass(w, c, classInfo);
                c = (XAnyClassPtr)((char *)c + c->length);
            }
            size_t len = strlen(list[i].name);
            *name++ = len;
            memcpy(name, list[i].name, len);
            name += len;
        }
    }
    XFreeDeviceList(list);
    return;
badInfo:
    XFreeDeviceList(list);
    WireError(w, BadImplementation, 0);
}

static void OpenDevice(X11WasmWire *w, unsigned char id)
{
    XDevice *device = XOpenDevice(w->display, id);
    if (!device) {
        WireError(w, BadAlloc, 0); /* Preserve any BadDevice already reported. */
        return;
    }
    unsigned char *reply = WireXIReply(w, (size_t)device->num_classes * 2);
    if (reply) {
        reply[8] = device->num_classes;
        for (int i = 0; i < device->num_classes; ++i) {
            reply[32 + 2 * i] = device->classes[i].input_class;
            reply[33 + 2 * i] = device->classes[i].event_type_base;
        }
    }
    XFree(device); /* Keep the server-side open until CloseDevice or disconnect. */
}

static void GetMotion(X11WasmWire *w, const unsigned char *p)
{
    int count = 0, mode = 0, axes = 0;
    XDevice device = {.device_id = p[12]};
    XDeviceTimeCoord *history =
        XGetDeviceMotionEvents(w->display, &device, U32(4), U32(8), &count, &mode, &axes);
    size_t stride = 4u * (1u + (unsigned)axes);
    unsigned char *reply = WireXIReply(w, (size_t)count * stride);
    if (reply) {
        PUT32(8, count);
        reply[12] = axes;
        reply[13] = mode;
        for (int i = 0; i < count; ++i) {
            unsigned char *sample = reply + 32 + i * stride;
            WirePut32(w, sample, history[i].time);
            for (int j = 0; j < axes; ++j)
                WirePut32(w, sample + 4 + j * 4, history[i].data[j]);
        }
    }
    if (history)
        XFreeDeviceMotionEvents(history);
}

static void GetClasses(X11WasmWire *w, Window window, int minor)
{
    int ownCount = 0, allCount = 0;
    XEventClass *own = NULL, *all = NULL;
    if (minor == X_GetSelectedExtensionEvents)
        XGetSelectedExtensionEvents(w->display, window, &ownCount, &own, &allCount, &all);
    else
        own = XGetDeviceDontPropagateList(w->display, window, &ownCount);
    if (ownCount > UINT16_MAX || allCount > UINT16_MAX)
        WireError(w, BadAlloc, 0);
    unsigned char *reply = WireXIReply(w, ((size_t)ownCount + allCount) * 4);
    if (reply) {
        PUT16(8, ownCount);
        PUT16(10, allCount);
        for (int i = 0; i < ownCount; ++i)
            PUT32(32 + 4 * i, own[i]);
        for (int i = 0; i < allCount; ++i)
            PUT32(32 + 4 * (ownCount + i), all[i]);
    }
    XFree(own);
    XFree(all);
}

/* These requests each carry one trailing list of CARD32 event classes. */
static void ClassRequest(X11WasmWire *w, const unsigned char *p, size_t n)
{
    int minor = p[1];
    size_t header = -xiRequestBytes[minor];
    int countOffset = (minor == X_GrabDevice) ? 12 : (minor == X_GrabDeviceButton) ? 10 : 8;
    int count = U16(countOffset);
    if (!WireTail(w, n, header, count, 4))
        return;
    XEventClass *classes = count ? malloc((size_t)count * sizeof(*classes)) : NULL;
    if (count && !classes) {
        WireError(w, BadAlloc, 0);
        return;
    }
    for (int i = 0; i < count; ++i)
        classes[i] = U32(header + 4 * i);
    Display *d = w->display;
    Window window = U32(4);
    switch (minor) {
    case X_SelectExtensionEvent:
        XSelectExtensionEvent(d, window, classes, count);
        break;
    case X_ChangeDeviceDontPropagateList:
        XChangeDeviceDontPropagateList(d, window, count, classes, p[10]);
        break;
    case X_GrabDevice: {
        XDevice device = {.device_id = p[17]};
        WireXIStatus(w, XGrabDevice(d, &device, window, p[16], count, classes, p[14], p[15], U32(8)));
        break;
    }
    case X_GrabDeviceKey: {
        XDevice modifier = {.device_id = p[12]}, device = {.device_id = p[13]};
        XGrabDeviceKey(d, &device, p[14], U16(10), p[12] == UseXKeyboard ? NULL : &modifier,
                       window, p[17], count, classes, p[15], p[16]);
        break;
    }
    case X_GrabDeviceButton: {
        XDevice device = {.device_id = p[8]}, modifier = {.device_id = p[9]};
        XGrabDeviceButton(d, &device, p[16], U16(12), p[9] == UseXKeyboard ? NULL : &modifier,
                          window, p[17], count, classes, p[14], p[15]);
        break;
    }
    }
    free(classes);
}

void WireXI(X11WasmWire *w, const unsigned char *p, size_t n)
{
    int minor = p[1];
    if (!minor || (size_t)minor >= sizeof(xiRequestBytes)) {
        WireError(w, BadRequest, 0);
        return;
    }
    int bytes = xiRequestBytes[minor];
    if (bytes > 0 ? n != (size_t)bytes : n < (size_t)-bytes) {
        WireError(w, BadLength, 0);
        return;
    }
    Display *d = w->display;
    unsigned char *reply;
    XDevice device = {0};
    switch (minor) {
    case X_GetExtensionVersion: {
        if (!WireTail(w, n, 8, U16(4), 1))
            return;
        /* The historical name is unused; the major opcode identifies XI. */
        XExtensionVersion *version = XGetExtensionVersion(d, INAME);
        if (!version) {
            WireError(w, BadAlloc, 0);
            return;
        }
        if ((reply = WireXIReply(w, 0))) {
            PUT16(8, version->major_version);
            PUT16(10, version->minor_version);
            reply[12] = version->present;
        }
        XFree(version);
        break;
    }
    case X_ListInputDevices:
        ListDevices(w);
        break;
    case X_OpenDevice:
        OpenDevice(w, p[4]);
        break;
    case X_CloseDevice:
        BrowserXiCloseDevice(d, p[4]);
        break;
    case X_SetDeviceMode:
        device.device_id = p[4];
        WireXIStatus(w, XSetDeviceMode(d, &device, p[5]));
        break;
    case X_SelectExtensionEvent:
    case X_ChangeDeviceDontPropagateList:
    case X_GrabDevice:
    case X_GrabDeviceKey:
    case X_GrabDeviceButton:
        ClassRequest(w, p, n);
        break;
    case X_GetSelectedExtensionEvents:
    case X_GetDeviceDontPropagateList:
        GetClasses(w, U32(4), minor);
        break;
    case X_GetDeviceMotionEvents:
        GetMotion(w, p);
        break;
    case X_ChangeKeyboardDevice:
        device.device_id = p[4];
        WireXIStatus(w, XChangeKeyboardDevice(d, &device));
        break;
    case X_ChangePointerDevice:
        device.device_id = p[6];
        WireXIStatus(w, XChangePointerDevice(d, &device, p[4], p[5]));
        break;
    case X_UngrabDevice:
        device.device_id = p[8];
        XUngrabDevice(d, &device, U32(4));
        break;
    case X_UngrabDeviceKey:
    case X_UngrabDeviceButton: {
        device.device_id = p[12];
        XDevice modifier = {.device_id = p[10]};
        XDevice *mod = p[10] == UseXKeyboard ? NULL : &modifier;
        if (minor == X_UngrabDeviceKey)
            XUngrabDeviceKey(d, &device, p[11], U16(8), mod, U32(4));
        else
            XUngrabDeviceButton(d, &device, p[11], U16(8), mod, U32(4));
        break;
    }
    case X_AllowDeviceEvents:
        device.device_id = p[9];
        XAllowDeviceEvents(d, &device, p[8], U32(4));
        break;
    case X_GetDeviceFocus: {
        device.device_id = p[4];
        Window focus = None;
        int revert = 0;
        Time time = CurrentTime;
        XGetDeviceFocus(d, &device, &focus, &revert, &time);
        if ((reply = WireXIReply(w, 0))) {
            PUT32(8, focus);
            PUT32(12, time);
            reply[16] = revert;
        }
        break;
    }
    case X_SetDeviceFocus:
        device.device_id = p[13];
        XSetDeviceFocus(d, &device, U32(4), p[12], U32(8));
        break;
    case X_SendExtensionEvent:
        WireXISendEvent(w, p, n);
        break;
    default:
        WireXIState(w, p, n);
        break;
    }
}
