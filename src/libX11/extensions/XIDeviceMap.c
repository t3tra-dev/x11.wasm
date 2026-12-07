/* XI device mappings are server resources shared by all open connections. */
#include "XIDevice.h"

typedef struct {
    int initialized, width, modifierWidth;
    KeySym base[256][2];
    unsigned char explicitMap[256];
    KeySym (*extra)[256];
    KeyCode modifiers[X11_WASM_MODIFIER_COUNT * X11_WASM_MODIFIER_MAP_MAX_KEYPERMOD];
    unsigned char buttons[BrowserXIButtons];
    unsigned int nextSyntheticKeycode;
} DeviceMap;

static DeviceMap maps[BROWSER_XI_KEYBOARD + 1];

static DeviceMap *
Map(XID id)
{
    if (!BrowserXiIsKeyboard(id) && !BrowserXiIsPointer(id)) return NULL;
    DeviceMap *m = &maps[id];
    if (!m->initialized) {
        m->initialized = 1;
        m->width = 2;
        m->modifierWidth = 2;
        BrowserFillDefaultModifierMap(m->modifiers);
        m->nextSyntheticKeycode = X11_WASM_SYNTHETIC_KEYCODE_START;
        for (int i = 0; i < BrowserXIButtons; i++) m->buttons[i] = i + 1;
    }
    return m;
}

static DeviceMap *
RequireMap(Display *d, XDevice *dev, int minor, int keyboard)
{
    XID id = dev ? dev->device_id : None;
    if (!BrowserXiRequireDevice(d, id, minor)) return NULL;
    if (keyboard ? !BrowserXiIsKeyboard(id) : !BrowserXiIsPointer(id)) {
        BrowserXiError(d, BadMatch, id, minor);
        return NULL;
    }
    return Map(id);
}

void
BrowserXIResetDeviceMaps(void)
{
    for (size_t i = 0; i < sizeof(maps) / sizeof(maps[0]); i++) free(maps[i].extra);
    memset(maps, 0, sizeof(maps));
}

void
BrowserXISwitchDeviceMaps(XID oldCore, XID newCore)
{
    X11WasmDisplayState *s = &x11wasm_browserDisplay;
    DeviceMap *old = Map(oldCore), *next = Map(newCore);
    if (BrowserXiIsPointer(oldCore)) {
        memcpy(old->buttons, s->pointerMap, sizeof(old->buttons));
        memcpy(s->pointerMap, next->buttons, sizeof(next->buttons));
        return;
    }
    memcpy(old->base, s->keycodeMap, sizeof(old->base));
    memcpy(old->explicitMap, s->keycodeMapExplicit, sizeof(old->explicitMap));
    memcpy(old->modifiers, s->modifierMap, sizeof(old->modifiers));
    old->width = s->keysymsPerKeycode;
    old->extra = s->extraKeycodeLevels;
    old->modifierWidth = s->modifierMapMaxKeyPerMod;
    old->nextSyntheticKeycode = s->nextSyntheticKeycode;

    memcpy(s->keycodeMap, next->base, sizeof(next->base));
    memcpy(s->keycodeMapExplicit, next->explicitMap, sizeof(next->explicitMap));
    memcpy(s->modifierMap, next->modifiers, sizeof(next->modifiers));
    s->keysymsPerKeycode = next->width;
    s->extraKeycodeLevels = next->extra;
    next->extra = NULL;
    s->modifierMapMaxKeyPerMod = next->modifierWidth;
    s->nextSyntheticKeycode = next->nextSyntheticKeycode;
    s->keyboardMapSerial++;
    s->modifierMapSerial++;
}

