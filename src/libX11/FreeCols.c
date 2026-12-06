#include "browser/Colormap.h"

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
        if (!BrowserPixelValid(map, pixels[i] | planes)) {
            error = BadValue;
            bad = pixels[i] | planes;
            if (!BrowserPixelValid(map, pixels[i])) continue;
        }
        if (map->colorAllocAll) {
            if (!error) { error = BadAccess; bad = pixels[i]; }
            continue;
        }
        for (int bank = 0; bank < BrowserBankCount(map); bank++) {
            unsigned long mask = BrowserBankMask(map, bank), base = pixels[i] & mask;
            unsigned long extra = planes & mask & ~base;
            unsigned long expected = 1UL << __builtin_popcountl(extra), released = 0;
            X11WasmColorEntry **link = &map->colorList;
            while (*link) {
                X11WasmColorEntry *cell = *link;
                if (cell->bank == bank && (cell->key & ~extra) == base && BrowserReleaseCell(cell, client)) {
                    released++;
                    if (!cell->owners) {
                        BrowserDeleteCell(link);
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
