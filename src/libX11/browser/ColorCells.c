#include "browser/Colormap.h"

X11WasmResource *
BrowserColormapResource(Colormap id)
{
    X11WasmResource *map = BrowserFindServerResource(id);
    return map && map->type == X11_WASM_RESOURCE_COLORMAP ? map : NULL;
}

unsigned long
BrowserBankMask(X11WasmResource *map, int bank)
{
    Visual *visual = map->visual;
    if (visual->class != DirectColor) return BrowserDepthPlaneMask(map->depth);
    const unsigned long masks[] = {visual->red_mask, visual->green_mask, visual->blue_mask};
    return masks[bank];
}

int
BrowserBankCount(X11WasmResource *map)
{
    return map->visual->class == DirectColor ? 3 : 1;
}

X11WasmColorEntry *
BrowserFindCell(X11WasmResource *map, int bank, unsigned long key)
{
    for (X11WasmColorEntry *cell = map->colorList; cell; cell = cell->next)
        if (cell->key == key && cell->bank == bank) return cell;
    return NULL;
}

X11WasmColorEntry *
BrowserCreateCell(X11WasmResource *map, int bank, unsigned long key)
{
    X11WasmColorEntry *cell = ckalloc(sizeof(*cell));
    cell->bank = bank;
    cell->key = key;
    cell->next = map->colorList;
    map->colorList = cell;
    return cell;
}

void
BrowserAddOwner(X11WasmColorEntry *cell, unsigned long client)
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
    return !BrowserFindCell(map, bank, key);
}

void
BrowserCreateWritableCell(X11WasmResource *map, int bank, unsigned long key, unsigned long client)
{
    X11WasmColorEntry *cell = BrowserCreateCell(map, bank, key);
    cell->writable = 1;
    BrowserAddOwner(cell, client);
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
    X11WasmColorEntry *from = BrowserFindCell(map, 0, source);
    X11WasmColorEntry *to = BrowserFindCell(map, 0, pixel);
    if (!from->shared[channel]) {
        from->shared[channel] = ckalloc(sizeof(ColorComponent));
        from->shared[channel]->value = from->rgb[channel];
        from->shared[channel]->refs = 1;
    }
    to->shared[channel] = from->shared[channel];
    to->shared[channel]->refs++;
}

void
BrowserDeleteCell(X11WasmColorEntry **link)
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
    while (map->colorList) BrowserDeleteCell(&map->colorList);
}

void
BrowserInitColormapCells(X11WasmResource *map, unsigned long client)
{
    map->colorAllocAll = 1;
    for (int bank = 0; bank < BrowserBankCount(map); bank++) {
        unsigned long mask = BrowserBankMask(map, bank);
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
        for (int bank = 0; bank < BrowserBankCount(map); bank++) {
            unsigned long key = pixels[i] & BrowserBankMask(map, bank);
            X11WasmColorEntry *cell = BrowserCreateCell(map, bank, key);
            for (int c = 0; c < 3; c++) cell->rgb[c] = i ? 0xffff : 0;
            BrowserAddOwner(cell, 0);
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
            X11WasmColorEntry *copy = BrowserCreateCell(to, cell->bank, cell->key);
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
                BrowserDeleteCell(link);
                changed = 1;
            } else {
                link = &cell->next;
            }
        }
        if (changed) BrowserRefreshColormap(map->id);
    }
}

void
BrowserResolveRGB(X11WasmResource *map, const XColor *color, unsigned short rgb[3])
{
    rgb[0] = color->red; rgb[1] = color->green; rgb[2] = color->blue;
    if (map->visual->class == GrayScale) {
        unsigned int gray = (30U * rgb[0] + 59U * rgb[1] + 11U * rgb[2]) / 100;
        rgb[0] = rgb[1] = rgb[2] = gray;
        return;
    }
    for (int i = 0; i < 3; i++) rgb[i] = (rgb[i] >> 8) * 257U;
}

int
BrowserPixelValid(X11WasmResource *map, unsigned long pixel)
{
    return (pixel & ~BrowserDepthPlaneMask(map->depth)) == 0;
}

int
BrowserLookupColorEntry(Colormap id, unsigned long pixel, XColor *color)
{
    X11WasmResource *map = BrowserColormapResource(id);
    if (!map || !map->visual || !BrowserPixelValid(map, pixel)) return 0;
    if (!color) return 1;
    unsigned short rgb[3] = {0};
    if (map->visual->class == TrueColor) {
        rgb[0] = ((pixel >> 16) & 255) * 257U;
        rgb[1] = ((pixel >> 8) & 255) * 257U;
        rgb[2] = (pixel & 255) * 257U;
    } else {
        for (int c = 0; c < 3; c++) {
            int bank = map->visual->class == DirectColor ? c : 0;
            X11WasmColorEntry *cell = BrowserFindCell(map, bank, pixel & BrowserBankMask(map, bank));
            if (cell) rgb[c] = *Component(cell, c);
        }
    }
    color->pixel = pixel;
    color->red = rgb[0]; color->green = rgb[1]; color->blue = rgb[2];
    color->flags = DoRed | DoGreen | DoBlue;
    return 1;
}

/* Any client can change a writable cell. Only an allocating client may
 * release it. Continue processing valid definitions after an invalid one. */
void
BrowserStoreColors(Display *display, X11WasmResource *map, const XColor *defs, int count, int opcode)
{
    int error = 0, changed = 0;
    unsigned long bad = 0;
    for (int i = 0; i < count; i++) {
        const XColor *color = defs + i;
        int status = Success;
        unsigned long pixel = color->pixel;
        if (!BrowserPixelValid(map, pixel))
            status = BadValue;
        else if (map->visual->class == TrueColor)
            status = BadAccess;
        else {
            X11WasmColorEntry *entries[3];
            unsigned short rgb[3];
            BrowserResolveRGB(map, color, rgb);
            for (int c = 0; c < 3; c++) {
                int bank = BrowserBankCount(map) == 3 ? c : 0;
                entries[c] = BrowserFindCell(map, bank, pixel & BrowserBankMask(map, bank));
                if ((BrowserBankCount(map) == 1 || !color->flags || (color->flags & (1 << c))) &&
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
BrowserReleaseCell(X11WasmColorEntry *cell, unsigned long client)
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
