#include "WireInt.h"

static void StatusReply(X11WasmWire *w, int status)
{
    unsigned char *reply = WireReply(w, 0);
    if (reply)
        reply[1] = status;
}

static void QueryExtension(X11WasmWire *w, const unsigned char *name, size_t size)
{
    unsigned char *reply = WireReply(w, 0);
    if (!reply)
        return;
    for (size_t i = 0; i < x11wasm_browserExtensionCount; ++i) {
        const X11WasmExtensionInfo *ext = &x11wasm_browserExtensions[i];
        if (ext->wire && strlen(ext->name) == size && !memcmp(name, ext->name, size)) {
            reply[8] = True;
            reply[9] = ext->majorOpcode;
            reply[10] = ext->firstEvent;
            reply[11] = ext->firstError;
            return;
        }
    }
}

static void ListExtensions(X11WasmWire *w)
{
    size_t bytes = 0;
    unsigned int count = 0;
    for (size_t i = 0; i < x11wasm_browserExtensionCount; ++i) {
        const X11WasmExtensionInfo *ext = &x11wasm_browserExtensions[i];
        if (ext->wire) {
            bytes += 1 + strlen(ext->name);
            ++count;
        }
    }
    unsigned char *reply = WireReply(w, bytes);
    if (!reply)
        return;
    reply[1] = count;
    unsigned char *name = reply + 32;
    for (size_t i = 0; i < x11wasm_browserExtensionCount; ++i) {
        const X11WasmExtensionInfo *ext = &x11wasm_browserExtensions[i];
        if (ext->wire) {
            size_t len = strlen(ext->name);
            *name++ = len;
            memcpy(name, ext->name, len);
            name += len;
        }
    }
}