static unsigned int
ModifierMask(XID id, unsigned int keycode)
{
    DeviceMap *m = Map(id);
    unsigned int mask = 0;
    if (!m || !BrowserXiIsKeyboard(id)) return 0;
    int core = id == BrowserXiCoreKeyboard;
    int width = core ? x11wasm_browserDisplay.modifierMapMaxKeyPerMod : m->modifierWidth;
    const KeyCode *keys = core ? x11wasm_browserDisplay.modifierMap : m->modifiers;
    for (int i = 0; i < X11_WASM_MODIFIER_COUNT; i++) {
        for (int j = 0; j < width; j++) {
            KeyCode key = keys[i * width + j];
            if (key && (keycode ? key == keycode : BrowserXIDeviceKeyDown(id, key))) {
                mask |= 1u << i;
                break;
            }
        }
    }
    return mask;
}

unsigned int
BrowserXIDeviceModifiers(XID id)
{
    return ModifierMask(id, 0);
}

unsigned int
BrowserXIDeviceKeyModifiers(XID id, unsigned int keycode)
{
    return keycode >= X11_WASM_MIN_KEYCODE && keycode <= X11_WASM_MAX_KEYCODE
            ? ModifierMask(id, keycode) : 0;
}

unsigned int
BrowserXIDeviceButton(XID id, unsigned int physical)
{
    DeviceMap *m = Map(id);
    return m && physical >= 1 && physical <= BrowserXIButtons ? m->buttons[physical - 1] : 0;
}

static int
KeyRange(int first, int count)
{
    return first >= X11_WASM_MIN_KEYCODE && first <= X11_WASM_MAX_KEYCODE &&
            count > 0 && count <= X11_WASM_MAX_KEYCODE - first + 1;
}

KeySym *
XGetDeviceKeyMapping(Display *d, XDevice *dev,
#if NeedWidePrototypes
        unsigned int first,
#else
        KeyCode first,
#endif
        int count, int *width)
{
    BROWSER_XI_REQUEST(d, NULL);
    DeviceMap *m = RequireMap(d, dev, X_GetDeviceKeyMapping, 1);
    if (width) *width = 0;
    if (!m) return NULL;
    if (!KeyRange(first, count)) {
        BrowserXiError(d, BadValue, first, X_GetDeviceKeyMapping);
        return NULL;
    }
    KeySym *keys = malloc((size_t)m->width * count * sizeof(*keys));
    if (!keys) {
        BrowserXiError(d, BadAlloc, dev->device_id, X_GetDeviceKeyMapping);
        return NULL;
    }
    for (int i = 0; i < count; i++) {
        for (int k = 0; k < m->width; k++)
            keys[i * m->width + k] = BrowserLookupDeviceKeySym(first + i, k,
                    m->width, m->base, m->explicitMap, m->extra);
    }
    if (width) *width = m->width;
    return keys;
}

int
XChangeDeviceKeyMapping(Display *d, XDevice *dev, int first, int width, KeySym *keys, int count)
{
    BROWSER_XI_REQUEST(d, NoSuchExtension);
    DeviceMap *m = RequireMap(d, dev, X_ChangeDeviceKeyMapping, 1);
    if (!m) return Success;
    if (!KeyRange(first, count) || width < 1 || width > 255 || !keys)
        return BrowserXiError(d, BadValue, first, X_ChangeDeviceKeyMapping);
    if (width > m->width) {
        KeySym (*extra)[256] = realloc(m->extra, (width - 2) * sizeof(*extra));
        if (!extra) return BrowserXiError(d, BadAlloc, dev->device_id, X_ChangeDeviceKeyMapping);
        memset(extra + (m->width - 2), 0, (width - m->width) * sizeof(*extra));
        m->extra = extra;
        m->width = width;
    }
    for (int i = 0; i < count; i++) {
        int code = first + i;
        m->explicitMap[code] = 1;
        for (int k = 0; k < m->width; k++) {
            KeySym sym = k < width ? keys[i * width + k] : NoSymbol;
            if (k < 2) m->base[code][k] = sym;
            else m->extra[k - 2][code] = sym;
        }
    }
    BrowserXIDeviceMappingNotify(dev->device_id, MappingKeyboard, first, count);
    return Success;
}

