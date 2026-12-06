#include "browser/Cursor.h"

Cursor
XCreateGlyphCursor(
    Display *display,
    Font sourceFont,
    Font maskFont,
    unsigned int sourceChar,
    unsigned int maskChar,
    XColor _Xconst *foreground,
    XColor _Xconst *background)
{
    X11WasmResource *resourcePtr;
    X11WasmResource *sourcePtr;
    X11WasmResource *maskPtr = NULL;

    sourcePtr = BrowserFontResourceOrError(&display, sourceFont,
	    X11_WASM_XREQ_CREATE_GLYPH_CURSOR);
    if (sourcePtr == NULL) {
	return None;
    }
    if (!BrowserCursorGlyphDefined(sourcePtr, sourceChar)) {
	(void)BrowserReportXError(display, BadValue, (XID)sourceChar,
		X11_WASM_XREQ_CREATE_GLYPH_CURSOR, 0);
	return None;
    }
    if (maskFont != None) {
	maskPtr = BrowserFontResourceOrError(&display, maskFont,
		X11_WASM_XREQ_CREATE_GLYPH_CURSOR);
	if (maskPtr == NULL) {
	    return None;
	}
	if (!BrowserCursorGlyphDefined(maskPtr, maskChar)) {
	    (void)BrowserReportXError(display, BadValue, (XID)maskChar,
		    X11_WASM_XREQ_CREATE_GLYPH_CURSOR, 0);
	    return None;
	}
    }
    resourcePtr = X11WasmCreateResource(display, X11_WASM_RESOURCE_CURSOR);
    resourcePtr->cursorShape = sourceChar;
    if ((maskFont == None) || (maskFont == sourceFont)
	    || (BrowserCursorFontResource(sourcePtr)
		    && BrowserCursorFontResource(maskPtr))) {
	BrowserStoreGlyphCursorSnapshot(resourcePtr, sourceChar,
		(maskFont == None) ? sourceChar : maskChar, foreground,
		background);
	(void)BrowserCreateGlyphCursorImage(resourcePtr, sourceChar,
		(maskFont == None) ? sourceChar : maskChar, foreground,
		background);
    }
    return (Cursor)resourcePtr->id;
}
