#include "WireInt.h"
#include "extensions/XiInt.h"

/* Core request envelopes from X11 protocol version 11.0. Positive sizes
 * are fixed, negative sizes have a checked variable-length tail. */
static const short requestBytes[128] = {
    [X_CreateWindow] = -32,
    [X_ChangeWindowAttributes] = -12,
    [X_GetWindowAttributes] = 8,
    [X_DestroyWindow] = 8,
    [X_DestroySubwindows] = 8,
    [X_ChangeSaveSet] = 8,
    [X_ReparentWindow] = 16,
    [X_MapWindow] = 8,
    [X_MapSubwindows] = 8,
    [X_UnmapWindow] = 8,
    [X_UnmapSubwindows] = 8,
    [X_ConfigureWindow] = -12,
    [X_CirculateWindow] = 8,
    [X_GetGeometry] = 8,
    [X_QueryTree] = 8,
    [X_InternAtom] = -8,
    [X_GetAtomName] = 8,
    [X_ChangeProperty] = -24,
    [X_DeleteProperty] = 12,
    [X_GetProperty] = 24,
    [X_ListProperties] = 8,
    [X_SetSelectionOwner] = 16,
    [X_GetSelectionOwner] = 8,
    [X_ConvertSelection] = 24,
    [X_SendEvent] = 44,
    [X_GrabPointer] = 24,
    [X_UngrabPointer] = 8,
    [X_GrabButton] = 24,
    [X_UngrabButton] = 12,
    [X_ChangeActivePointerGrab] = 16,
    [X_GrabKeyboard] = 16,
    [X_UngrabKeyboard] = 8,
    [X_GrabKey] = 16,
    [X_UngrabKey] = 12,
    [X_AllowEvents] = 8,
    [X_GrabServer] = 4,
    [X_UngrabServer] = 4,
    [X_QueryPointer] = 8,
    [X_GetMotionEvents] = 16,
    [X_TranslateCoords] = 16,
    [X_WarpPointer] = 24,
    [X_SetInputFocus] = 12,
    [X_GetInputFocus] = 4,
    [X_QueryKeymap] = 4,
    [X_OpenFont] = -12,
    [X_CloseFont] = 8,
    [X_QueryFont] = 8,
    [X_QueryTextExtents] = -8,
    [X_ListFonts] = -8,
    [X_ListFontsWithInfo] = -8,
    [X_SetFontPath] = -8,
    [X_GetFontPath] = 4,
    [X_CreatePixmap] = 16,
    [X_FreePixmap] = 8,
    [X_CreateGC] = -16,
    [X_ChangeGC] = -12,
    [X_CopyGC] = 16,
    [X_SetDashes] = -12,
    [X_SetClipRectangles] = -12,
    [X_FreeGC] = 8,
    [X_ClearArea] = 16,
    [X_CopyArea] = 28,
    [X_CopyPlane] = 32,
    [X_PolyPoint] = -12,
    [X_PolyLine] = -12,
    [X_PolySegment] = -12,
    [X_PolyRectangle] = -12,
    [X_PolyArc] = -12,
    [X_FillPoly] = -16,
    [X_PolyFillRectangle] = -12,
    [X_PolyFillArc] = -12,
    [X_PutImage] = -24,
    [X_GetImage] = 20,
    [X_PolyText8] = -16,
    [X_PolyText16] = -16,
    [X_ImageText8] = -16,
    [X_ImageText16] = -16,
    [X_CreateColormap] = 16,
    [X_FreeColormap] = 8,
    [X_CopyColormapAndFree] = 12,
    [X_InstallColormap] = 8,
    [X_UninstallColormap] = 8,
    [X_ListInstalledColormaps] = 8,
    [X_AllocColor] = 16,
    [X_AllocNamedColor] = -12,
    [X_AllocColorCells] = 12,
    [X_AllocColorPlanes] = 16,
    [X_FreeColors] = -12,
    [X_StoreColors] = -8,
    [X_StoreNamedColor] = -16,
    [X_QueryColors] = -8,
    [X_LookupColor] = -12,
    [X_CreateCursor] = 32,
    [X_CreateGlyphCursor] = 32,
    [X_FreeCursor] = 8,
    [X_RecolorCursor] = 20,
    [X_QueryBestSize] = 12,
    [X_QueryExtension] = -8,
    [X_ListExtensions] = 4,
    [X_ChangeKeyboardMapping] = -8,
    [X_GetKeyboardMapping] = 8,
    [X_ChangeKeyboardControl] = -8,
    [X_GetKeyboardControl] = 4,
    [X_Bell] = 4,
    [X_ChangePointerControl] = 12,
    [X_GetPointerControl] = 4,
    [X_SetScreenSaver] = 12,
    [X_GetScreenSaver] = 4,
    [X_ChangeHosts] = -8,
    [X_ListHosts] = 4,
    [X_SetAccessControl] = 4,
    [X_SetCloseDownMode] = 4,
    [X_KillClient] = 8,
    [X_RotateProperties] = -12,
    [X_ForceScreenSaver] = 4,
    [X_SetPointerMapping] = -4,
    [X_GetPointerMapping] = 4,
    [X_SetModifierMapping] = -4,
    [X_GetModifierMapping] = 4,
    [X_NoOperation] = -4,
};

