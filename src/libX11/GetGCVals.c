#include "XlibInt.h"

int
XGetGCValues(
    Display *display,
    GC gc,
    unsigned long valuemask,
    XGCValues *valuesReturn)
{
    (void)display;
    if (!BrowserIsKnownGC(gc) || (valuesReturn == NULL)) {
	return False;
    }
    if (!BrowserGCGetValueMaskIsValid(valuemask)) {
	return False;
    }
    BrowserCopyGCValueFields(gc, valuesReturn, valuemask);
    /* Xlib cannot report an XID for the server's default font or patterns. */
    if ((valuemask & GCFont) && gc->font == None) valuesReturn->font = (Font)~0UL;
    if ((valuemask & GCTile) && gc->tile == None) valuesReturn->tile = (Pixmap)~0UL;
    if ((valuemask & GCStipple) && gc->stipple == None) valuesReturn->stipple = (Pixmap)~0UL;
    return True;
}
