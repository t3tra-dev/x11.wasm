#ifndef X11WASM_BROWSER_COLORMAP_H
#define X11WASM_BROWSER_COLORMAP_H

#include "XlibInt.h"

#pragma GCC visibility push(hidden)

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

unsigned long
BrowserBankMask(X11WasmResource *map, int bank);
int
BrowserBankCount(X11WasmResource *map);
X11WasmColorEntry *
BrowserFindCell(X11WasmResource *map, int bank, unsigned long key);
X11WasmColorEntry *
BrowserCreateCell(X11WasmResource *map, int bank, unsigned long key);
void
BrowserAddOwner(X11WasmColorEntry *cell, unsigned long client);
void
BrowserDeleteCell(X11WasmColorEntry **link);
void
BrowserResolveRGB(X11WasmResource *map, const XColor *color, unsigned short rgb[3]);
int
BrowserPixelValid(X11WasmResource *map, unsigned long pixel);
void
BrowserStoreColors(Display *display, X11WasmResource *map, const XColor *defs, int count, int opcode);
int
BrowserReleaseCell(X11WasmColorEntry *cell, unsigned long client);

/* Indexed visuals in this server have at most eight pixel bits. A DirectColor
 * bank uses only the bits of its component, in their original pixel positions. */
#define BROWSER_PALETTE_BITS 8
#define BROWSER_PALETTE_SIZE (1U << BROWSER_PALETTE_BITS)

int
BrowserAllocateWritableColors(Display *display, Colormap colormap, unsigned int count,
        Bool contig, const int counts[3], unsigned long *pixels,
        unsigned long *cellPlanes, unsigned long *componentPlanes);

#pragma GCC visibility pop

#endif