int WireTail(X11WasmWire *w, size_t total, size_t header, size_t count, size_t unit)
{
    if (total < header || count > (total - header) / unit ||
        ((count * unit + 3) & ~(size_t)3) != total - header) {
        WireError(w, BadLength, 0);
        return 0;
    }
    return 1;
}

int WireValues(X11WasmWire *w, const unsigned char *p, size_t n, size_t header, uint32_t mask,
               unsigned count, uint32_t *values)
{
    uint32_t allowed = (1u << count) - 1;
    if (mask & ~allowed) {
        WireError(w, BadValue, mask);
        return 0;
    }
    if (!WireTail(w, n, header, __builtin_popcount(mask), 4))
        return 0;
    for (unsigned i = 0; i < count; i++) {
        if (mask & (1u << i)) {
            values[i] = WireU32(w, p + header);
            header += 4;
        } else
            values[i] = 0;
    }
    return 1;
}

char *WireString(const unsigned char *p, size_t length)
{
    char *s = ckalloc(length + 1);
    memcpy(s, p, length);
    s[length] = 0;
    return s;
}

void WireIDs(X11WasmWire *w, const unsigned long *ids, unsigned count, unsigned offset)
{
    unsigned char *reply = WireReply(w, (size_t)count * 4);
    if (!reply)
        return;
    WirePut16(w, reply + offset, count);
    for (unsigned i = 0; i < count; i++)
        WirePut32(w, reply + 32 + 4 * i, ids[i]);
}

