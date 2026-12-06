#include "browser/CoreFont.h"

int
BrowserDrawUtf8Text(
    Display *display,
    Drawable drawable,
    GC gc,
    int x,
    int y,
    const char *utf8,
    int length,
    unsigned char requestCode)
{
    X11WasmResource *resourcePtr;
    int width;

    if ((utf8 == NULL) || (length <= 0)) {
	return Success;
    }
    resourcePtr = BrowserDrawableResourceOrError(&display, drawable,
	    requestCode);
    if (resourcePtr == NULL) {
	return Success;
    }
    if (!BrowserResolveDrawableGC(&display, resourcePtr, drawable,
	    &gc, requestCode)) {
	return Success;
    }
    width = BrowserFontResourceTextWidth(
	    (gc != NULL) ? ((X11WasmGC *)gc)->font : NULL, 8,
	    utf8, length);
    BrowserApplyGCStyle(gc);
    BrowserApplyGCClip(gc, drawable);
    (void)X11WasmJsDrawText(BrowserJsXId(drawable), BrowserGCPixel(gc), x,
	    y, utf8, length);
    BrowserMarkResourceDamage(resourcePtr, x, y - 12,
	    (unsigned int)(width + 2), 16);
    return Success;
}

int
X11WasmDrawTextInContext(
    Display *display,
    Drawable drawable,
    GC gc,
    const char *source,
    int numBytes,
    int rangeStart,
    int rangeLength,
    int x,
    int y)
{
    X11WasmResource *resourcePtr;
    unsigned char requestCode = X11_WASM_XREQ_POLY_TEXT_8;

    if ((source == NULL) || (rangeStart < 0) || (rangeLength <= 0)
	    || (rangeStart > numBytes) || (rangeLength > numBytes - rangeStart)) {
	return Success;
    }
    resourcePtr = BrowserDrawableResourceOrError(&display, drawable, requestCode);
    if ((resourcePtr == NULL) || !BrowserResolveDrawableGC(&display,
	    resourcePtr, drawable, &gc, requestCode)) {
	return Success;
    }
    BrowserApplyGCStyle(gc);
    BrowserApplyGCClip(gc, drawable);
    (void)X11WasmJsDrawTextInContext(BrowserJsXId(drawable), BrowserGCPixel(gc),
	    x, y, source, numBytes, rangeStart, rangeLength);
    BrowserMarkResourceDamage(resourcePtr, 0, 0, resourcePtr->width,
	    resourcePtr->height);
    return Success;
}

/* ImageText always uses GXcopy and FillSolid. Clip and plane masks still apply. */
GC
BrowserImageTextStyle(GC gc, X11WasmGC *effective)
{
    if (!gc) return NULL;
    *effective = *(X11WasmGC *)gc;
    effective->values.function = GXcopy;
    effective->values.fill_style = FillSolid;
    return &effective->values;
}

int
BrowserDrawUtf8ImageString(
    Display *display,
    Drawable drawable,
    GC gc,
    int x,
    int y,
    const char *utf8,
    int length,
    unsigned char requestCode)
{
    X11WasmResource *resourcePtr;
    X11WasmResource *fontPtr = NULL;
    int charWidth = 8;
    int ascent = 12;
    int descent = 4;
    int width;

    if ((utf8 == NULL) || (length <= 0)) {
	return Success;
    }
    resourcePtr = BrowserDrawableResourceOrError(&display, drawable,
	    requestCode);
    if (resourcePtr == NULL) {
	return Success;
    }
    if (!BrowserResolveDrawableGC(&display, resourcePtr, drawable,
	    &gc, requestCode)) {
	return Success;
    }
    if (gc != NULL) {
	fontPtr = ((X11WasmGC *)gc)->font;
    }
    if ((fontPtr != NULL) && (fontPtr->fontPixelSize > 0)) {
	BrowserFontMetricsForPixelSize(fontPtr->fontPixelSize, &charWidth,
		&ascent, &descent);
    }
    width = BrowserFontResourceTextWidth(fontPtr, charWidth, utf8, length);
    X11WasmGC effective;
    GC style = BrowserImageTextStyle(gc, &effective);
    BrowserApplyGCStyle(style);
    BrowserApplyGCClip(gc, drawable);
    BrowserPaintStyledRectangle(resourcePtr, gc, style, gc ? gc->background : 0,
            x, y - ascent, (unsigned int)width, (unsigned int)(ascent + descent));
    (void)X11WasmJsDrawText(BrowserJsXId(drawable), BrowserGCPixel(gc), x, y,
	    utf8, length);
    BrowserMarkResourceDamage(resourcePtr, x, y - ascent,
	    (unsigned int)(width + 2), (unsigned int)(ascent + descent));
    return Success;
}

