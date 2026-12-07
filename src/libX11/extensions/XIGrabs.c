/* X Input Extension active and passive grabs, including synchronous input. */
#include "XIEvents.h"
#include "XIGrabs.h"
#include "XIDevice.h"

#define FIRST_DEVICE BROWSER_XI_CORE_POINTER
#define LAST_DEVICE BROWSER_XI_KEYBOARD
#define DEVICE_BIT(id) (1u << (id))
#define ALL_DEVICES ((DEVICE_BIT(LAST_DEVICE + 1) - 1) & ~(DEVICE_BIT(FIRST_DEVICE) - 1))

typedef struct {
    Display *client;
    Window window;
    unsigned mask;
    Bool ownerEvents;
    int thisMode, otherMode;
} GrabSpec;

typedef struct {
    GrabSpec spec;
    unsigned frozen;
    Bool syncNext, syncAll, replayable;
    int triggerType;
    unsigned triggerDetail;
    XiRawInput replay;
} ActiveGrab;

typedef struct PassiveGrab {
    struct PassiveGrab *next;
    GrabSpec spec;
    XID device, modifierDevice;
    unsigned detail;
    /* Each of the 256 core modifier combinations is independently removable. */
    uint32_t modifiers[8];
} PassiveGrab;

typedef struct PendingInput {
    struct PendingInput *next;
    XiRawInput input;
} PendingInput;

/* A stepped core grab may also freeze extension devices after SyncAll. */
typedef struct {
    Display *client;
    unsigned frozen;
    Bool syncAll;
} CoreStep;

static CoreStep coreStep[2];
static ActiveGrab active[LAST_DEVICE + 1];
static Time lastGrab[LAST_DEVICE + 1];
static PassiveGrab *passives;
static PendingInput *pending, **pendingTail = &pending;
static int draining;

static void ResumeInput(void);

static int KnownDevice(XID id)
{
    return id >= FIRST_DEVICE && id <= LAST_DEVICE;
}

static Display *CoreOwner(int keyboard)
{
    return keyboard ? x11wasm_browserDisplay.keyboardGrabClient : x11wasm_browserDisplay.pointerGrabClient;
}

static CoreStep *CoreGrab(int keyboard)
{
    CoreStep *g = &coreStep[keyboard];
    Display *owner = CoreOwner(keyboard);
    if (g->client != owner) {
        *g = (CoreStep){ .client = owner };
        int otherMode = keyboard ? x11wasm_browserDisplay.keyboardGrabPointerMode :
                x11wasm_browserDisplay.pointerGrabKeyboardMode;
        if (owner && otherMode == GrabModeSync) {
            g->frozen = ALL_DEVICES & ~(DEVICE_BIT(BrowserXiCorePointer) |
                    DEVICE_BIT(BrowserXiCoreKeyboard));
        }
    }
    return g;
}

static unsigned FrozenBy(Display *client)
{
    unsigned mask = 0;
    for (XID i = FIRST_DEVICE; i <= LAST_DEVICE; i++)
        if (active[i].spec.client == client) mask |= active[i].frozen;
    for (int k = 0; k <= 1; k++) {
        if (CoreGrab(k)->client == client) mask |= coreStep[k].frozen;
        if (BrowserCoreFrozenBy(client, k))
            mask |= DEVICE_BIT(k ? BrowserXiCoreKeyboard : BrowserXiCorePointer);
    }
    return mask;
}

int BrowserXIIsFrozen(XID device)
{
    if (!KnownDevice(device)) return 0;
    for (int k = 0; k <= 1; k++)
        if (CoreGrab(k)->frozen & DEVICE_BIT(device)) return 1;
    for (XID i = FIRST_DEVICE; i <= LAST_DEVICE; i++)
        if (active[i].frozen & DEVICE_BIT(device)) return 1;
    return 0;
}

