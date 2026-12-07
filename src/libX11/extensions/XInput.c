#include <stddef.h>

#include "XiInt.h"
#include "XIDevice.h"
#include "XIEvents.h"

XID BrowserXiCorePointer = BROWSER_XI_CORE_POINTER;
XID BrowserXiCoreKeyboard = BROWSER_XI_CORE_KEYBOARD;

unsigned long
BrowserXiBeginRequest(Display **display)
{
    if (!*display) *display = X11WasmGetDisplay(NULL);
    BrowserFlushPixmapRequests(*display);
    BrowserClient *client = BrowserClientForDisplay(*display);
    if (!client || client->wire) return 0;
    ++LastKnownRequestProcessed(*display);
    BrowserSyncRequestState(*display);
    return client->id;
}

void
BrowserXiEndRequest(unsigned long *clientId)
{
    /* An X error handler may close its own connection. */
    BrowserClient *client = *clientId ? BrowserClientForId(*clientId) : NULL;
    if (client) BrowserInvokeAfterFunction(client->display);
}

int
BrowserXiIsPointer(XID id)
{
    return id == BROWSER_XI_CORE_POINTER || id == BROWSER_XI_POINTER;
}

int
BrowserXiIsKeyboard(XID id)
{
    return id == BROWSER_XI_CORE_KEYBOARD || id == BROWSER_XI_KEYBOARD;
}

int
BrowserXiError(Display *display, int code, XID value, int minor)
{
    BrowserReportCurrentXError(display, code, value, BROWSER_XI_OPCODE, minor);
    return 0;
}

static Bool
IsExtensionDevice(XID id)
{
    return (BrowserXiIsPointer(id) || BrowserXiIsKeyboard(id))
            && id != BrowserXiCorePointer && id != BrowserXiCoreKeyboard;
}

int
BrowserXiRequireDevice(Display *display, XID id, int minor)
{
    BrowserClient *client = BrowserClientForDisplay(display);

    if (!client || !IsExtensionDevice(id) || !(client->xiOpenDevices & (1u << id))) {
        return BrowserXiError(display, BROWSER_XI_ERROR + XI_BadDevice, id, minor);
    }
    return 1;
}

XExtensionVersion *
XGetExtensionVersion(Display *display, const char *name)
{
    BROWSER_XI_REQUEST(display, NULL);
    /* The historical name is sent to the XI opcode; its bytes do not select
     * a different extension on the server. */
    (void)name;
    XExtensionVersion *version = malloc(sizeof(*version));
    if (version) {
        *version = (XExtensionVersion){
            .present = True,
            .major_version = XI_Add_XChangeDeviceControl_Major,
            .minor_version = XI_Add_XChangeDeviceControl_Minor
        };
    }

    return version;
}

typedef struct {
    XButtonInfo buttons;
    XValuatorInfo valuators;
    XAxisInfo axes[BrowserXIAxes];
} PointerClasses;

/* XFreeDeviceList releases a single allocation, including names and the
 * variable-length class records exposed to clients. */
typedef struct {
    XDeviceInfo devices[4];
    union {
        PointerClasses pointer;
        XKeyInfo keyboard;
    } inputs[4];
    char names[4][32];
} DeviceList;

XDeviceInfo *
XListInputDevices(Display *display, int *count)
{
    BROWSER_XI_REQUEST(display, NULL);
    static const char *const names[] = {
        "Core pointer", "Core keyboard", "Browser pointer", "Browser keyboard"
    };
    int i;

    if (count) *count = 0;
    DeviceList *list = calloc(1, sizeof(*list));
    if (!list) return NULL;
    /* DOM positions are relative to the event's root. The physical axes
     * cover every root, independent of the listing client's default screen. */
    int maxX = 0, maxY = 0;
    for (int screen = 0; screen < ScreenCount(display); screen++) {
        int x = DisplayWidth(display, screen) - 1;
        int y = DisplayHeight(display, screen) - 1;
        if (x > maxX) maxX = x;
        if (y > maxY) maxY = y;
    }
    Atom pointerType = BrowserInternAtomBytes(display, XI_MOUSE, sizeof(XI_MOUSE) - 1, False);
    Atom keyboardType = BrowserInternAtomBytes(display, XI_KEYBOARD, sizeof(XI_KEYBOARD) - 1, False);
    for (i = 0; i < 4; i++) {
        XDeviceInfo *info = &list->devices[i];
        XID id = BROWSER_XI_CORE_POINTER + i;
        info->id = id;
        info->name = strcpy(list->names[i], names[i]);
        info->use = id == BrowserXiCorePointer ? IsXPointer
                : id == BrowserXiCoreKeyboard ? IsXKeyboard : IsXExtensionDevice;
        if (BrowserXiIsPointer(id)) {
            PointerClasses *classes = &list->inputs[i].pointer;
            info->type = pointerType;
            info->num_classes = 2;
            info->inputclassinfo = (XAnyClassPtr)&classes->buttons;
            classes->buttons.class = ButtonClass;
            classes->buttons.length = offsetof(PointerClasses, valuators);
            classes->buttons.num_buttons = BrowserXIButtons;
            classes->valuators.class = ValuatorClass;
            classes->valuators.length = sizeof(*classes) - classes->buttons.length;
            classes->valuators.num_axes = BrowserXIAxes;
            classes->valuators.mode = BrowserXIDeviceMode(id);
            classes->valuators.motion_buffer = X11_WASM_MOTION_BUFFER_SIZE;
            classes->valuators.axes = classes->axes;
            classes->axes[0].max_value = maxX;
            classes->axes[1].max_value = maxY;
            for (int axis = 0; axis < BrowserXIAxes; axis++) {
                classes->axes[axis].resolution = BrowserXIDeviceResolution(id, axis);
            }
        } else {
            XKeyInfo *keys = &list->inputs[i].keyboard;
            info->type = keyboardType;
            info->num_classes = 1;
            info->inputclassinfo = (XAnyClassPtr)keys;
            keys->class = KeyClass;
            keys->length = sizeof(*keys);
            keys->min_keycode = display->min_keycode;
            keys->max_keycode = display->max_keycode;
            keys->num_keys = keys->max_keycode - keys->min_keycode + 1;
        }
    }
    if (count) *count = i;
    return list->devices;
}

