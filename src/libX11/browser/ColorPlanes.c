#include "browser/Colormap.h"

typedef struct {
    unsigned int planes;
    unsigned int base[BROWSER_PALETTE_SIZE];
} BrowserColorAllocation;

static unsigned int
ColorLowBit(unsigned int bits)
{
    return bits & -bits;
}

static int
ColorPlanesContiguous(unsigned int bits)
{
    return !(bits & (bits + ColorLowBit(bits)));
}

static int
FindColorBases(X11WasmResource *map, int bank, unsigned int field,
        unsigned int planes, unsigned int count, BrowserColorAllocation *allocation)
{
    unsigned int found = 0;
    for (unsigned int base = 0; base <= field; ++base) {
        if (base & (~field | planes)) continue;
        unsigned int subset = planes;
        while (BrowserColorSlotFree(map, bank, base | subset)) {
            if (subset == 0) {
                allocation->base[found++] = base;
                if (found == count) {
                    allocation->planes = planes;
                    return 1;
                }
                break;
            }
            subset = (subset - 1) & planes;
        }
    }
    return 0;
}

static int
FindColorBank(X11WasmResource *map, int bank, unsigned int field, int nplanes,
        unsigned int count, Bool contig, BrowserColorAllocation *allocation)
{
    for (unsigned int planes = 0; planes <= field; ++planes) {
        if ((planes & ~field) || __builtin_popcount(planes) != nplanes ||
                (contig && !ColorPlanesContiguous(planes))) continue;
        if (FindColorBases(map, bank, field, planes, count, allocation)) return 1;
    }
    return 0;
}

/* For indexed AllocColorPlanes, each returned component mask individually
 * has to honor contiguous. The union of the three may have gaps. */
static int
SplitColorPlanes(unsigned int planes, const int counts[3], Bool contig,
        unsigned int component[3])
{
    unsigned int red = planes;
    for (;;) {
        if (__builtin_popcount(red) == counts[0] && (!contig || ColorPlanesContiguous(red))) {
            unsigned int remaining = planes ^ red;
            unsigned int green = remaining;
            for (;;) {
                unsigned int blue = remaining ^ green;
                if (__builtin_popcount(green) == counts[1] &&
                        (!contig || (ColorPlanesContiguous(green) && ColorPlanesContiguous(blue)))) {
                    component[0] = red;
                    component[1] = green;
                    component[2] = blue;
                    return 1;
                }
                if (!green) break;
                green = (green - 1) & remaining;
            }
        }
        if (!red) break;
        red = (red - 1) & planes;
    }
    return 0;
}

static int
FindIndexedPlanes(X11WasmResource *map, unsigned int field, const int counts[3],
        unsigned int count, Bool contig, BrowserColorAllocation *allocation,
        unsigned int component[3])
{
    int total = counts[0] + counts[1] + counts[2];
    for (unsigned int planes = 0; planes <= field; ++planes) {
        if (__builtin_popcount(planes) != total || (planes & ~field)) continue;
        if (SplitColorPlanes(planes, counts, contig, component) &&
                FindColorBases(map, 0, field, planes, count, allocation)) return 1;
    }
    return 0;
}

int
BrowserAllocateWritableColors(Display *display, Colormap colormap, unsigned int count,
        Bool contig, const int counts[3], unsigned long *pixels,
        unsigned long *cellPlanes, unsigned long *componentPlanes)
{
    X11WasmResource *map = BrowserColormapResource(colormap);
    if (!map || !map->visual || map->depth > BROWSER_PALETTE_BITS ||
            count > BROWSER_PALETTE_SIZE) return 0;
    Visual *visual = map->visual;
    int direct = visual->class == DirectColor;
    if (!direct && visual->class != GrayScale && visual->class != PseudoColor) return 0;
    unsigned int field[3] = {visual->red_mask, visual->green_mask, visual->blue_mask};
    unsigned int component[3] = {0};
    BrowserColorAllocation allocation[3];
    int banks = direct ? 3 : 1;
    if (!direct) field[0] = BrowserDepthPlaneMask(map->depth);

    /* Determine every bank's complete allocation before reserving any entry,
     * so a failure leaves both the colormap and the caller's outputs intact. */
    for (int bank = 0; bank < banks; ++bank) {
        if (!direct && componentPlanes) {
            if (!FindIndexedPlanes(map, field[0], counts, count, contig,
                    &allocation[0], component)) return 0;
        } else {
            if (!FindColorBank(map, bank, field[bank], counts[bank], count,
                    contig, &allocation[bank])) return 0;
            component[bank] = allocation[bank].planes;
        }
    }

    unsigned long owner = BrowserClientForDisplay(display)->id;
    for (unsigned int i = 0; i < count; ++i) {
        pixels[i] = 0;
        for (int bank = 0; bank < banks; ++bank) {
            unsigned int base = allocation[bank].base[i];
            unsigned int planes = allocation[bank].planes;
            pixels[i] |= base;
            /* Ascending subset order creates each shared component's source
             * cell before any cell that refers to it. */
            unsigned int subset = 0;
            do {
                unsigned int pixel = base | subset;
                BrowserCreateWritableCell(map, bank, pixel, owner);
                if (!direct && componentPlanes) {
                    for (int c = 0; c < 3; ++c) {
                        unsigned int source = base | (subset & component[c]);
                        if (source != pixel) BrowserShareColorComponent(map, pixel, source, c);
                    }
                }
                subset = (subset - planes) & planes;
            } while (subset);
        }
    }
    if (componentPlanes) {
        for (int c = 0; c < 3; ++c) componentPlanes[c] = component[c];
    } else {
        for (int i = 0; i < counts[0]; ++i) {
            cellPlanes[i] = 0;
            for (int bank = 0; bank < banks; ++bank) {
                unsigned int bit = ColorLowBit(component[bank]);
                cellPlanes[i] |= bit;
                component[bank] ^= bit;
            }
        }
    }
    BrowserRefreshColormap(colormap);
    return 1;
}