int BrowserXIGrabStatus(Display *requester, XID device)
{
    if (!KnownDevice(device)) return GrabSuccess;
    if (active[device].spec.client && active[device].spec.client != requester)
        return AlreadyGrabbed;
    for (int k = 0; k <= 1; k++)
        if ((CoreGrab(k)->frozen & DEVICE_BIT(device)) && coreStep[k].client != requester)
            return GrabFrozen;
    for (XID i = FIRST_DEVICE; i <= LAST_DEVICE; i++)
        if ((active[i].frozen & DEVICE_BIT(device)) && active[i].spec.client != requester)
            return GrabFrozen;
    return GrabSuccess;
}

static int GrabWindow(Display *display, Window window, int minor)
{
    X11WasmResource *r = BrowserFindServerResource(window);
    if (r && r->type == X11_WASM_RESOURCE_WINDOW) return 1;
    return BrowserXiError(display, BadWindow, window, minor);
}

static int CheckOptions(const GrabSpec *spec, int minor)
{
    if (spec->ownerEvents != True && spec->ownerEvents != False)
        return BrowserXiError(spec->client, BadValue, spec->ownerEvents, minor);
    if (spec->thisMode != GrabModeAsync && spec->thisMode != GrabModeSync)
        return BrowserXiError(spec->client, BadValue, spec->thisMode, minor);
    if (spec->otherMode != GrabModeAsync && spec->otherMode != GrabModeSync)
        return BrowserXiError(spec->client, BadValue, spec->otherMode, minor);
    return 1;
}

static void Thaw(Display *client, unsigned devices)
{
    if (!devices) return;
    for (int k = 0; k <= 1; k++)
        if (CoreGrab(k)->client == client) coreStep[k].frozen &= ~devices;
    BrowserCoreThawForXI(client, (devices & DEVICE_BIT(BrowserXiCorePointer)) != 0,
            (devices & DEVICE_BIT(BrowserXiCoreKeyboard)) != 0);
    for (XID i = FIRST_DEVICE; i <= LAST_DEVICE; i++) {
        ActiveGrab *g = &active[i];
        if (g->spec.client != client) continue;
        g->frozen &= ~devices;
        if (devices & DEVICE_BIT(i)) {
            g->syncNext = False;
            g->replayable = False;
        }
    }
}

static void Activate(XID id, const GrabSpec *spec, Time time, int trigger, unsigned detail)
{
    ActiveGrab *g = &active[id];
    Window from = g->spec.client ? g->spec.window : BrowserXIDeviceRawFocus(id);
    if (spec->thisMode == GrabModeAsync) Thaw(spec->client, DEVICE_BIT(id));
    *g = (ActiveGrab){ .spec = *spec, .triggerType = trigger, .triggerDetail = detail };
    if (spec->thisMode == GrabModeSync) g->frozen |= DEVICE_BIT(id);
    if (spec->otherMode == GrabModeSync) g->frozen |= ALL_DEVICES & ~DEVICE_BIT(id);
    lastGrab[id] = BrowserRequestEffectiveTime(time);
    BrowserXIFocusTransition(id, from, spec->window, lastGrab[id], NotifyGrab);
}

static void Release(XID id, Time time)
{
    Window from = active[id].spec.window;
    active[id] = (ActiveGrab){0};
    BrowserXIFocusTransition(id, from, BrowserXIDeviceRawFocus(id), time, NotifyUngrab);
}

int XGrabDevice(Display *d, XDevice *device, Window w, Bool owner, int count,
        XEventClass *classes, int thisMode, int otherMode, Time time)
{
    BROWSER_XI_REQUEST(d, NoSuchExtension);
    XID id = device ? device->device_id : 0;
    GrabSpec spec = { .client = d, .window = w, .ownerEvents = owner,
            .thisMode = thisMode, .otherMode = otherMode };
    if (!BrowserXiRequireDevice(d, id, X_GrabDevice) || !GrabWindow(d, w, X_GrabDevice) ||
            !CheckOptions(&spec, X_GrabDevice) ||
            !BrowserXIClassMask(d, id, count, classes, X_GrabDevice, &spec.mask)) return GrabSuccess;
    if (!BrowserRequestTimeIsValid(time, lastGrab[id])) return GrabInvalidTime;
    if (!BrowserResourceIsVisible(BrowserFindServerResource(w))) return GrabNotViewable;
    int status = BrowserXIGrabStatus(d, id);
    if (status != GrabSuccess) return status;
    Activate(id, &spec, time, 0, 0);
    ResumeInput();
    return GrabSuccess;
}