void
XFreeDeviceList(XDeviceInfo *devices)
{
    free(devices);
}

XDevice *
XOpenDevice(Display *display, XID id)
{
    BROWSER_XI_REQUEST(display, NULL);
    static const XInputClassInfo pointerClasses[] = {
        {ButtonClass, BROWSER_XI_EVENT + XI_DeviceButtonPress},
        {ValuatorClass, BROWSER_XI_EVENT + XI_DeviceMotionNotify},
        {FeedbackClass, 0},
        {FocusClass, BROWSER_XI_EVENT + XI_DeviceFocusIn},
        {OtherClass, BROWSER_XI_EVENT + XI_DeviceStateNotify}
    };
    static const XInputClassInfo keyboardClasses[] = {
        {KeyClass, BROWSER_XI_EVENT + XI_DeviceKeyPress},
        {FeedbackClass, 0},
        {FocusClass, BROWSER_XI_EVENT + XI_DeviceFocusIn},
        {OtherClass, BROWSER_XI_EVENT + XI_DeviceStateNotify}
    };
    BrowserClient *client = BrowserClientForDisplay(display);
    if (!client || !IsExtensionDevice(id)) {
        BrowserXiError(display, BROWSER_XI_ERROR + XI_BadDevice, id, X_OpenDevice);
        return NULL;
    }
    Bool pointer = BrowserXiIsPointer(id);
    const XInputClassInfo *classes = pointer ? pointerClasses : keyboardClasses;
    size_t bytes = pointer ? sizeof(pointerClasses) : sizeof(keyboardClasses);
    XDevice *device = malloc(sizeof(*device) + bytes);
    if (!device) return NULL;
    device->device_id = id;
    device->num_classes = bytes / sizeof(*classes);
    device->classes = (XInputClassInfo *)(device + 1);
    memcpy(device->classes, classes, bytes);
    /* XI OpenDevice is idempotent for a client; one CloseDevice revokes access. */
    client->xiOpenDevices |= 1u << id;
    return device;
}

int
BrowserXiCloseDevice(Display *display, XID id)
{
    if (BrowserXiRequireDevice(display, id, X_CloseDevice)) {
        BrowserXICloseInputDevice(display, id);
        BrowserClientForDisplay(display)->xiOpenDevices &= ~(1u << id);
    }
    return Success;
}

int
XCloseDevice(Display *display, XDevice *device)
{
    BROWSER_XI_REQUEST(display, NoSuchExtension);
    int status = BrowserXiCloseDevice(display, device ? device->device_id : 0);
    free(device);
    return status;
}

void _xibaddevice(Display *d, int *e) { (void)d; *e = BROWSER_XI_ERROR + XI_BadDevice; }
void _xibadclass(Display *d, int *e) { (void)d; *e = BROWSER_XI_ERROR + XI_BadClass; }
void _xibadevent(Display *d, int *e) { (void)d; *e = BROWSER_XI_ERROR + XI_BadEvent; }
void _xibadmode(Display *d, int *e) { (void)d; *e = BROWSER_XI_ERROR + XI_BadMode; }
void _xidevicebusy(Display *d, int *e) { (void)d; *e = BROWSER_XI_ERROR + XI_DeviceBusy; }
