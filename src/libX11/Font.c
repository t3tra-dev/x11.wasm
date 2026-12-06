#include "browser/CoreFont.h"

XFontStruct *
XLoadQueryFont(
    Display *display,
    _Xconst char *name)
{
    X11WasmResource *resourcePtr = BrowserOpenFont(display, name);
    if (!resourcePtr) return NULL;
    Font font = resourcePtr->id;
    XFontStruct *fontPtr;

    if (resourcePtr->bdfMetrics) {
        fontPtr = BrowserCopyFontMetrics(resourcePtr->bdfMetrics, font);
    } else {
        char *fontName = BrowserFontXLFD(name, 0);
        char *family = BrowserFontFamilyFromName(fontName);
        int pixels = BrowserFontPixelSize(name);
        fontPtr = BrowserAllocFontStruct(display, font, fontName, family,
                pixels, BrowserFontPointSize(name, pixels));
        ckfree(family);
        ckfree(fontName);
    }
    return fontPtr;
}

XFontStruct *
XQueryFont(
    Display *display,
    XID fontId)
{
    XID fid;
    X11WasmResource *resourcePtr = BrowserFontableResourceOrError(&display,
	    fontId, 0, &fid);
    const char *familyName = "fixed";
    int pixelSize = 14;
    int pointSize = 0;
    char *fontName;
    XFontStruct *fontPtr;

    if (fid == None) {
	return NULL;
    }
    if (resourcePtr && resourcePtr->bdfMetrics)
        return BrowserCopyFontMetrics(resourcePtr->bdfMetrics, fid);
    if (resourcePtr != NULL) {
	if (resourcePtr->fontFamily != NULL) {
	    familyName = resourcePtr->fontFamily;
	}
	if (resourcePtr->fontPixelSize > 0) {
	    pixelSize = resourcePtr->fontPixelSize;
	}
	if (resourcePtr->fontPointSize > 0) {
	    pointSize = resourcePtr->fontPointSize;
	}
    }
    fontName = BrowserFontXLFDForFamily(familyName, pixelSize);
    if (pointSize <= 0) {
	pointSize = BrowserFontPointSize(fontName, pixelSize);
    }
    fontPtr = BrowserAllocFontStruct(display, fid, fontName, familyName,
	    pixelSize, pointSize);
    ckfree(fontName);
    return fontPtr;
}

int
XFreeFont(
    Display *display,
    XFontStruct *font)
{
    if (font) {
        XUnloadFont(display, font->fid);
        BrowserFreeFontStruct(font);
    }
    return Success;
}