int XUngrabDevice(Display *d, XDevice *device, Time time)
{
    BROWSER_XI_REQUEST(d, NoSuchExtension);
    XID id = device ? device->device_id : 0;
    if (BrowserXiRequireDevice(d, id, X_UngrabDevice) && active[id].spec.client == d &&
            BrowserRequestTimeIsValid(time, lastGrab[id])) {
        Release(id, BrowserRequestEffectiveTime(time));
        ResumeInput();
    }
    return Success;
}

static int BitsIntersect(const uint32_t a[8], const uint32_t b[8])
{
    for (int i = 0; i < 8; i++) if (a[i] & b[i]) return 1;
    return 0;
}

static int RemoveBits(uint32_t to[8], const uint32_t remove[8])
{
    uint32_t remaining = 0;
    for (int i = 0; i < 8; i++) remaining |= to[i] &= ~remove[i];
    return remaining == 0;
}

static void FreePassiveList(PassiveGrab *p)
{
    while (p) {
        PassiveGrab *next = p->next;
        free(p);
        p = next;
    }
}

static int SetPassive(Display *d, XDevice *device, XDevice *mod, unsigned detail,
        unsigned modifiers, GrabSpec spec, unsigned count, XEventClass *classes,
        int minor, Bool key, Bool install)
{
    XID id = device ? device->device_id : 0;
    XID modifier = mod ? mod->device_id : UseXKeyboard;
    unsigned minimum = key ? 8 : 1;
    if (!BrowserXiRequireDevice(d, id, minor) ||
            (mod && !BrowserXiRequireDevice(d, modifier, minor)) ||
            !GrabWindow(d, spec.window, minor)) return Success;
    if ((key ? !BrowserXiIsKeyboard(id) : !BrowserXiIsPointer(id)) ||
            (mod && !BrowserXiIsKeyboard(modifier)))
        return BrowserXiError(d, BadMatch, id, minor);
    if (detail && (detail < minimum || detail > 255)) return BrowserXiError(d, BadValue, detail, minor);
    if (modifiers != AnyModifier && modifiers > 255) return BrowserXiError(d, BadValue, modifiers, minor);
    if (install && (!CheckOptions(&spec, minor) ||
            !BrowserXIClassMask(d, id, count, classes, minor, &spec.mask))) return Success;
    uint32_t bits[8] = {0};
    if (modifiers == AnyModifier) memset(bits, 0xff, sizeof(bits));
    else bits[modifiers >> 5] = UINT32_C(1) << (modifiers & 31);

    PassiveGrab *created = NULL;
    if (install) {
        for (PassiveGrab *p = passives; p; p = p->next) {
            if (p->device == id && p->modifierDevice == modifier && p->spec.window == spec.window &&
                    (!detail || detail == p->detail) && p->spec.client != d && BitsIntersect(p->modifiers, bits))
                return BrowserXiError(d, BadAccess, detail, minor);
        }
        /* First reserve the complete wildcard grab. A conflict or allocation
         * failure cannot leave the client's previous set partially replaced. */
        for (unsigned k = detail ? detail : minimum; k <= (detail ? detail : 255); k++) {
            PassiveGrab *p = malloc(sizeof(*p));
            if (!p) {
                FreePassiveList(created);
                return BrowserXiError(d, BadAlloc, id, minor);
            }
            *p = (PassiveGrab){ .next = created, .spec = spec, .device = id,
                    .modifierDevice = modifier, .detail = k };
            memcpy(p->modifiers, bits, sizeof(bits));
            created = p;
        }
    }
    for (PassiveGrab **link = &passives; *link;) {
        PassiveGrab *p = *link;
        if (p->device == id && p->modifierDevice == modifier && p->spec.window == spec.window &&
                p->spec.client == d && (!detail || detail == p->detail) && RemoveBits(p->modifiers, bits)) {
            *link = p->next;
            free(p);
        } else link = &p->next;
    }
    while (created) {
        PassiveGrab *next = created->next;
        created->next = passives;
        passives = created;
        created = next;
    }
    return Success;
}

