#include "browser/WMSizeHints.h"

int
BrowserDecodeSizeHintsProperty(
    const unsigned char *data,
    unsigned long nitems,
    XSizeHints *hintsReturn,
    long *suppliedReturn)
{
    unsigned long copyItems;
    unsigned long copyBytes;
    long supplied = X11_WASM_OLD_SIZE_HINTS_SUPPLIED;

    if (hintsReturn != NULL) {
	memset(hintsReturn, 0, sizeof(*hintsReturn));
    }
    if (suppliedReturn != NULL) {
	*suppliedReturn = 0;
    }
    if ((data == NULL) || (hintsReturn == NULL)
	    || (nitems < X11_WASM_OLD_SIZE_HINTS_ELEMENTS)) {
	return 0;
    }

    copyItems = (nitems < X11_WASM_SIZE_HINTS_ELEMENTS)
	    ? nitems : X11_WASM_SIZE_HINTS_ELEMENTS;
    copyBytes = copyItems * 4UL;
    memcpy(hintsReturn, data, (size_t)copyBytes);
    if (nitems >= X11_WASM_SIZE_HINTS_ELEMENTS) {
	supplied = X11_WASM_SIZE_HINTS_SUPPLIED;
    }
    hintsReturn->flags &= supplied;
    if (suppliedReturn != NULL) {
	*suppliedReturn = supplied;
    }
    return 1;
}
