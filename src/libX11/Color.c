#include "XlibInt.h"

/* A writable cell has one owner. Read-only allocations may be shared,
 * including multiple references by the same client. DirectColor has three
 * independent banks, with keys in the bit positions of the visual's masks. */
typedef struct ColorOwner {
    unsigned long client, count;
    int closeMode;
    struct ColorOwner *next;
} ColorOwner;

typedef struct {
    unsigned short value;
    unsigned int refs;
} ColorComponent;

struct X11WasmColorEntry {
    unsigned long key;
    int bank, writable;
    unsigned short rgb[3];
    ColorComponent *shared[3];
    ColorOwner *owners;
    X11WasmColorEntry *next;
};

X11WasmResource *
BrowserColormapResource(Colormap id)
{
    X11WasmResource *map = X11WasmFindResource(id);
    return map && map->type == X11_WASM_RESOURCE_COLORMAP ? map : NULL;
}

static unsigned long
BankMask(X11WasmResource *map, int bank)
{
    Visual *visual = map->visual;
    if (visual->class != DirectColor) return BrowserDepthPlaneMask(map->depth);
    const unsigned long masks[] = {visual->red_mask, visual->green_mask, visual->blue_mask};
    return masks[bank];
}

static int
BankCount(X11WasmResource *map)
{
    return map->visual->class == DirectColor ? 3 : 1;
}

static X11WasmColorEntry *
FindCell(X11WasmResource *map, int bank, unsigned long key)
{
    for (X11WasmColorEntry *cell = map->colorList; cell; cell = cell->next)
        if (cell->key == key && cell->bank == bank) return cell;
    return NULL;
}

static X11WasmColorEntry *
CreateCell(X11WasmResource *map, int bank, unsigned long key)
{
    X11WasmColorEntry *cell = ckalloc(sizeof(*cell));
    cell->bank = bank;
    cell->key = key;
    cell->next = map->colorList;
    map->colorList = cell;
    return cell;
}

static void
AddOwner(X11WasmColorEntry *cell, unsigned long client)
{
    for (ColorOwner *ref = cell->owners; ref; ref = ref->next) {
        if (ref->client == client) {
            ref->count++;
            return;
        }
    }
    ColorOwner *ref = ckalloc(sizeof(*ref));
    ref->client = client;
    ref->count = 1;
    ref->next = cell->owners;
    cell->owners = ref;
}

int
BrowserColorSlotFree(X11WasmResource *map, int bank, unsigned long key)
{
    return !FindCell(map, bank, key);
}

void
BrowserCreateWritableCell(X11WasmResource *map, int bank, unsigned long key, unsigned long client)
{
    X11WasmColorEntry *cell = CreateCell(map, bank, key);
    cell->writable = 1;
    AddOwner(cell, client);
}

static unsigned short *
Component(X11WasmColorEntry *cell, int channel)
{
    return cell->shared[channel] ? &cell->shared[channel]->value : &cell->rgb[channel];
}

void
BrowserShareColorComponent(X11WasmResource *map, unsigned long pixel, unsigned long source, int channel)
{
    if (pixel == source) return;
    X11WasmColorEntry *from = FindCell(map, 0, source);
    X11WasmColorEntry *to = FindCell(map, 0, pixel);
    if (!from->shared[channel]) {
        from->shared[channel] = ckalloc(sizeof(ColorComponent));
        from->shared[channel]->value = from->rgb[channel];
        from->shared[channel]->refs = 1;
    }
    to->shared[channel] = from->shared[channel];
    to->shared[channel]->refs++;
}

static void
DeleteCell(X11WasmColorEntry **link)
{
    X11WasmColorEntry *cell = *link;
    *link = cell->next;
    for (int c = 0; c < 3; c++)
        if (cell->shared[c] && !--cell->shared[c]->refs) ckfree(cell->shared[c]);
    while (cell->owners) {
        ColorOwner *ref = cell->owners;
        cell->owners = ref->next;
        ckfree(ref);
    }
    ckfree(cell);
}

void
BrowserFreeColorList(X11WasmResource *map)
{
    while (map->colorList) DeleteCell(&map->colorList);
}

void
BrowserInitColormapCells(X11WasmResource *map, unsigned long client)
{
    map->colorAllocAll = 1;
    for (int bank = 0; bank < BankCount(map); bank++) {
        unsigned long mask = BankMask(map, bank);
        unsigned long key = 0;
        do {
            BrowserCreateWritableCell(map, bank, key, client);
            key = (key - mask) & mask;
        } while (key);
    }
}

