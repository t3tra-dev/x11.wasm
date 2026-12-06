#include "browser/Colormap.h"

Status
XAllocColorCells(
    Display *display,
    Colormap colormap,
    Bool contig,
    unsigned long *planeMasksReturn,
    unsigned int nplanes,
    unsigned long *pixelsReturn,
    unsigned int npixels)
{
    if (!BrowserColormapOrError(&display, colormap,
	    X11_WASM_XREQ_ALLOC_COLOR_CELLS, 0)) {
	return False;
    }
    if (!BrowserValidateBool(&display, contig, X11_WASM_XREQ_ALLOC_COLOR_CELLS)
	    || !BrowserValueOrError(&display, (long)nplanes,
	    nplanes <= UINT16_MAX,
	    X11_WASM_XREQ_ALLOC_COLOR_CELLS)
	    || !BrowserValueOrError(&display, (long)npixels,
		    (npixels > 0U) && (npixels <= UINT16_MAX),
		    X11_WASM_XREQ_ALLOC_COLOR_CELLS)
	    || !BrowserValidateCountedList(&display, planeMasksReturn,
		    (int)nplanes, X11_WASM_XREQ_ALLOC_COLOR_CELLS)
	    || !BrowserValidateCountedList(&display, pixelsReturn,
		    (int)npixels, X11_WASM_XREQ_ALLOC_COLOR_CELLS)) {
	return False;
    }
    if (nplanes > BROWSER_PALETTE_BITS) return False;
    const int counts[3] = {(int)nplanes, (int)nplanes, (int)nplanes};
    return BrowserAllocateWritableColors(display, colormap, npixels, contig, counts,
            pixelsReturn, planeMasksReturn, NULL);
}