XModifierKeymap *
XGetDeviceModifierMapping(Display *d, XDevice *dev)
{
    BROWSER_XI_REQUEST(d, NULL);
    DeviceMap *m = RequireMap(d, dev, X_GetDeviceModifierMapping, 1);
    if (!m) return NULL;
    XModifierKeymap *out = XNewModifiermap(m->modifierWidth);
    if (out && m->modifierWidth)
        memcpy(out->modifiermap, m->modifiers, X11_WASM_MODIFIER_COUNT * m->modifierWidth * sizeof(KeyCode));
    return out;
}

int
XSetDeviceModifierMapping(Display *d, XDevice *dev, XModifierKeymap *map)
{
    BROWSER_XI_REQUEST(d, NoSuchExtension);
    DeviceMap *m = RequireMap(d, dev, X_SetDeviceModifierMapping, 1);
    if (!m) return MappingFailed;
    if (!map || map->max_keypermod < 0 || map->max_keypermod > 255 ||
            (map->max_keypermod && !map->modifiermap)) {
        BrowserXiError(d, BadValue, dev->device_id, X_SetDeviceModifierMapping);
        return MappingFailed;
    }
    int width = map->max_keypermod;
    unsigned int seen[256] = {0};
    char down[32] = {0};
    for (int i = 0; i < X11_WASM_MODIFIER_COUNT * width; i++) {
        KeyCode key = map->modifiermap[i];
        if (!key) continue;
        if (key < X11_WASM_MIN_KEYCODE || key > X11_WASM_MAX_KEYCODE) {
            BrowserXiError(d, BadValue, key, X_SetDeviceModifierMapping);
            return MappingFailed;
        }
        unsigned int group = 1u << (i / width);
        if (seen[key] && seen[key] != group) return MappingFailed;
        seen[key] = group;
    }
    for (unsigned int i = X11_WASM_MIN_KEYCODE; i <= 255; i++)
        if (BrowserXIDeviceKeyDown(dev->device_id, i)) down[i >> 3] |= 1u << (i & 7);
    if (BrowserModifierMappingIsBusy(map, m->modifierWidth, m->modifiers, down))
        return MappingBusy;
    m->modifierWidth = width;
    if (width) memcpy(m->modifiers, map->modifiermap, X11_WASM_MODIFIER_COUNT * width * sizeof(KeyCode));
    BrowserXIDeviceMappingNotify(dev->device_id, MappingModifier, 0, 0);
    return MappingSuccess;
}

int
XGetDeviceButtonMapping(Display *d, XDevice *dev, unsigned char *map, unsigned int count)
{
    BROWSER_XI_REQUEST(d, NoSuchExtension);
    DeviceMap *m = RequireMap(d, dev, X_GetDeviceButtonMapping, 0);
    if (!m) return 0;
    if (map) memcpy(map, m->buttons, count < BrowserXIButtons ? count : BrowserXIButtons);
    return BrowserXIButtons;
}

int
XSetDeviceButtonMapping(Display *d, XDevice *dev, unsigned char *map, int count)
{
    BROWSER_XI_REQUEST(d, NoSuchExtension);
    DeviceMap *m = RequireMap(d, dev, X_SetDeviceButtonMapping, 0);
    if (!m) return MappingSuccess;
    if (count != BrowserXIButtons || !map) {
        BrowserXiError(d, BadValue, count, X_SetDeviceButtonMapping);
        return MappingSuccess;
    }
    unsigned char seen[256] = {0};
    for (int i = 0; i < count; i++) {
        if (map[i] && seen[map[i]]) {
            BrowserXiError(d, BadValue, map[i], X_SetDeviceButtonMapping);
            return MappingSuccess;
        }
        seen[map[i]] = 1;
    }
    for (int i = 0; i < count; i++)
        if (map[i] != m->buttons[i] && BrowserXIDeviceButtonDown(dev->device_id, i + 1))
            return MappingBusy;
    memcpy(m->buttons, map, count);
    BrowserXIDeviceMappingNotify(dev->device_id, MappingPointer, 0, 0);
    return MappingSuccess;
}
