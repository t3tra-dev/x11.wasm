#ifndef X11_WASM_BROWSER_WM_PROPERTY_LIST_H
#define X11_WASM_BROWSER_WM_PROPERTY_LIST_H

#include "XlibInt.h"

static inline int
BrowserValidatePropertyList(
    Display **displayPtr,
    const void *items,
    int count,
    unsigned char requestCode)
{
    if (count < 0) {
	return BrowserValueOrError(displayPtr, count, 0, requestCode);
    }
    if ((count > 0) && (items == NULL)) {
	return BrowserPropertyValueOrError(displayPtr, (XID)count,
		requestCode);
    }
    return 1;
}

static inline int
BrowserPropertyListElementCountOrError(
    Display **displayPtr,
    int count,
    size_t itemBytes,
    unsigned char requestCode,
    int *nelementsPtr)
{
    int wordsPerItem = (int)(itemBytes / 4U);

    if (nelementsPtr != NULL) {
	*nelementsPtr = 0;
    }
    if ((itemBytes == 0U) || ((itemBytes % 4U) != 0U)
	    || (wordsPerItem <= 0)) {
	return BrowserPropertyValueOrError(displayPtr, (XID)itemBytes,
		requestCode);
    }
    if (count > (INT_MAX / wordsPerItem)) {
	Display *display = (displayPtr != NULL) ? *displayPtr : NULL;

	if (display == NULL) {
	    display = X11WasmGetDisplay(NULL);
	    if (displayPtr != NULL) {
		*displayPtr = display;
	    }
	}
	(void)BrowserReportXError(display, BadLength, (XID)count,
		requestCode, 0);
	return 0;
    }
    if (nelementsPtr != NULL) {
	*nelementsPtr = count * wordsPerItem;
    }
    return 1;
}

#endif