/* The black and white pixels advertised in setup are owned by the server.
 * Clients may allocate and free additional read-only references to them. */
void
BrowserInitDefaultColorCells(X11WasmResource *map, const Screen *screen)
{
    if (map->visual->class == TrueColor) return;
    unsigned long pixels[] = {screen->black_pixel, screen->white_pixel};
    for (int i = 0; i < 2; i++) {
        for (int bank = 0; bank < BankCount(map); bank++) {
            unsigned long key = pixels[i] & BankMask(map, bank);
            X11WasmColorEntry *cell = CreateCell(map, bank, key);
            for (int c = 0; c < 3; c++) cell->rgb[c] = i ? 0xffff : 0;
            AddOwner(cell, 0);
        }
    }
}

/* Copy only the requesting client's references. Writable plane components
 * move together with their cells. Other clients retain their read-only refs. */
void
BrowserMoveColormapColors(X11WasmResource *from, X11WasmResource *to, unsigned long client)
{
    X11WasmColorEntry **link = &from->colorList;
    while (*link) {
        X11WasmColorEntry *cell = *link;
        ColorOwner **owner = &cell->owners;
        while (*owner && (*owner)->client != client) owner = &(*owner)->next;
        if (!*owner) {
            link = &cell->next;
            continue;
        }
        ColorOwner *ref = *owner;
        *owner = ref->next;
        if (!cell->owners) {
            *link = cell->next;
            cell->next = to->colorList;
            to->colorList = cell;
        } else {
            link = &cell->next;
            X11WasmColorEntry *copy = CreateCell(to, cell->bank, cell->key);
            memcpy(copy->rgb, cell->rgb, sizeof(cell->rgb));
            cell = copy;
        }
        ref->next = NULL;
        cell->owners = ref;
    }
    if (from->colorAllocAll && from->clientSerial == client) {
        to->colorAllocAll = 1;
        from->colorAllocAll = 0;
    }
    BrowserRefreshColormap(from->id);
}

void
BrowserCloseColorAllocations(unsigned long client, int mode, Bool temporaryOnly)
{
    for (X11WasmResource *map = x11wasm_browserDisplay.resourceList; map; map = map->nextPtr) {
        if (!map->colorList) continue;
        int changed = 0;
        X11WasmColorEntry **link = &map->colorList;
        while (*link) {
            X11WasmColorEntry *cell = *link;
            ColorOwner **owner = &cell->owners;
            while (*owner) {
                ColorOwner *ref = *owner;
                if (client ? (ref->client == client) :
                        (ref->closeMode != DestroyAll && (!temporaryOnly || ref->closeMode == RetainTemporary))) {
                    if (mode == DestroyAll) {
                        *owner = ref->next;
                        ckfree(ref);
                        continue;
                    }
                    ref->closeMode = mode;
                }
                owner = &ref->next;
            }
            if (!cell->owners) {
                DeleteCell(link);
                changed = 1;
            } else {
                link = &cell->next;
            }
        }
        if (changed) BrowserRefreshColormap(map->id);
    }
}

static void
ResolveRGB(X11WasmResource *map, const XColor *color, unsigned short rgb[3])
{
    rgb[0] = color->red; rgb[1] = color->green; rgb[2] = color->blue;
    if (map->visual->class == GrayScale) {
        unsigned int gray = (30U * rgb[0] + 59U * rgb[1] + 11U * rgb[2]) / 100;
        rgb[0] = rgb[1] = rgb[2] = gray;
        return;
    }
    for (int i = 0; i < 3; i++) rgb[i] = (rgb[i] >> 8) * 257U;
}

static int
PixelValid(X11WasmResource *map, unsigned long pixel)
{
    return (pixel & ~BrowserDepthPlaneMask(map->depth)) == 0;
}

int
BrowserLookupColorEntry(Colormap id, unsigned long pixel, XColor *color)
{
    X11WasmResource *map = BrowserColormapResource(id);
    if (!map || !map->visual || !PixelValid(map, pixel)) return 0;
    if (!color) return 1;
    unsigned short rgb[3] = {0};
    if (map->visual->class == TrueColor) {
        rgb[0] = ((pixel >> 16) & 255) * 257U;
        rgb[1] = ((pixel >> 8) & 255) * 257U;
        rgb[2] = (pixel & 255) * 257U;
    } else {
        for (int c = 0; c < 3; c++) {
            int bank = map->visual->class == DirectColor ? c : 0;
            X11WasmColorEntry *cell = FindCell(map, bank, pixel & BankMask(map, bank));
            if (cell) rgb[c] = *Component(cell, c);
        }
    }
    color->pixel = pixel;
    color->red = rgb[0]; color->green = rgb[1]; color->blue = rgb[2];
    color->flags = DoRed | DoGreen | DoBlue;
    return 1;
}