int
BrowserDrawCoreString(Display *display, Drawable drawable, GC gc, int x, int y,
        const void *text, int count, int twoByte, int image, int *advance)
{
    unsigned char request = image
            ? (twoByte ? X11_WASM_XREQ_IMAGE_TEXT_16 : X11_WASM_XREQ_IMAGE_TEXT_8)
            : (twoByte ? X11_WASM_XREQ_POLY_TEXT_16 : X11_WASM_XREQ_POLY_TEXT_8);
    if (advance) *advance = 0;
    if (!text || count <= 0) return Success;
    GC resolved = gc ? BrowserGCOrError(&display, gc, request) : NULL;
    if (gc && !resolved) return Success;
    X11WasmResource *font = resolved ? ((X11WasmGC *)resolved)->font : NULL;
    if (font && font->bdfBitmaps) {
        X11WasmResource *target = BrowserDrawableResourceOrError(&display, drawable, request);
        if (!target || !BrowserResolveDrawableGC(&display, target, drawable, &gc, request))
            return Success;
        X11WasmGC effective;
        GC style = image ? BrowserImageTextStyle(gc, &effective) : gc;
        BrowserApplyGCStyle(style);
        BrowserApplyGCClip(gc, drawable);
        if (image) {
            int width = BrowserBdfGlyphRun(font, NULL, gc, style, x, y, text, count, twoByte);
            BrowserPaintStyledRectangle(target, gc, style, gc->background,
                    width < 0 ? x + width : x, y - font->bdfMetrics->ascent,
                    abs(width), font->bdfMetrics->ascent + font->bdfMetrics->descent);
        }
        int width = BrowserBdfGlyphRun(font, target, gc, style, x, y, text, count, twoByte);
        BrowserMarkResourceDamage(target, 0, 0, target->width, target->height);
        if (advance) *advance = width;
        return Success;
    }
    int bytes;
    char *utf8 = twoByte ? BrowserUtf8FromXChar2bString(text, count, &bytes)
            : BrowserUtf8FromLatin1OrUnicodeEscapes(text, count, &bytes);
    if (!utf8) return Success;
    int result = image ? BrowserDrawUtf8ImageString(display, drawable, gc, x, y, utf8, bytes, request)
            : BrowserDrawUtf8Text(display, drawable, gc, x, y, utf8, bytes, request);
    if (advance) *advance = BrowserFontResourceTextWidth(font, 8, utf8, bytes);
    ckfree(utf8);
    return result;
}

int
BrowserDrawTextItems(Display *display, Drawable drawable, GC gc, int x, int y,
        const XTextItem *items, const XTextItem16 *items16, int count)
{
    unsigned char request = items16 ? X11_WASM_XREQ_POLY_TEXT_16 : X11_WASM_XREQ_POLY_TEXT_8;
    if ((!items && !items16) || count <= 0 ||
            !BrowserDrawableResourceOrError(&display, drawable, request)) return Success;
    GC resolved = gc ? BrowserGCOrError(&display, gc, request) : NULL;
    if (gc && !resolved) return Success;
    for (int i = 0; i < count; i++) {
        Font font = items16 ? items16[i].font : items[i].font;
        if (font != None) {
            if (!BrowserFontResourceOrError(&display, font, request)) return Success;
            if (resolved) BrowserApplyGCValues(resolved, GCFont, &(XGCValues){ .font = font });
        }
        x += items16 ? items16[i].delta : items[i].delta;
        const void *text = items16 ? (const void *)items16[i].chars : (const void *)items[i].chars;
        int length = items16 ? items16[i].nchars : items[i].nchars;
        int advance;
        int result = BrowserDrawCoreString(display, drawable, gc, x, y, text, length, !!items16, 0, &advance);
        if (result != Success) return result;
        x += advance;
    }
    return Success;
}