int XGrabDeviceKey(Display *d, XDevice *dev, unsigned detail, unsigned mods, XDevice *modifier,
        Window w, Bool owner, unsigned count, XEventClass *classes, int thisMode, int otherMode)
{
    BROWSER_XI_REQUEST(d, NoSuchExtension);
    GrabSpec spec = { .client = d, .window = w, .ownerEvents = owner, .thisMode = thisMode, .otherMode = otherMode };
    return SetPassive(d, dev, modifier, detail, mods, spec, count, classes, X_GrabDeviceKey, True, True);
}

int XGrabDeviceButton(Display *d, XDevice *dev, unsigned detail, unsigned mods, XDevice *modifier,
        Window w, Bool owner, unsigned count, XEventClass *classes, int thisMode, int otherMode)
{
    BROWSER_XI_REQUEST(d, NoSuchExtension);
    GrabSpec spec = { .client = d, .window = w, .ownerEvents = owner, .thisMode = thisMode, .otherMode = otherMode };
    return SetPassive(d, dev, modifier, detail, mods, spec, count, classes, X_GrabDeviceButton, False, True);
}

int XUngrabDeviceKey(Display *d, XDevice *dev, unsigned detail, unsigned mods, XDevice *modifier, Window w)
{
    BROWSER_XI_REQUEST(d, NoSuchExtension);
    GrabSpec spec = { .client = d, .window = w };
    return SetPassive(d, dev, modifier, detail, mods, spec, 0, NULL, X_UngrabDeviceKey, True, False);
}

int XUngrabDeviceButton(Display *d, XDevice *dev, unsigned detail, unsigned mods, XDevice *modifier, Window w)
{
    BROWSER_XI_REQUEST(d, NoSuchExtension);
    GrabSpec spec = { .client = d, .window = w };
    return SetPassive(d, dev, modifier, detail, mods, spec, 0, NULL, X_UngrabDeviceButton, False, False);
}

static int ButtonsDown(XID device, unsigned except)
{
    for (unsigned b = 1; b <= BrowserXIButtons; b++)
        if (b != except && BrowserXIDeviceButtonDown(device, b) && BrowserXIDeviceButton(device, b)) return 1;
    return 0;
}

static PassiveGrab *MatchPassive(const XiRawInput *ev, Window replayWindow)
{
    if (!passives) return NULL;
    int type = ev->type - BROWSER_XI_EVENT;
    unsigned detail = ev->detail;
    Bool otherKeys = False, otherNonModifiers = False;
    if (type == XI_DeviceButtonPress) {
        if (ButtonsDown(ev->device, replayWindow ? detail : 0)) return NULL;
        detail = BrowserXIDeviceButton(ev->device, detail);
    } else if (type == XI_DeviceKeyPress) {
        for (unsigned key = 8; key <= 255; key++) {
            if (key == detail || !BrowserXIDeviceKeyDown(ev->device, key)) continue;
            otherKeys = True;
            if (!BrowserXIDeviceKeyModifiers(ev->device, key)) {
                otherNonModifiers = True;
                break;
            }
        }
    } else return NULL;
    if (!detail || otherNonModifiers) return NULL;
    Window target = BrowserXIEventTarget(ev, NULL);
    PassiveGrab *chosen = NULL;
    for (PassiveGrab *p = passives; p; p = p->next) {
        if (p->device != ev->device || p->detail != detail ||
                !BrowserWindowInTree(target, p->spec.window)) continue;
        if (replayWindow && BrowserWindowInTree(replayWindow, p->spec.window)) continue;
        if (otherKeys && p->modifierDevice != ev->device) continue;
        unsigned mods = p->modifierDevice == UseXKeyboard ? ev->coreState & 255 :
                BrowserXIDeviceModifiers(p->modifierDevice) & 255;
        if (!(p->modifiers[mods >> 5] & (UINT32_C(1) << (mods & 31)))) continue;
        /* Ancestors have priority, independent of registration order. */
        if (!chosen || BrowserWindowInTree(chosen->spec.window, p->spec.window)) chosen = p;
    }
    return chosen;
}

