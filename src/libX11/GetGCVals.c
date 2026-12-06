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
    return True;
}
