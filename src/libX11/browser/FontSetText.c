#include "XlibInt.h"
#include "browser/FontSetText.h"

void
BrowserFontSetMetrics(
    XFontSet fontSet,
    int *ascentPtr,
    int *descentPtr)
{
    int ascent = 11;
    int descent = 3;

    if ((fontSet != NULL) && (fontSet->fontStruct != NULL)) {
	ascent = fontSet->fontStruct->ascent;
	descent = fontSet->fontStruct->descent;
    } else if (fontSet != NULL) {
	XRectangle *logicalPtr = &fontSet->extents.max_logical_extent;

	if (logicalPtr->height > 0) {
	    ascent = -logicalPtr->y;
	    descent = (int)logicalPtr->height - ascent;
	}
    }
    if (ascentPtr != NULL) {
	*ascentPtr = (ascent > 0) ? ascent : 11;
    }
    if (descentPtr != NULL) {
	*descentPtr = (descent > 0) ? descent : 3;
    }
}

int
BrowserFontSetTextEscapement(
    XFontSet fontSet,
    const char *utf8,
    int byteCount)
{
    int length = BrowserTextByteCount(utf8, byteCount);

    if (length <= 0) {
	return 0;
    }
    return BrowserFontTextWidth(
	    (fontSet != NULL) ? fontSet->fontStruct : NULL, utf8, length);
}

int
BrowserFontSetTextExtents(
    XFontSet fontSet,
    const char *utf8,
    int byteCount,
    XRectangle *overallInkReturn,
    XRectangle *overallLogicalReturn)
{
    int length = BrowserTextByteCount(utf8, byteCount);
    int width = BrowserFontSetTextEscapement(fontSet, utf8, length);
    int ascent;
    int descent;
    unsigned short rectWidth;
    unsigned short rectHeight;

    BrowserFontSetMetrics(fontSet, &ascent, &descent);
    rectWidth = BrowserClampUShort((unsigned int)width);
    rectHeight = BrowserClampUShort((unsigned int)(ascent + descent));
    if (overallInkReturn != NULL) {
	overallInkReturn->x = 0;
	overallInkReturn->y = BrowserClampShort(-ascent);
	overallInkReturn->width = rectWidth;
	overallInkReturn->height = rectHeight;
    }
    if (overallLogicalReturn != NULL) {
	overallLogicalReturn->x = 0;
	overallLogicalReturn->y = BrowserClampShort(-ascent);
	overallLogicalReturn->width = rectWidth;
	overallLogicalReturn->height = rectHeight;
    }
    return width;
}

Status
BrowserFontSetTextPerCharExtents(
    XFontSet fontSet,
    const char *utf8,
    int byteCount,
    XRectangle *inkExtentsBuffer,
    XRectangle *logicalExtentsBuffer,
    int bufferSize,
    int *numChars,
    XRectangle *overallInkReturn,
    XRectangle *overallLogicalReturn)
{
    int length = BrowserTextByteCount(utf8, byteCount);
    int totalChars = BrowserUtf8CharacterCount(utf8, length);
    int ascent;
    int descent;
    int offset = 0;
    int x = 0;
    int i;

    if (numChars != NULL) {
	*numChars = totalChars;
    }
    (void)BrowserFontSetTextExtents(fontSet, utf8, length,
	    overallInkReturn, overallLogicalReturn);
    BrowserFontSetMetrics(fontSet, &ascent, &descent);
    for (i = 0; (i < totalChars) && (i < bufferSize); i++) {
	int charLength = BrowserUtf8SequenceLength(utf8 + offset,
		length - offset);
	int width = BrowserFontSetTextEscapement(fontSet, utf8 + offset,
		charLength);
	XRectangle rect;

	rect.x = BrowserClampShort(x);
	rect.y = BrowserClampShort(-ascent);
	rect.width = BrowserClampUShort((unsigned int)width);
	rect.height = BrowserClampUShort((unsigned int)(ascent + descent));
	if (inkExtentsBuffer != NULL) {
	    inkExtentsBuffer[i] = rect;
	}
	if (logicalExtentsBuffer != NULL) {
	    logicalExtentsBuffer[i] = rect;
	}
	x += width;
	offset += charLength;
    }
    return (bufferSize >= totalChars) ? True : False;
}

void
BrowserDrawUtf8ImageText(
    Display *display,
    Drawable drawable,
    XFontSet fontSet,
    GC gc,
    int x,
    int y,
    const char *utf8,
    int length)
{
    X11WasmResource *resourcePtr;
    int width;
    int ascent;
    int descent;

    if ((utf8 == NULL) || (length <= 0)) {
	return;
    }
    resourcePtr = BrowserDrawableResourceOrError(&display, drawable,
	    X11_WASM_XREQ_POLY_TEXT_8);
    if (resourcePtr == NULL) {
	return;
    }
    if (!BrowserResolveDrawableGC(&display, resourcePtr, drawable,
	    &gc, X11_WASM_XREQ_POLY_TEXT_8)) {
	return;
    }
    width = BrowserFontSetTextEscapement(fontSet, utf8, length);
    BrowserFontSetMetrics(fontSet, &ascent, &descent);
    BrowserApplyGCStyle(gc);
    BrowserApplyGCClip(gc, drawable);
    (void)X11WasmJsDrawRectangle(BrowserJsXId(drawable),
	    (gc != NULL) ? gc->background : 0, x, y - ascent,
	    (unsigned int)width, (unsigned int)(ascent + descent), 1);
    (void)X11WasmJsDrawText(BrowserJsXId(drawable), BrowserGCPixel(gc), x,
	    y, utf8, length);
    BrowserMarkResourceDamage(resourcePtr, x, y - ascent,
	    (unsigned int)(width + 2), (unsigned int)(ascent + descent));
}

void
BrowserDrawByteTextItems(Display *display, Drawable drawable, GC gc, int x, int y,
        XmbTextItem *items, int count, Bool utf8)
{
    XFontSet font = NULL;
    for (int i = 0; items && i < count; i++) {
        if (items[i].font_set) font = items[i].font_set;
        x += items[i].delta;
        if (utf8) {
            Xutf8DrawString(display, drawable, font, gc, x, y, items[i].chars, items[i].nchars);
            x += Xutf8TextEscapement(font, items[i].chars, items[i].nchars);
        } else {
            XmbDrawString(display, drawable, font, gc, x, y, items[i].chars, items[i].nchars);
            x += XmbTextEscapement(font, items[i].chars, items[i].nchars);
        }
    }
}