void BrowserXIImplicitGrab(Display *client, XID id, Window w, Bool owner, unsigned mask, Time t)
{
    if (!KnownDevice(id) || active[id].spec.client) return;
    GrabSpec spec = { .client = client, .window = w, .ownerEvents = owner, .mask = mask,
            .thisMode = GrabModeAsync, .otherMode = GrabModeAsync };
    Activate(id, &spec, t, XI_DeviceButtonPress, 0);
}

static int QualifiesForSync(int type)
{
    return type == XI_DeviceButtonPress || type == XI_DeviceButtonRelease ||
            type == XI_DeviceKeyPress || type == XI_DeviceKeyRelease;
}

static int ClientArmedSyncAll(Display *client)
{
    for (int k = 0; k <= 1; k++)
        if (CoreGrab(k)->client == client && coreStep[k].syncAll) return 1;
    for (XID i = FIRST_DEVICE; i <= LAST_DEVICE; i++)
        if (active[i].spec.client == client && active[i].syncAll) return 1;
    return 0;
}

static void ArmSyncAll(Display *client, Bool armed)
{
    for (XID i = FIRST_DEVICE; i <= LAST_DEVICE; i++)
        if (active[i].spec.client == client) active[i].syncAll = armed;
    for (int k = 0; k <= 1; k++) {
        if (CoreGrab(k)->client != client) continue;
        coreStep[k].syncAll = armed;
    }
}

void BrowserXICoreGrabReported(Display *client, int keyboard)
{
    if (client && CoreOwner(keyboard) == client && ClientArmedSyncAll(client)) {
        ArmSyncAll(client, False);
        coreStep[keyboard].client = client;
        coreStep[keyboard].frozen = ALL_DEVICES;
    }
}

void BrowserXICoreGrabEnded(int keyboard)
{
    CoreStep *step = &coreStep[keyboard];
    Bool frozen = step->frozen != 0;
    *step = (CoreStep){0};
    if (frozen) ResumeInput();
}

static int ProcessInput(const XiRawInput *ev, Window replayWindow)
{
    ActiveGrab *g = &active[ev->device];
    int type = ev->type - BROWSER_XI_EVENT;
    Bool activated = False;
    if (!g->spec.client) {
        PassiveGrab *p = MatchPassive(ev, replayWindow);
        if (p) {
            Activate(ev->device, &p->spec, ev->time, type, ev->detail);
            activated = True;
        }
    }
    /* The press that activates a passive grab is itself reported even when
     * the grab's event list selects only later events (or is empty). */
    unsigned mask = g->spec.mask;
    if (activated) mask |= 1u << type;
    int delivered = BrowserXIDeliverInput(ev, g->spec.client, g->spec.window,
            g->spec.ownerEvents, mask, !replayWindow);
    if (!g->spec.client) return delivered;
    if ((g->triggerType == XI_DeviceKeyPress && type == XI_DeviceKeyRelease &&
                ev->detail == g->triggerDetail) ||
            (g->triggerType == XI_DeviceButtonPress && type == XI_DeviceButtonRelease &&
                !ButtonsDown(ev->device, 0))) {
        Release(ev->device, ev->time);
        return delivered;
    }
    if (!delivered || !QualifiesForSync(type)) return delivered;
    if (activated && g->spec.thisMode == GrabModeSync) g->replayable = True;
    if (ClientArmedSyncAll(g->spec.client)) {
        ArmSyncAll(g->spec.client, False);
        g->frozen |= ALL_DEVICES;
        g->replayable = True;
    } else if (g->syncNext) {
        g->syncNext = False;
        g->frozen |= DEVICE_BIT(ev->device);
        g->replayable = True;
    }
    if (g->replayable) g->replay = *ev;
    return delivered;
}