Status
XAllocColor(Display *display, Colormap id, XColor *color)
{
    if (!BrowserColormapOrError(&display, id, X11_WASM_XREQ_ALLOC_COLOR, 0)) return False;
    if (!color) return True;
    X11WasmResource *map = BrowserColormapResource(id);
    unsigned short rgb[3];
    ResolveRGB(map, color, rgb);
    unsigned long owner = BrowserClientForDisplay(display)->id;
    unsigned long keys[3] = {0};
    int banks = BankCount(map);
    if (map->visual->class == TrueColor) {
        keys[0] = ((unsigned long)(rgb[0] >> 8) << 16) | ((unsigned long)(rgb[1] >> 8) << 8) | (rgb[2] >> 8);
    } else {
        /* Choose all three DirectColor entries before modifying any bank. */
        for (int bank = 0; bank < banks; bank++) {
            unsigned long mask = BankMask(map, bank);
            unsigned long firstFree = ~0UL, key = 0;
            do {
                X11WasmColorEntry *cell = FindCell(map, bank, key);
                if (!cell) {
                    if (firstFree == ~0UL) firstFree = key;
                } else if (!cell->writable && (banks == 3 ? cell->rgb[bank] == rgb[bank] :
                        memcmp(cell->rgb, rgb, sizeof(rgb)) == 0)) {
                    firstFree = key;
                    break;
                }
                key = (key - mask) & mask;
            } while (key);
            if (firstFree == ~0UL) return False;
            keys[bank] = firstFree;
        }
    }
    color->pixel = 0;
    int changed = 0;
    for (int bank = 0; bank < banks; bank++) {
        X11WasmColorEntry *cell = FindCell(map, bank, keys[bank]);
        if (!cell) {
            cell = CreateCell(map, bank, keys[bank]);
            memcpy(cell->rgb, rgb, sizeof(rgb));
            changed = 1;
        }
        AddOwner(cell, owner);
        color->pixel |= keys[bank];
    }
    color->red = rgb[0]; color->green = rgb[1]; color->blue = rgb[2];
    if (changed && map->visual->class != TrueColor) BrowserRefreshColormap(id);
    return True;
}

Status
XLookupColor(Display *display, Colormap id, _Xconst char *name, XColor *exact, XColor *screen)
{
    if (!BrowserColormapOrError(&display, id, X11_WASM_XREQ_LOOKUP_COLOR, 0)) return False;
    XColor color;
    if (!BrowserParseColor(name, &color)) return False;
    if (exact) *exact = color;
    if (screen) {
        unsigned short rgb[3];
        ResolveRGB(BrowserColormapResource(id), &color, rgb);
        *screen = color;
        screen->red = rgb[0]; screen->green = rgb[1]; screen->blue = rgb[2];
    }
    return True;
}

int
XQueryColors(Display *display, Colormap id, XColor *colors, int count)
{
    if (!BrowserColormapOrError(&display, id, X11_WASM_XREQ_QUERY_COLORS, 0) ||
            !BrowserValidateCountedList(&display, colors, count, X11_WASM_XREQ_QUERY_COLORS))
        return Success;
    X11WasmResource *map = BrowserColormapResource(id);
    for (int i = 0; i < count; i++) {
        if (!PixelValid(map, colors[i].pixel)) {
            BrowserReportXError(display, BadValue, colors[i].pixel, X11_WASM_XREQ_QUERY_COLORS, 0);
            return Success;
        }
    }
    for (int i = 0; i < count; i++) BrowserLookupColorEntry(id, colors[i].pixel, &colors[i]);
    return Success;
}

/* Any client can change a writable cell. Only an allocating client may
 * release it. Continue processing valid definitions after an invalid one. */
