#include "browser/Colormap.h"

Status
XAllocColorPlanes(
    Display *display,
    Colormap colormap,
    Bool contig,
    unsigned long *pixelsReturn,
    int ncolors,
    int nreds,
    int ngreens,
    int nblues,
    unsigned long *rmaskReturn,
    unsigned long *gmaskReturn,
    unsigned long *bmaskReturn)
{
    if (!BrowserColormapOrError(&display, colormap,
	    X11_WASM_XREQ_ALLOC_COLOR_PLANES, 0)) {
	return False;
    }
    if (!BrowserValidateBool(&display, contig, X11_WASM_XREQ_ALLOC_COLOR_PLANES)
	    || !BrowserValidateCountedList(&display, pixelsReturn, ncolors,
	    X11_WASM_XREQ_ALLOC_COLOR_PLANES)
	    || !BrowserValueOrError(&display, ncolors, ncolors > 0 && ncolors <= UINT16_MAX,
		    X11_WASM_XREQ_ALLOC_COLOR_PLANES)
	    || !BrowserValueOrError(&display, nreds,
		    (nreds >= 0) && (nreds <= UINT16_MAX),
		    X11_WASM_XREQ_ALLOC_COLOR_PLANES)
	    || !BrowserValueOrError(&display, ngreens,
		    (ngreens >= 0)
		    && (ngreens <= UINT16_MAX),
		    X11_WASM_XREQ_ALLOC_COLOR_PLANES)
	    || !BrowserValueOrError(&display, nblues,
		    (nblues >= 0)
		    && (nblues <= UINT16_MAX),
		    X11_WASM_XREQ_ALLOC_COLOR_PLANES)
	    || !BrowserValueOrError(&display, 0,
		    (rmaskReturn != NULL) && (gmaskReturn != NULL)
		    && (bmaskReturn != NULL),
		    X11_WASM_XREQ_ALLOC_COLOR_PLANES)) {
	return False;
    }
    const int counts[3] = {nreds, ngreens, nblues};
    unsigned long masks[3];
    if (!BrowserAllocateWritableColors(display, colormap, ncolors, contig, counts,
            pixelsReturn, NULL, masks)) return False;
    *rmaskReturn = masks[0];
    *gmaskReturn = masks[1];
    *bmaskReturn = masks[2];
    return True;
}
