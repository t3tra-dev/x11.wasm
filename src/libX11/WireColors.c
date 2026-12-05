#include "WireInt.h"

static XColor Color(X11WasmWire *w, const unsigned char *p)
{
    XColor c = {0};
    c.red = U16(0);
    c.green = U16(2);
    c.blue = U16(4);
    return c;
}

static void PutColor(X11WasmWire *w, unsigned char *reply, const XColor *c)
{
    PUT16(0, c->red);
    PUT16(2, c->green);
    PUT16(4, c->blue);
}

static void AllocateCells(X11WasmWire *w, const unsigned char *p)
{
    const int individualMasks = p[0] == X_AllocColorCells;
    const unsigned nPixels = U16(8);
    const unsigned nMasks = individualMasks ? U16(10) : 0;
    const unsigned count = nPixels + nMasks;
    unsigned long *values = calloc(count ? count : 1, sizeof(*values));
    unsigned long red = 0, green = 0, blue = 0;
    if (!values) {
        WireError(w, BadAlloc, 0);
        return;
    }

    Status allocated;
    if (individualMasks) {
        allocated = XAllocColorCells(w->display, U32(4), p[1],
                values + nPixels, nMasks, values, nPixels);
    } else {
        allocated = XAllocColorPlanes(w->display, U32(4), p[1], values, nPixels,
                U16(10), U16(12), U16(14), &red, &green, &blue);
    }
    if (!allocated) {
        WireError(w, BadAlloc, 0);
    } else {
        unsigned char *reply = WireReply(w, 4 * count);
        if (reply) {
            PUT16(8, nPixels);
            if (individualMasks) {
                PUT16(10, nMasks);
            } else {
                PUT32(12, red);
                PUT32(16, green);
                PUT32(20, blue);
            }
            for (unsigned i = 0; i < count; i++)
                PUT32(32 + 4 * i, values[i]);
        }
    }
    free(values);
}

void WireColors(X11WasmWire *w, const unsigned char *p, size_t n)
{
    Display *d = w->display;
    uint32_t id = U32(4);
    unsigned char *reply;
    switch (p[0]) {
    case X_CreateColormap: {
        X11WasmResource *window = BrowserWindowResourceOrError(&d, U32(8), p[0]);
        if (!window) return;
        Visual *visual = BrowserFindVisual(ScreenOfDisplay(d, window->screen), U32(12), NULL);
        if (!visual) {
            WireError(w, BadMatch, U32(12));
            return;
        }
        if (WireNewID(w, id))
            XCreateColormap(d, U32(8), visual, p[1]);
        break;
    }
    case X_FreeColormap:
        XFreeColormap(d, id);
        break;
    case X_CopyColormapAndFree:
        if (WireNewID(w, id))
            XCopyColormapAndFree(d, U32(8));
        break;
    case X_InstallColormap:
        XInstallColormap(d, id);
        break;
    case X_UninstallColormap:
        XUninstallColormap(d, id);
        break;
    case X_ListInstalledColormaps: {
        int count = 0;
        Colormap *maps = XListInstalledColormaps(d, id, &count);
        WireIDs(w, maps, count, 8);
        XFree(maps);
        break;
    }
    case X_AllocColor: {
        XColor c = Color(w, p + 8);
        if (!XAllocColor(d, id, &c)) {
            WireError(w, BadAlloc, 0);
            return;
        }
        if ((reply = WireReply(w, 0))) {
            PutColor(w, reply + 8, &c);
            PUT32(16, c.pixel);
        }
        break;
    }
    case X_AllocNamedColor:
    case X_LookupColor: {
        if (!WireTail(w, n, 12, U16(8), 1))
            return;
        char *name = WireString(p + 12, U16(8));
        XColor exact, screen;
        int alloc = p[0] == X_AllocNamedColor;
        Status status = alloc ? XAllocNamedColor(d, id, name, &screen, &exact)
                              : XLookupColor(d, id, name, &exact, &screen);
        if (!status) {
            /* A known color can still fail allocation in a full writable map. */
            WireError(w, alloc && BrowserParseColor(name, &exact) ? BadAlloc : BadName, 0);
            free(name);
            return;
        }
        free(name);
        if ((reply = WireReply(w, 0))) {
            if (alloc)
                PUT32(8, screen.pixel);
            PutColor(w, reply + (alloc ? 12 : 8), &exact);
            PutColor(w, reply + (alloc ? 18 : 14), &screen);
        }
        break;
    }
    case X_AllocColorCells:
    case X_AllocColorPlanes:
        AllocateCells(w, p);
        break;
    case X_FreeColors: {
        int count = (n - 12) / 4;
        unsigned long *pixels = ckalloc(count * sizeof(*pixels));
        for (int i = 0; i < count; i++)
            pixels[i] = U32(12 + 4 * i);
        XFreeColors(d, id, pixels, count, U32(8));
        free(pixels);
        break;
    }
    case X_StoreColors:
    case X_QueryColors: {
        int store = p[0] == X_StoreColors;
        unsigned stride = store ? 12 : 4, count = (n - 8) / stride;
        if (!WireTail(w, n, 8, count, stride))
            return;
        XColor *colors = ckalloc(count * sizeof(*colors));
        for (unsigned i = 0; i < count; i++) {
            unsigned off = 8 + i * stride;
            if (store) {
                colors[i] = Color(w, p + off + 4);
                /* COLORITEM carries three one-bit booleans and five unused bits. */
                colors[i].flags = p[off + 10] & (DoRed | DoGreen | DoBlue);
            }
            colors[i].pixel = U32(off);
        }
        if (store) {
            XStoreColors(d, id, colors, count);
        } else {
            XQueryColors(d, id, colors, count);
            if ((reply = WireReply(w, count * 8))) {
                PUT16(8, count);
                for (unsigned i = 0; i < count; i++)
                    PutColor(w, reply + 32 + 8 * i, colors + i);
            }
        }
        free(colors);
        break;
    }
    case X_StoreNamedColor: {
        if (!WireTail(w, n, 16, U16(12), 1))
            return;
        char *name = WireString(p + 16, U16(12));
        XStoreNamedColor(d, id, name, U32(8), p[1] & (DoRed | DoGreen | DoBlue));
        free(name);
        break;
    }
    case X_CreateCursor:
    case X_CreateGlyphCursor: {
        int glyph = p[0] == X_CreateGlyphCursor;
        unsigned off = glyph ? 20 : 16;
        XColor fg = Color(w, p + off), bg = Color(w, p + off + 6);
        if (!WireNewID(w, id))
            return;
        if (glyph)
            XCreateGlyphCursor(d, U32(8), U32(12), U16(16), U16(18), &fg, &bg);
        else
            XCreatePixmapCursor(d, U32(8), U32(12), &fg, &bg, U16(28), U16(30));
        break;
    }
    case X_FreeCursor:
        XFreeCursor(d, id);
        break;
    case X_RecolorCursor: {
        XColor fg = Color(w, p + 8), bg = Color(w, p + 14);
        XRecolorCursor(d, id, &fg, &bg);
        break;
    }
    case X_QueryBestSize: {
        unsigned width = 0, height = 0;
        XQueryBestSize(d, p[1], id, U16(8), U16(10), &width, &height);
        if ((reply = WireReply(w, 0))) {
            PUT16(8, width);
            PUT16(10, height);
        }
        break;
    }
    }
}