static void
StoreColors(Display *display, X11WasmResource *map, const XColor *defs, int count, int opcode)
{
    int error = 0, changed = 0;
    unsigned long bad = 0;
    for (int i = 0; i < count; i++) {
        const XColor *color = defs + i;
        int status = Success;
        unsigned long pixel = color->pixel;
        if (!PixelValid(map, pixel))
            status = BadValue;
        else if (map->visual->class == TrueColor)
            status = BadAccess;
        else {
            X11WasmColorEntry *entries[3];
            unsigned short rgb[3];
            ResolveRGB(map, color, rgb);
            for (int c = 0; c < 3; c++) {
                int bank = BankCount(map) == 3 ? c : 0;
                entries[c] = FindCell(map, bank, pixel & BankMask(map, bank));
                if ((BankCount(map) == 1 || !color->flags || (color->flags & (1 << c))) &&
                        (!entries[c] || !entries[c]->writable)) status = BadAccess;
            }
            if (status == Success && (color->flags & ~(DoRed | DoGreen | DoBlue)))
                status = BadValue;
            if (status == Success) {
                for (int c = 0; c < 3; c++)
                    if (color->flags & (1 << c)) *Component(entries[c], c) = rgb[c];
                changed |= color->flags != 0;
            }
        }
        if (status && !error) {
            error = status;
            bad = pixel;
        }
    }
    if (changed) BrowserRefreshColormap(map->id);
    if (error) BrowserReportXError(display, error, bad, opcode, 0);
}

int
XStoreColors(Display *display, Colormap id, XColor *colors, int count)
{
    if (BrowserColormapOrError(&display, id, X11_WASM_XREQ_STORE_COLORS, 0) &&
            BrowserValidateCountedList(&display, colors, count, X11_WASM_XREQ_STORE_COLORS))
        StoreColors(display, BrowserColormapResource(id), colors, count, X11_WASM_XREQ_STORE_COLORS);
    return Success;
}

int
XStoreNamedColor(Display *display, Colormap id, _Xconst char *name, unsigned long pixel, int flags)
{
    if (!BrowserColormapOrError(&display, id, X11_WASM_XREQ_STORE_NAMED_COLOR, 0)) return Success;
    if (!BrowserValueOrError(&display, flags, !(flags & ~(DoRed | DoGreen | DoBlue)), X11_WASM_XREQ_STORE_NAMED_COLOR))
        return Success;
    XColor color;
    if (!BrowserParseColor(name, &color)) {
        BrowserReportXError(display, BadName, id, X11_WASM_XREQ_STORE_NAMED_COLOR, 0);
        return Success;
    }
    color.pixel = pixel;
    color.flags = flags;
    StoreColors(display, BrowserColormapResource(id), &color, 1, X11_WASM_XREQ_STORE_NAMED_COLOR);
    return Success;
}

static int
ReleaseCell(X11WasmColorEntry *cell, unsigned long client)
{
    ColorOwner **link = &cell->owners;
    while (*link) {
        ColorOwner *ref = *link;
        if (ref->client == client) {
            if (!--ref->count) {
                *link = ref->next;
                ckfree(ref);
            }
            return 1;
        }
        link = &ref->next;
    }
    return 0;
}

int
XFreeColors(Display *display, Colormap id, unsigned long *pixels, int count, unsigned long planes)
{
    if (!BrowserColormapOrError(&display, id, X11_WASM_XREQ_FREE_COLORS, 0) ||
            !BrowserValidateCountedList(&display, pixels, count, X11_WASM_XREQ_FREE_COLORS))
        return Success;
    X11WasmResource *map = BrowserColormapResource(id);
    unsigned long client = BrowserClientForDisplay(display)->id;
    unsigned long bad = 0;
    int error = 0, changed = 0;
    for (int i = 0; i < count; i++) {
        if (!PixelValid(map, pixels[i] | planes)) {
            error = BadValue;
            bad = pixels[i] | planes;
            if (!PixelValid(map, pixels[i])) continue;
        }
        if (map->colorAllocAll) {
            if (!error) { error = BadAccess; bad = pixels[i]; }
            continue;
        }
        for (int bank = 0; bank < BankCount(map); bank++) {
            unsigned long mask = BankMask(map, bank), base = pixels[i] & mask;
            unsigned long extra = planes & mask & ~base;
            unsigned long expected = 1UL << __builtin_popcountl(extra), released = 0;
            X11WasmColorEntry **link = &map->colorList;
            while (*link) {
                X11WasmColorEntry *cell = *link;
                if (cell->bank == bank && (cell->key & ~extra) == base && ReleaseCell(cell, client)) {
                    released++;
                    if (!cell->owners) {
                        DeleteCell(link);
                        changed = 1;
                        continue;
                    }
                }
                link = &cell->next;
            }
            if (released != expected && !error) { error = BadAccess; bad = pixels[i]; }
        }
    }
    if (changed && map->visual->class != TrueColor) BrowserRefreshColormap(id);
    if (error) BrowserReportXError(display, error, bad, X11_WASM_XREQ_FREE_COLORS, 0);
    return Success;
}
