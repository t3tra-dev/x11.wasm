#include "WireInt.h"

static void CharInfo(X11WasmWire *w, unsigned char *reply, size_t off, const XCharStruct *c)
{
    PUT16(off, c->lbearing);
    PUT16(off + 2, c->rbearing);
    PUT16(off + 4, c->width);
    PUT16(off + 6, c->ascent);
    PUT16(off + 8, c->descent);
    PUT16(off + 10, c->attributes);
}

static void FontReply(X11WasmWire *w, const XFontStruct *f, const char *name, unsigned remaining)
{
    size_t len = name ? strlen(name) : 0;
    unsigned chars = 0;
    if (!name && f->per_char)
        chars =
            (f->max_byte1 - f->min_byte1 + 1) * (f->max_char_or_byte2 - f->min_char_or_byte2 + 1);
    unsigned char *reply = WireReply(w, 28 + 8u * f->n_properties + 12u * chars + len);
    if (!reply)
        return;
    reply[1] = len;
    CharInfo(w, reply, 8, &f->min_bounds);
    CharInfo(w, reply, 24, &f->max_bounds);
    PUT16(40, f->min_char_or_byte2);
    PUT16(42, f->max_char_or_byte2);
    PUT16(44, f->default_char);
    PUT16(46, f->n_properties);
    reply[48] = f->direction;
    reply[49] = f->min_byte1;
    reply[50] = f->max_byte1;
    reply[51] = f->all_chars_exist;
    PUT16(52, f->ascent);
    PUT16(54, f->descent);
    PUT32(56, name ? remaining : chars);
    size_t off = 60;
    for (int i = 0; i < f->n_properties; i++, off += 8) {
        PUT32(off, f->properties[i].name);
        PUT32(off + 4, f->properties[i].card32);
    }
    for (unsigned i = 0; i < chars; i++, off += 12)
        CharInfo(w, reply, off, &f->per_char[i]);
    if (len)
        memcpy(reply + off, name, len);
}

static void StringsReply(X11WasmWire *w, char **strings, int count)
{
    size_t len = 0;
    for (int i = 0; i < count; i++) {
        size_t bytes = strlen(strings[i]);
        if (bytes > 255 || len > SIZE_MAX - 256) {
            WireError(w, BadImplementation, 0);
            return;
        }
        len += 1 + bytes;
    }
    unsigned char *reply = WireReply(w, len);
    if (!reply)
        return;
    PUT16(8, count);
    for (size_t off = 32, i = 0; i < (unsigned)count; i++) {
        size_t bytes = strlen(strings[i]);
        reply[off++] = bytes;
        memcpy(reply + off, strings[i], bytes);
        off += bytes;
    }
}

void WireFonts(X11WasmWire *w, const unsigned char *p, size_t n)
{
    Display *d = w->display;
    switch (p[0]) {
    case X_OpenFont: {
        if (!WireTail(w, n, 12, U16(8), 1) || !WireNewID(w, U32(4)))
            return;
        char *name = WireString(p + 12, U16(8));
        if (!XLoadFont(d, name) && !w->requestError)
            WireError(w, BadName, 0);
        free(name);
        return;
    }
    case X_CloseFont:
        XUnloadFont(d, U32(4));
        return;
    case X_QueryFont:
    case X_QueryTextExtents: {
        XID id = U32(4);
        X11WasmResource *r = BrowserFindServerResource(id);
        if (!r || r->type != X11_WASM_RESOURCE_FONT) {
            X11WasmTrackedGC *g = BrowserTrackedGCForGContext(id);
            if (!g) {
                WireError(w, BadFont, id);
                return;
            }
            id = (uintptr_t)g->gc;
        }
        if (p[0] == X_QueryFont) {
            XFontStruct *f = XQueryFont(d, id);
            if (f) {
                FontReply(w, f, NULL, 0);
                XFreeFontInfo(NULL, f, 1);
            }
        } else {
            int count = (n - 8) / 2;
            if (p[1] > 1 || p[1] > count) {
                WireError(w, BadLength, 0);
                return;
            }
            int direction, ascent, descent;
            XCharStruct overall = {0};
            XQueryTextExtents16(d, id, (const XChar2b *)(p + 8), count - p[1], &direction, &ascent,
                                &descent, &overall);
            unsigned char *reply = WireReply(w, 0);
            if (!reply)
                return;
            reply[1] = direction;
            PUT16(8, ascent);
            PUT16(10, descent);
            PUT16(12, overall.ascent);
            PUT16(14, overall.descent);
            PUT32(16, overall.width);
            PUT32(20, overall.lbearing);
            PUT32(24, overall.rbearing);
        }
        return;
    }
    case X_ListFonts:
    case X_ListFontsWithInfo: {
        if (!WireTail(w, n, 8, U16(6), 1))
            return;
        char *pattern = WireString(p + 8, U16(6));
        int count = 0;
        if (p[0] == X_ListFonts) {
            char **names = XListFonts(d, pattern, U16(4), &count);
            StringsReply(w, names, count);
            if (names)
                XFreeFontNames(names);
        } else {
            XFontStruct *info = NULL;
            char **names = XListFontsWithInfo(d, pattern, U16(4), &count, &info);
            for (int i = 0; i < count; i++)
                FontReply(w, info + i, names[i], count - i - 1);
            (void)WireReply(w, 28);
            XFreeFontInfo(names, info, count);
        }
        free(pattern);
        return;
    }
    case X_SetFontPath: {
        unsigned count = U16(4);
        if (count > n - 8) {
            WireError(w, BadLength, 0);
            return;
        }
        char **paths = ckalloc(sizeof(*paths) * count);
        size_t off = 8;
        unsigned i = 0;
        for (; i < count; i++) {
            if (off >= n || p[off] > n - off - 1)
                break;
            unsigned len = p[off++];
            paths[i] = WireString(p + off, len);
            off += len;
        }
        if (i != count || n - off > 3)
            WireError(w, BadLength, 0);
        else
            XSetFontPath(d, paths, count);
        while (i)
            free(paths[--i]);
        free(paths);
        return;
    }
    case X_GetFontPath: {
        int count = 0;
        char **paths = XGetFontPath(d, &count);
        StringsReply(w, paths, count);
        if (paths)
            XFreeFontPath(paths);
        return;
    }
    }
}