void WireControl(X11WasmWire *w, const unsigned char *p, size_t n)
{
    Display *d = w->display;
    unsigned char *reply;
    switch (p[0]) {
    case X_GrabPointer:
        StatusReply(w,
                    XGrabPointer(d, U32(4), p[1], U16(8), p[10], p[11], U32(12), U32(16), U32(20)));
        return;
    case X_UngrabPointer:
        XUngrabPointer(d, U32(4));
        return;
    case X_GrabButton:
        XGrabButton(d, p[20], U16(22), U32(4), p[1], U16(8), p[10], p[11], U32(12), U32(16));
        return;
    case X_UngrabButton:
        XUngrabButton(d, p[1], U16(8), U32(4));
        return;
    case X_ChangeActivePointerGrab:
        XChangeActivePointerGrab(d, U16(12), U32(4), U32(8));
        return;
    case X_GrabKeyboard:
        StatusReply(w, XGrabKeyboard(d, U32(4), p[1], p[12], p[13], U32(8)));
        return;
    case X_UngrabKeyboard:
        XUngrabKeyboard(d, U32(4));
        return;
    case X_GrabKey:
        XGrabKey(d, p[10], U16(8), U32(4), p[1], p[11], p[12]);
        return;
    case X_UngrabKey:
        XUngrabKey(d, p[1], U16(8), U32(4));
        return;
    case X_AllowEvents:
        XAllowEvents(d, p[1], U32(4));
        return;
    case X_GrabServer:
        if (x11wasm_browserDisplay.serverGrabClient != d)
            XGrabServer(d);
        return;
    case X_UngrabServer:
        XUngrabServer(d);
        return;
    case X_QueryPointer: {
        Window root = 0, child = 0;
        int rx = 0, ry = 0, x = 0, y = 0;
        unsigned mask = 0;
        Bool same = XQueryPointer(d, U32(4), &root, &child, &rx, &ry, &x, &y, &mask);
        if (!(reply = WireReply(w, 0)))
            return;
        reply[1] = same;
        PUT32(8, root);
        PUT32(12, child);
        PUT16(16, rx);
        PUT16(18, ry);
        PUT16(20, x);
        PUT16(22, y);
        PUT16(24, mask);
        return;
    }
    case X_GetMotionEvents: {
        int count = 0;
        XTimeCoord *events = XGetMotionEvents(d, U32(4), U32(8), U32(12), &count);
        if ((reply = WireReply(w, (size_t)count * 8))) {
            PUT32(8, count);
            for (int i = 0; i < count; i++) {
                PUT32(32 + 8 * i, events[i].time);
                PUT16(36 + 8 * i, events[i].x);
                PUT16(38 + 8 * i, events[i].y);
            }
        }
        XFree(events);
        return;
    }
    case X_TranslateCoords: {
        int x = 0, y = 0;
        Window child = 0;
        Bool same = XTranslateCoordinates(d, U32(4), U32(8), I16(12), I16(14), &x, &y, &child);
        if ((reply = WireReply(w, 0))) {
            reply[1] = same;
            PUT32(8, child);
            PUT16(12, x);
            PUT16(14, y);
        }
        return;
    }
    case X_WarpPointer:
        XWarpPointer(d, U32(4), U32(8), I16(12), I16(14), U16(16), U16(18), I16(20), I16(22));
        return;
    case X_SetInputFocus:
        XSetInputFocus(d, U32(4), p[1], U32(8));
        return;
    case X_GetInputFocus: {
        Window focus;
        int revert;
        XGetInputFocus(d, &focus, &revert);
        if ((reply = WireReply(w, 0))) {
            reply[1] = revert;
            PUT32(8, focus);
        }
        return;
    }
    case X_QueryKeymap: {
        char keys[32];
        XQueryKeymap(d, keys);
        if ((reply = WireReply(w, 8)))
            memcpy(reply + 8, keys, 32);
        return;
    }
    case X_QueryExtension:
        if (WireTail(w, n, 8, U16(4), 1))
            QueryExtension(w, p + 8, U16(4));
        return;
    case X_ListExtensions:
        ListExtensions(w);
        return;
    case X_ChangeKeyboardMapping: {
        size_t count = (size_t)p[1] * p[5];
        if (!WireTail(w, n, 8, count, 4))
            return;
        KeySym *keys = ckalloc(count * sizeof(*keys));
        for (size_t i = 0; i < count; i++)
            keys[i] = U32(8 + 4 * i);
        XChangeKeyboardMapping(d, p[4], p[5], keys, p[1]);
        free(keys);
        return;
    }
    case X_GetKeyboardMapping: {
        int width = 0;
        KeySym *keys = XGetKeyboardMapping(d, p[4], p[5], &width);
        size_t count = (size_t)p[5] * width;
        if ((reply = WireReply(w, count * 4))) {
            reply[1] = width;
            for (size_t i = 0; keys && i < count; i++)
                PUT32(32 + 4 * i, keys[i]);
        }
        XFree(keys);
        return;
    }
    case X_ChangeKeyboardControl: {
        unsigned mask = U32(4);
        if (mask > 255) {
            WireError(w, BadValue, mask);
            return;
        }
        if (!WireTail(w, n, 8, __builtin_popcount(mask), 4))
            return;
        int values[8] = {0};
        size_t off = 8;
        for (int i = 0; i < 8; i++)
            if (mask & (1u << i)) {
                values[i] = U32(off);
                off += 4;
            }
        XKeyboardControl c = {values[0], values[1], values[2], values[3],
                              values[4], values[5], values[6], values[7]};
        XChangeKeyboardControl(d, mask, &c);
        return;
    }
    case X_GetKeyboardControl: {
        XKeyboardState s = {0};
        XGetKeyboardControl(d, &s);
        if (!(reply = WireReply(w, 20)))
            return;
        reply[1] = s.global_auto_repeat;
        PUT32(8, s.led_mask);
        reply[12] = s.key_click_percent;
        reply[13] = s.bell_percent;
        PUT16(14, s.bell_pitch);
        PUT16(16, s.bell_duration);
        memcpy(reply + 20, s.auto_repeats, 32);
        return;
    }
    case X_Bell:
        XBell(d, (int8_t)p[1]);
        return;
    case X_ChangePointerControl:
        XChangePointerControl(d, p[10], p[11], I16(4), I16(6), I16(8));
        return;
    case X_GetPointerControl: {
        int a = 0, b = 0, c = 0;
        XGetPointerControl(d, &a, &b, &c);
        if ((reply = WireReply(w, 0))) {
            PUT16(8, a);
            PUT16(10, b);
            PUT16(12, c);
        }
        return;
    }
    case X_SetScreenSaver:
        XSetScreenSaver(d, I16(4), I16(6), p[8], p[9]);
        return;
    case X_GetScreenSaver: {
        int a, b, c, e;
        XGetScreenSaver(d, &a, &b, &c, &e);
        if ((reply = WireReply(w, 0))) {
            PUT16(8, a);
            PUT16(10, b);
            reply[12] = c;
            reply[13] = e;
        }
        return;
    }
    case X_ChangeHosts: {
        if (!WireTail(w, n, 8, U16(6), 1))
            return;
        XHostAddress host = {p[4], U16(6), (char *)p + 8};
        if (p[1] == HostInsert)
            XAddHost(d, &host);
        else if (p[1] == HostDelete)
            XRemoveHost(d, &host);
        else
            WireError(w, BadValue, p[1]);
        return;
    }
    case X_ListHosts: {
        int count = 0;
        Bool enabled = False;
        XHostAddress *hosts = XListHosts(d, &count, &enabled);
        size_t len = 0;
        for (int i = 0; i < count; i++)
            len += 4 + ((hosts[i].length + 3u) & ~3u);
        if ((reply = WireReply(w, len))) {
            reply[1] = enabled;
            PUT16(8, count);
            size_t off = 32;
            for (int i = 0; i < count; i++) {
                reply[off] = hosts[i].family;
                PUT16(off + 2, hosts[i].length);
                memcpy(reply + off + 4, hosts[i].address, hosts[i].length);
                off += 4 + ((hosts[i].length + 3u) & ~3u);
            }
        }
        XFree(hosts);
        return;
    }
    case X_SetAccessControl:
        XSetAccessControl(d, p[1]);
        return;
    case X_SetCloseDownMode:
        XSetCloseDownMode(d, p[1]);
        return;
    case X_KillClient:
        XKillClient(d, U32(4));
        return;
    case X_RotateProperties: {
        unsigned count = U16(8);
        if (!WireTail(w, n, 12, count, 4))
            return;
        Atom *atoms = ckalloc(count * sizeof(*atoms));
        for (unsigned i = 0; i < count; i++)
            atoms[i] = U32(12 + 4 * i);
        XRotateWindowProperties(d, U32(4), atoms, count, I16(10));
        free(atoms);
        return;
    }
    case X_ForceScreenSaver:
        XForceScreenSaver(d, p[1]);
        return;
    case X_SetPointerMapping:
        if (WireTail(w, n, 4, p[1], 1))
            StatusReply(w, XSetPointerMapping(d, p + 4, p[1]));
        return;
    case X_GetPointerMapping: {
        unsigned char map[256];
        int count = XGetPointerMapping(d, map, sizeof(map));
        if ((reply = WireReply(w, count))) {
            reply[1] = count;
            memcpy(reply + 32, map, count);
        }
        return;
    }
    case X_SetModifierMapping: {
        if (!WireTail(w, n, 4, (size_t)p[1] * 8, 1))
            return;
        size_t count = (size_t)p[1] * 8;
        XModifierKeymap *map = XNewModifiermap(p[1]);
        if (!map) {
            WireError(w, BadAlloc, 0);
            return;
        }
        for (size_t i = 0; i < count; i++)
            map->modifiermap[i] = p[4 + i];
        StatusReply(w, XSetModifierMapping(d, map));
        XFreeModifiermap(map);
        return;
    }
    case X_GetModifierMapping: {
        XModifierKeymap *m = XGetModifierMapping(d);
        if (!m) {
            WireError(w, BadAlloc, 0);
            return;
        }
        size_t len = (size_t)m->max_keypermod * 8;
        if ((reply = WireReply(w, len))) {
            reply[1] = m->max_keypermod;
            for (size_t i = 0; i < len; i++)
                reply[32 + i] = m->modifiermap[i];
        }
        XFreeModifiermap(m);
        return;
    }
    case X_NoOperation:
        return;
    default:
        WireError(w, BadRequest, 0);
    }
}