static void WindowRequest(X11WasmWire *w, const unsigned char *p, size_t n)
{
    Display *d = w->display;
    Window id = U32(4);
    unsigned char *reply;
    uint32_t v[15];
    switch (p[0]) {
    case X_CreateWindow:
    case X_ChangeWindowAttributes: {
        int create = p[0] == X_CreateWindow;
        unsigned offset = create ? 28 : 8;
        uint32_t mask = U32(offset);
        if (!WireValues(w, p, n, offset + 4, mask, 15, v))
            return;
        XSetWindowAttributes a = {0};
        a.background_pixmap = v[0];
        a.background_pixel = v[1];
        a.border_pixmap = v[2];
        a.border_pixel = v[3];
        a.bit_gravity = v[4];
        a.win_gravity = v[5];
        a.backing_store = v[6];
        a.backing_planes = v[7];
        a.backing_pixel = v[8];
        a.override_redirect = v[9];
        a.save_under = v[10];
        a.event_mask = v[11];
        a.do_not_propagate_mask = v[12];
        a.colormap = v[13];
        a.cursor = v[14];
        if (!create)
            XChangeWindowAttributes(d, id, mask, &a);
        else {
            X11WasmResource *parent = BrowserWindowResourceOrError(&d, U32(8), X_CreateWindow);
            if (!parent) return;
            Visual *visual = BrowserFindVisual(ScreenOfDisplay(d, parent->screen), U32(24), NULL);
            if (U32(24) && !visual) {
                WireError(w, BadMatch, U32(24));
                return;
            }
            if (!WireNewID(w, id))
                return;
            XCreateWindow(d, U32(8), I16(12), I16(14), U16(16), U16(18), U16(20), p[1], U16(22),
                          U32(24) ? visual : CopyFromParent, mask, &a);
        }
        return;
    }
    case X_GetWindowAttributes: {
        XWindowAttributes a;
        if (!XGetWindowAttributes(d, id, &a))
            return;
        if (!(reply = WireReply(w, 12)))
            return;
        reply[1] = a.backing_store;
        PUT32(8, a.visual ? a.visual->visualid : 0);
        PUT16(12, a.c_class);
        reply[14] = a.bit_gravity;
        reply[15] = a.win_gravity;
        PUT32(16, a.backing_planes);
        PUT32(20, a.backing_pixel);
        reply[24] = a.save_under;
        reply[25] = a.map_installed;
        reply[26] = a.map_state;
        reply[27] = a.override_redirect;
        PUT32(28, a.colormap);
        PUT32(32, a.all_event_masks);
        PUT32(36, a.your_event_mask);
        PUT16(40, a.do_not_propagate_mask);
        return;
    }
    case X_DestroyWindow:
        XDestroyWindow(d, id);
        return;
    case X_DestroySubwindows:
        XDestroySubwindows(d, id);
        return;
    case X_ChangeSaveSet:
        XChangeSaveSet(d, id, p[1]);
        return;
    case X_ReparentWindow:
        XReparentWindow(d, id, U32(8), I16(12), I16(14));
        return;
    case X_MapWindow:
        XMapWindow(d, id);
        return;
    case X_MapSubwindows:
        XMapSubwindows(d, id);
        return;
    case X_UnmapWindow:
        XUnmapWindow(d, id);
        return;
    case X_UnmapSubwindows:
        XUnmapSubwindows(d, id);
        return;
    case X_ConfigureWindow: {
        unsigned mask = U16(8);
        if (!WireValues(w, p, n, 12, mask, 7, v))
            return;
        XWindowChanges a = {.x = (int16_t)v[0],
                            .y = (int16_t)v[1],
                            .width = v[2],
                            .height = v[3],
                            .border_width = v[4],
                            .sibling = v[5],
                            .stack_mode = v[6]};
        XConfigureWindow(d, id, mask, &a);
        return;
    }
    case X_CirculateWindow:
        XCirculateSubwindows(d, id, p[1]);
        return;
    case X_GetGeometry: {
        Window root;
        int x, y;
        unsigned width, height, border, depth;
        if (!XGetGeometry(d, id, &root, &x, &y, &width, &height, &border, &depth))
            return;
        if (!(reply = WireReply(w, 0)))
            return;
        reply[1] = depth;
        PUT32(8, root);
        PUT16(12, x);
        PUT16(14, y);
        PUT16(16, width);
        PUT16(18, height);
        PUT16(20, border);
        return;
    }
    case X_QueryTree: {
        Window root, parent, *kids = NULL;
        unsigned count = 0;
        if (!XQueryTree(d, id, &root, &parent, &kids, &count))
            return;
        reply = WireReply(w, (size_t)count * 4);
        if (reply) {
            PUT32(8, root);
            PUT32(12, parent);
            PUT16(16, count);
            for (unsigned i = 0; i < count; i++)
                PUT32(32 + 4 * i, kids[i]);
        }
        XFree(kids);
        return;
    }
    }
}

