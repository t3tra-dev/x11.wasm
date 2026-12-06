#include "browser/Colormap.h"

Status
XAllocColor(Display *display, Colormap id, XColor *color)
{
    if (!BrowserColormapOrError(&display, id, X11_WASM_XREQ_ALLOC_COLOR, 0)) return False;
    if (!color) return True;
    X11WasmResource *map = BrowserColormapResource(id);
    unsigned short rgb[3];
    BrowserResolveRGB(map, color, rgb);
    unsigned long owner = BrowserClientForDisplay(display)->id;
    unsigned long keys[3] = {0};
    int banks = BrowserBankCount(map);
    if (map->visual->class == TrueColor) {
        keys[0] = ((unsigned long)(rgb[0] >> 8) << 16) | ((unsigned long)(rgb[1] >> 8) << 8) | (rgb[2] >> 8);
    } else {
        /* Choose all three DirectColor entries before modifying any bank. */
        for (int bank = 0; bank < banks; bank++) {
            unsigned long mask = BrowserBankMask(map, bank);
            unsigned long firstFree = ~0UL, key = 0;
            do {
                X11WasmColorEntry *cell = BrowserFindCell(map, bank, key);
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
        X11WasmColorEntry *cell = BrowserFindCell(map, bank, keys[bank]);
        if (!cell) {
            cell = BrowserCreateCell(map, bank, keys[bank]);
            memcpy(cell->rgb, rgb, sizeof(rgb));
            changed = 1;
        }
        BrowserAddOwner(cell, owner);
        color->pixel |= keys[bank];
    }
    color->red = rgb[0]; color->green = rgb[1]; color->blue = rgb[2];
    if (changed && map->visual->class != TrueColor) BrowserRefreshColormap(id);
    return True;
}