static void ResumeInput(void)
{
    if (draining) return;
    draining = 1;
    /* Process the oldest event whose device is unfrozen. Its delivery can
     * release or activate a grab, so reconsider earlier blocked devices. */
    for (;;) {
        PendingInput **link = &pending;
        while (*link && BrowserXIIsFrozen((*link)->input.device)) link = &(*link)->next;
        PendingInput *item = *link;
        if (!item) break;
        *link = item->next;
        if (!*link) pendingTail = link;
        ProcessInput(&item->input, None);
        free(item);
    }
    draining = 0;
    BrowserResumeGrabbedInput();
}

int BrowserXIHandleInput(const XiRawInput *ev)
{
    if (!ev || !KnownDevice(ev->device)) return 0;
    if (!BrowserXIIsFrozen(ev->device)) {
        int delivered = ProcessInput(ev, None);
        ResumeInput();
        return delivered;
    }
    PendingInput *item = malloc(sizeof(*item));
    if (!item) return 0;
    *item = (PendingInput){ .input = *ev };
    *pendingTail = item;
    pendingTail = &item->next;
    return 1;
}

int XAllowDeviceEvents(Display *d, XDevice *device, int mode, Time time)
{
    BROWSER_XI_REQUEST(d, NoSuchExtension);
    XID id = device ? device->device_id : 0;
    if (!BrowserXiRequireDevice(d, id, X_AllowDeviceEvents)) return Success;
    if (mode < AsyncThisDevice || mode > SyncAll)
        return BrowserXiError(d, BadValue, mode, X_AllowDeviceEvents);
    for (XID i = FIRST_DEVICE; i <= LAST_DEVICE; i++)
        if (active[i].spec.client == d && !BrowserRequestTimeIsValid(time, lastGrab[i])) return Success;
    for (int k = 0; k <= 1; k++) {
        Time last = k ? x11wasm_browserDisplay.keyboardGrabTime : x11wasm_browserDisplay.pointerGrabTime;
        if (CoreOwner(k) == d && !BrowserRequestTimeIsValid(time, last)) return Success;
    }
    ActiveGrab *g = &active[id];
    unsigned frozen = FrozenBy(d);
    unsigned bit = DEVICE_BIT(id);
    if (mode == AsyncThisDevice) {
        if (frozen & bit) Thaw(d, bit);
    } else if (mode == AsyncOtherDevices) {
        Thaw(d, frozen & ~bit);
    } else if (mode == SyncThisDevice) {
        if (g->spec.client == d && (frozen & bit)) {
            Thaw(d, bit);
            g->syncNext = True;
        }
    } else if (mode == ReplayThisDevice) {
        if (g->spec.client == d && (frozen & bit) && g->replayable) {
            XiRawInput replay = g->replay;
            Window from = g->spec.window;
            Release(id, BrowserRequestEffectiveTime(time));
            Thaw(d, bit);
            ProcessInput(&replay, from);
        }
    } else if (frozen == ALL_DEVICES) {
        Thaw(d, ALL_DEVICES);
        ArmSyncAll(d, mode == SyncAll);
    }
    ResumeInput();
    return Success;
}

void BrowserXICleanupGrabs(Display *client, XID device, Window window, Bool destroy)
{
    for (PassiveGrab **link = &passives; *link;) {
        PassiveGrab *p = *link;
        if ((client && p->spec.client == client && (!device || p->device == device)) ||
                (destroy && window && p->spec.window == window)) {
            *link = p->next;
            free(p);
        } else link = &p->next;
    }
    for (XID i = FIRST_DEVICE; i <= LAST_DEVICE; i++) {
        ActiveGrab *g = &active[i];
        if (!g->spec.client) continue;
        if ((client == g->spec.client && (!device || device == i)) ||
                (window && BrowserWindowInTree(g->spec.window, window)))
            Release(i, BrowserRequestEffectiveTime(CurrentTime));
    }
    ResumeInput();
}

void BrowserXIResetGrabs(void)
{
    FreePassiveList(passives);
    passives = NULL;
    memset(coreStep, 0, sizeof(coreStep));
    memset(lastGrab, 0, sizeof(lastGrab));
    memset(active, 0, sizeof(active));
    while (pending) {
        PendingInput *next = pending->next;
        free(pending);
        pending = next;
    }
    pendingTail = &pending;
}