static void PropertyRequest(X11WasmWire *w, const unsigned char *p, size_t n)
{
    Display *d = w->display;
    unsigned char *reply;
    switch (p[0]) {
    case X_InternAtom: {
        if (!WireTail(w, n, 8, U16(4), 1))
            return;
        char *name = WireString(p + 8, U16(4));
        Atom atom = BrowserInternAtomBytes(d, name, U16(4), p[1]);
        free(name);
        if ((reply = WireReply(w, 0)))
            PUT32(8, atom);
        return;
    }
    case X_GetAtomName: {
        size_t len;
        const char *name = BrowserAtomNameBytes(d, U32(4), &len);
        if (!name)
            return;
        if ((reply = WireReply(w, len))) {
            PUT16(8, len);
            memcpy(reply + 32, name, len);
        }
        return;
    }
    case X_ChangeProperty: {
        int format = p[16];
        if (format != 8 && format != 16 && format != 32) {
            WireError(w, BadValue, format);
            return;
        }
        size_t count = U32(20);
        if (!WireTail(w, n, 24, count, format / 8))
            return;
        const void *values = p + 24;
        void *copy = NULL;
        if (format == 16) {
            uint16_t *a = copy = ckalloc(count * sizeof(*a));
            for (size_t i = 0; i < count; i++)
                a[i] = U16(24 + 2 * i);
            values = copy;
        } else if (format == 32) {
            unsigned long *a = copy = ckalloc(count * sizeof(*a));
            for (size_t i = 0; i < count; i++)
                a[i] = U32(24 + 4 * i);
            values = copy;
        }
        XChangeProperty(d, U32(4), U32(8), U32(12), format, p[1], values, count);
        free(copy);
        return;
    }
    case X_DeleteProperty:
        XDeleteProperty(d, U32(4), U32(8));
        return;
    case X_GetProperty: {
        unsigned long count = 0, remaining = 0;
        Atom type = None;
        int format = 0;
        unsigned char *data = NULL;
        /* Xlib takes signed longs, but the two protocol fields are CARD32.
         * A larger limit still requests all representable property data. */
        long offset = U32(16) > LONG_MAX ? LONG_MAX : (long)U32(16);
        long limit = U32(20) > LONG_MAX ? LONG_MAX : (long)U32(20);
        if (XGetWindowProperty(d, U32(4), U32(8), offset, limit, p[1], U32(12), &type, &format,
                               &count, &remaining, &data) != Success)
            return;
        reply = WireReply(w, count * (format / 8));
        if (reply) {
            reply[1] = format;
            PUT32(8, type);
            PUT32(12, remaining);
            PUT32(16, count);
            if (format == 8 && count)
                memcpy(reply + 32, data, count);
            else if (format == 16)
                for (size_t i = 0; i < count; i++)
                    PUT16(32 + 2 * i, ((uint16_t *)data)[i]);
            else if (format == 32)
                for (size_t i = 0; i < count; i++)
                    PUT32(32 + 4 * i, ((unsigned long *)data)[i]);
        }
        XFree(data);
        return;
    }
    case X_ListProperties: {
        int count = 0;
        Atom *atoms = XListProperties(d, U32(4), &count);
        WireIDs(w, atoms, count, 8);
        XFree(atoms);
        return;
    }
    case X_SetSelectionOwner:
        XSetSelectionOwner(d, U32(8), U32(4), U32(12));
        return;
    case X_GetSelectionOwner: {
        Window owner = XGetSelectionOwner(d, U32(4));
        if ((reply = WireReply(w, 0)))
            PUT32(8, owner);
        return;
    }
    case X_ConvertSelection:
        XConvertSelection(d, U32(8), U32(12), U32(16), U32(4), U32(20));
        return;
    case X_SendEvent: {
        XEvent e;
        if (!WireEvent(w, (unsigned char *)p + 12, &e, 0)) {
            WireError(w, BadValue, p[12]);
            return;
        }
        XSendEvent(d, U32(4), p[1], U32(8), &e);
        return;
    }
    }
}

void WireDispatch(X11WasmWire *w, const unsigned char *p, size_t n)
{
    if (p[0] == BROWSER_XI_OPCODE) {
        WireXI(w, p, n);
        return;
    }
    if (p[0] == X11_WASM_BIG_REQUESTS_MAJOR_OPCODE) {
        if (p[1] != 0) {
            WireError(w, BadRequest, 0);
        } else if (n != 4) {
            WireError(w, BadLength, 0);
        } else {
            unsigned char *reply = WireReply(w, 0);
            if (reply) {
                w->bigRequests = 1;
                WirePut32(w, reply + 8, X11_WASM_EXTENDED_MAX_REQUEST_SIZE);
            }
        }
        return;
    }
    if (p[0] == X11_WASM_SHAPE_MAJOR_OPCODE) {
        WireShape(w, p, n);
        return;
    }
    if (p[0] == X11_WASM_XTEST_MAJOR_OPCODE) {
        WireXTest(w, p, n);
        return;
    }
    int bytes = p[0] < 128 ? requestBytes[p[0]] : 0;
    if (!bytes) {
        WireError(w, BadRequest, 0);
        return;
    }
    if (bytes > 0 ? n != (size_t)bytes : n < (size_t)-bytes) {
        WireError(w, BadLength, 0);
        return;
    }
    if (p[0] <= X_QueryTree)
        WindowRequest(w, p, n);
    else if (p[0] <= X_SendEvent)
        PropertyRequest(w, p, n);
    else if (p[0] <= X_QueryKeymap || p[0] >= X_QueryExtension)
        WireControl(w, p, n);
    else
        WireGraphics(w, p, n);
}
