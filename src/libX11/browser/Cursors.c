#include "browser/Cursor.h"

unsigned char
BrowserCursorColorByte(
    unsigned short value)
{
    return (unsigned char)(value >> 8);
}

void
BrowserStoreCursorColors(
    X11WasmResource *cursorPtr,
    XColor _Xconst *foreground,
    XColor _Xconst *background)
{
    memset(&cursorPtr->cursorForeground, 0, sizeof(cursorPtr->cursorForeground));
    memset(&cursorPtr->cursorBackground, 0, sizeof(cursorPtr->cursorBackground));
    if (foreground != NULL) {
	cursorPtr->cursorForeground = *foreground;
    }
    if (background != NULL) {
	cursorPtr->cursorBackground = *background;
    } else {
	cursorPtr->cursorBackground.red = 0xffff;
	cursorPtr->cursorBackground.green = 0xffff;
	cursorPtr->cursorBackground.blue = 0xffff;
    }
}

static int
BrowserEnsureCursorPixmapBitmap(
    Display *display,
    X11WasmResource *pixmapPtr,
    Pixmap pixmap)
{
    XImage *imagePtr;

    if ((pixmapPtr == NULL) || (pixmapPtr->bitmapData != NULL)) {
	return pixmapPtr != NULL;
    }
    imagePtr = XGetImage(display, pixmap, 0, 0, pixmapPtr->width,
	    pixmapPtr->height, 1UL, XYPixmap);
    if (imagePtr != NULL) {
	BrowserStoreBitmapImage(pixmapPtr, imagePtr, 0, 0, 0, 0,
		pixmapPtr->width, pixmapPtr->height);
	(void)BrowserImageDestroy(imagePtr);
    }
    return pixmapPtr->bitmapData != NULL;
}

void
BrowserFreeCursorSnapshot(
    X11WasmResource *resourcePtr)
{
    if (resourcePtr == NULL) {
	return;
    }
    if (resourcePtr->cursorSourceBits != NULL) {
	ckfree(resourcePtr->cursorSourceBits);
	resourcePtr->cursorSourceBits = NULL;
    }
    if (resourcePtr->cursorMaskBits != NULL) {
	ckfree(resourcePtr->cursorMaskBits);
	resourcePtr->cursorMaskBits = NULL;
    }
    resourcePtr->cursorKind = X11_WASM_CURSOR_KIND_NONE;
    memset(&resourcePtr->cursorForeground, 0,
	    sizeof(resourcePtr->cursorForeground));
    memset(&resourcePtr->cursorBackground, 0,
	    sizeof(resourcePtr->cursorBackground));
    resourcePtr->cursorSourceChar = 0;
    resourcePtr->cursorMaskChar = 0;
    resourcePtr->cursorHotX = 0;
    resourcePtr->cursorHotY = 0;
    resourcePtr->cursorBitmapWidth = 0;
    resourcePtr->cursorBitmapHeight = 0;
    resourcePtr->cursorBitmapBytesPerLine = 0;
    resourcePtr->hasCursorImage = 0;
}

static int
BrowserCopyCursorBits(
    unsigned char **destPtr,
    const unsigned char *source,
    int bytesPerLine,
    unsigned int height)
{
    unsigned long byteCount;

    if ((destPtr == NULL) || (source == NULL) || (bytesPerLine <= 0)) {
	return 0;
    }
    byteCount = (unsigned long)bytesPerLine * (unsigned long)height;
    if ((byteCount == 0UL) || (byteCount > (unsigned long)UINT_MAX)) {
	return 0;
    }
    *destPtr = (unsigned char *)ckalloc((unsigned int)byteCount);
    memcpy(*destPtr, source, (unsigned int)byteCount);
    return 1;
}

static int
BrowserStorePixmapCursorSnapshot(
    X11WasmResource *cursorPtr,
    X11WasmResource *sourcePtr,
    X11WasmResource *maskPtr,
    XColor *foreground,
    XColor *background,
    unsigned int hotX,
    unsigned int hotY)
{
    if ((cursorPtr == NULL) || (sourcePtr == NULL) || (maskPtr == NULL)
	    || (sourcePtr->bitmapData == NULL) || (maskPtr->bitmapData == NULL)
	    || (sourcePtr->bitmapBytesPerLine <= 0)
	    || (maskPtr->bitmapBytesPerLine <= 0)) {
	return 0;
    }

    BrowserFreeCursorSnapshot(cursorPtr);
    cursorPtr->cursorKind = X11_WASM_CURSOR_KIND_PIXMAP;
    BrowserStoreCursorColors(cursorPtr, foreground, background);
    cursorPtr->cursorHotX = hotX;
    cursorPtr->cursorHotY = hotY;
    cursorPtr->cursorBitmapWidth = sourcePtr->width;
    cursorPtr->cursorBitmapHeight = sourcePtr->height;
    cursorPtr->cursorBitmapBytesPerLine = sourcePtr->bitmapBytesPerLine;
    if (!BrowserCopyCursorBits(&cursorPtr->cursorSourceBits,
	    sourcePtr->bitmapData, sourcePtr->bitmapBytesPerLine,
	    sourcePtr->height)) {
	BrowserFreeCursorSnapshot(cursorPtr);
	return 0;
    }
    if (!BrowserCopyCursorBits(&cursorPtr->cursorMaskBits, maskPtr->bitmapData,
	    maskPtr->bitmapBytesPerLine, maskPtr->height)) {
	BrowserFreeCursorSnapshot(cursorPtr);
	return 0;
    }
    return 1;
}

static int
BrowserCursorSnapshotBit(
    const unsigned char *data,
    int bytesPerLine,
    unsigned int x,
    unsigned int y)
{
    unsigned int bitOffset;

    if ((data == NULL) || (bytesPerLine <= 0)) {
	return 0;
    }
    bitOffset = y * (unsigned int)bytesPerLine * 8U + x;
    return (data[bitOffset >> 3] >> (bitOffset & 7U)) & 1U;
}

static int
BrowserCreatePixmapCursorImageFromSnapshot(
    X11WasmResource *cursorPtr)
{
    unsigned char *rgba;
    unsigned long pixelCount;
    int dataLength;
    unsigned int width;
    unsigned int height;
    unsigned int x, y;
    unsigned char fgRed, fgGreen, fgBlue;
    unsigned char bgRed, bgGreen, bgBlue;

    if ((cursorPtr == NULL)
	    || (cursorPtr->cursorKind != X11_WASM_CURSOR_KIND_PIXMAP)
	    || (cursorPtr->cursorSourceBits == NULL)
	    || (cursorPtr->cursorMaskBits == NULL)
	    || (cursorPtr->cursorBitmapWidth == 0)
	    || (cursorPtr->cursorBitmapHeight == 0)
	    || (cursorPtr->cursorBitmapBytesPerLine <= 0)) {
	return 0;
    }
    width = cursorPtr->cursorBitmapWidth;
    height = cursorPtr->cursorBitmapHeight;
    pixelCount = (unsigned long)width * (unsigned long)height;
    if (pixelCount > ((unsigned long)0x7fffffff / 4UL)) {
	return 0;
    }
    dataLength = (int)(pixelCount * 4UL);

    rgba = (unsigned char *)ckalloc((unsigned int)dataLength);
    memset(rgba, 0, (unsigned int)dataLength);
    fgRed = BrowserCursorColorByte(cursorPtr->cursorForeground.red);
    fgGreen = BrowserCursorColorByte(cursorPtr->cursorForeground.green);
    fgBlue = BrowserCursorColorByte(cursorPtr->cursorForeground.blue);
    bgRed = BrowserCursorColorByte(cursorPtr->cursorBackground.red);
    bgGreen = BrowserCursorColorByte(cursorPtr->cursorBackground.green);
    bgBlue = BrowserCursorColorByte(cursorPtr->cursorBackground.blue);

    for (y = 0; y < height; y++) {
	for (x = 0; x < width; x++) {
	    unsigned char *pixelPtr = rgba + ((y * width + x) * 4U);

	    if (!BrowserCursorSnapshotBit(cursorPtr->cursorMaskBits,
		    cursorPtr->cursorBitmapBytesPerLine, x, y)) {
		continue;
	    }
	    if (BrowserCursorSnapshotBit(cursorPtr->cursorSourceBits,
		    cursorPtr->cursorBitmapBytesPerLine, x, y)) {
		pixelPtr[0] = fgRed;
		pixelPtr[1] = fgGreen;
		pixelPtr[2] = fgBlue;
	    } else {
		pixelPtr[0] = bgRed;
		pixelPtr[1] = bgGreen;
		pixelPtr[2] = bgBlue;
	    }
	    pixelPtr[3] = 255;
	}
    }

    x = cursorPtr->cursorHotX;
    y = cursorPtr->cursorHotY;
    if (x >= width) {
	x = width - 1;
    }
    if (y >= height) {
	y = height - 1;
    }
    (void)X11WasmJsCreateCursor(BrowserJsXId(cursorPtr->id), rgba,
	    dataLength, width, height, x, y);
    cursorPtr->hasCursorImage = 1;
    ckfree(rgba);
    return 1;
}

int
BrowserCreatePixmapCursorImage(
    X11WasmResource *cursorPtr,
    Pixmap source,
    Pixmap mask,
    XColor *foreground,
    XColor *background,
    unsigned int hotX,
    unsigned int hotY)
{
    X11WasmResource *sourcePtr = BrowserFindServerResource(source);
    X11WasmResource *maskPtr;

    if ((cursorPtr == NULL) || (sourcePtr == NULL)
	    || (sourcePtr->type != X11_WASM_RESOURCE_PIXMAP)
	    || (sourcePtr->depth != 1) || (sourcePtr->width == 0)
	    || (sourcePtr->height == 0)) {
	return 0;
    }
    if (mask == None) {
	mask = source;
    }
    maskPtr = BrowserFindServerResource(mask);
    if ((maskPtr == NULL) || (maskPtr->type != X11_WASM_RESOURCE_PIXMAP)
	    || (maskPtr->depth != 1) || (maskPtr->width != sourcePtr->width)
	    || (maskPtr->height != sourcePtr->height)) {
	return 0;
    }

    if (!BrowserEnsureCursorPixmapBitmap(cursorPtr->display, sourcePtr, source)
	    || !BrowserEnsureCursorPixmapBitmap(cursorPtr->display, maskPtr,
		    mask)) {
	return 0;
    }
    if (!BrowserStorePixmapCursorSnapshot(cursorPtr, sourcePtr, maskPtr,
	    foreground, background, hotX, hotY)) {
	return 0;
    }
    return BrowserCreatePixmapCursorImageFromSnapshot(cursorPtr);
}

int
BrowserCursorColorIsDefaultBlack(
    const XColor *colorPtr)
{
    return (colorPtr != NULL) && (colorPtr->red == 0)
	    && (colorPtr->green == 0) && (colorPtr->blue == 0);
}

int
BrowserCursorColorIsDefaultWhite(
    const XColor *colorPtr)
{
    return (colorPtr != NULL) && (colorPtr->red == 0xffff)
	    && (colorPtr->green == 0xffff) && (colorPtr->blue == 0xffff);
}

int
BrowserCursorFontResource(
    X11WasmResource *resourcePtr)
{
    return (resourcePtr != NULL)
	    && (resourcePtr->type == X11_WASM_RESOURCE_FONT)
	    && (resourcePtr->fontFamily != NULL)
	    && (strcmp(resourcePtr->fontFamily, "cursor") == 0);
}

int
BrowserGlyphCursorUsesDefaultColors(
    XColor _Xconst *foreground,
    XColor _Xconst *background)
{
    return ((foreground == NULL) || BrowserCursorColorIsDefaultBlack(foreground))
	    && ((background == NULL)
		    || BrowserCursorColorIsDefaultWhite(background));
}

static void
BrowserDestroyCursorImage(
    X11WasmResource *cursorPtr)
{
    if ((cursorPtr == NULL) || !cursorPtr->hasCursorImage) {
	return;
    }
    (void)X11WasmJsDestroyResource(BrowserJsXId(cursorPtr->id));
    cursorPtr->hasCursorImage = 0;
}

int
BrowserSyntheticCursorGlyphBit(
    unsigned int glyph,
    unsigned int x,
    unsigned int y)
{
    unsigned int centerMin = 6U;
    unsigned int centerMax = 9U;

    switch (glyph) {
    case XC_watch:
	if (((y == 2U) || (y == 13U)) && (x >= 4U) && (x <= 11U)) {
	    return 1;
	}
	if (((x == 4U) || (x == 11U)) && (y >= 2U) && (y <= 13U)) {
	    return 1;
	}
	if (((x == y) || (x + y == 15U)) && (y >= 4U) && (y <= 11U)) {
	    return 1;
	}
	return (x >= centerMin) && (x <= centerMax) && (y >= centerMin)
		&& (y <= centerMax);
    case XC_xterm:
	return (x == 7U) || (x == 8U) || ((y == 1U || y == 14U)
		&& (x >= 4U) && (x <= 11U));
    case XC_left_ptr:
	return (x <= y / 2U) || ((x >= 4U) && (x <= 6U)
		&& (y >= 8U) && (y <= 13U));
    default:
	return (x == y) || (x + y == 15U) || ((x >= centerMin)
		&& (x <= centerMax) && (y >= centerMin) && (y <= centerMax));
    }
}

int
BrowserSyntheticCursorMaskBit(
    unsigned int sourceChar,
    unsigned int maskChar,
    unsigned int x,
    unsigned int y)
{
    int dx, dy;

    if (BrowserSyntheticCursorGlyphBit(sourceChar, x, y)) {
	return 1;
    }
    if (maskChar == sourceChar) {
	return 0;
    }
    for (dy = -1; dy <= 1; dy++) {
	for (dx = -1; dx <= 1; dx++) {
	    int nx = (int)x + dx;
	    int ny = (int)y + dy;

	    if ((nx < 0) || (ny < 0) || (nx >= 16) || (ny >= 16)) {
		continue;
	    }
	    if (BrowserSyntheticCursorGlyphBit(sourceChar, (unsigned int)nx,
		    (unsigned int)ny)) {
		return 1;
	    }
	}
    }
    return 0;
}

int
BrowserXCursorGlyphBit(
    const unsigned char *data,
    unsigned int offset,
    unsigned int x,
    unsigned int y)
{
    return (data[offset + (y * 2U) + (x / 8U)]
	    & (0x80U >> (x & 7U))) != 0;
}

unsigned int
BrowserXCursorGlyphHotspot(
    const unsigned char *data,
    unsigned int offset)
{
    return ((unsigned int)data[64U + offset] << 8)
	    | (unsigned int)data[65U + offset];
}

void
BrowserStoreGlyphCursorSnapshot(
    X11WasmResource *cursorPtr,
    unsigned int sourceChar,
    unsigned int maskChar,
    XColor _Xconst *foreground,
    XColor _Xconst *background)
{
    BrowserFreeCursorSnapshot(cursorPtr);
    cursorPtr->cursorKind = X11_WASM_CURSOR_KIND_GLYPH;
    cursorPtr->cursorSourceChar = sourceChar;
    cursorPtr->cursorMaskChar = maskChar;
    BrowserStoreCursorColors(cursorPtr, foreground, background);
}

int
BrowserCreateGlyphCursorImage(
    X11WasmResource *cursorPtr,
    unsigned int sourceChar,
    unsigned int maskChar,
    XColor _Xconst *foreground,
    XColor _Xconst *background)
{
    unsigned char *rgba;
    int dataLength = 16 * 16 * 4;
    unsigned int x, y;
    unsigned char fgRed, fgGreen, fgBlue;
    unsigned char bgRed, bgGreen, bgBlue;

    if (cursorPtr == NULL) {
	return 0;
    }
    if (BrowserGlyphCursorUsesDefaultColors(foreground, background)) {
	BrowserDestroyCursorImage(cursorPtr);
	return 1;
    }

    rgba = (unsigned char *)ckalloc((unsigned int)dataLength);
    memset(rgba, 0, (unsigned int)dataLength);
    fgRed = (foreground != NULL) ? BrowserCursorColorByte(foreground->red) : 0;
    fgGreen = (foreground != NULL) ? BrowserCursorColorByte(foreground->green) : 0;
    fgBlue = (foreground != NULL) ? BrowserCursorColorByte(foreground->blue) : 0;
    bgRed = (background != NULL) ? BrowserCursorColorByte(background->red) : 255;
    bgGreen = (background != NULL) ? BrowserCursorColorByte(background->green) : 255;
    bgBlue = (background != NULL) ? BrowserCursorColorByte(background->blue) : 255;

    for (y = 0; y < 16U; y++) {
	for (x = 0; x < 16U; x++) {
	    unsigned char *pixelPtr = rgba + ((y * 16U + x) * 4U);

	    if (!BrowserSyntheticCursorMaskBit(sourceChar, maskChar, x, y)) {
		continue;
	    }
	    if (BrowserSyntheticCursorGlyphBit(sourceChar, x, y)) {
		pixelPtr[0] = fgRed;
		pixelPtr[1] = fgGreen;
		pixelPtr[2] = fgBlue;
	    } else {
		pixelPtr[0] = bgRed;
		pixelPtr[1] = bgGreen;
		pixelPtr[2] = bgBlue;
	    }
	    pixelPtr[3] = 255;
	}
    }

    (void)X11WasmJsCreateCursor(BrowserJsXId(cursorPtr->id), rgba,
	    dataLength, 16U, 16U, 7U, 7U);
    cursorPtr->hasCursorImage = 1;
    ckfree(rgba);
    return 1;
}

int
BrowserRecreateCursorImage(
    X11WasmResource *cursorPtr)
{
    if ((cursorPtr == NULL)
	    || (cursorPtr->type != X11_WASM_RESOURCE_CURSOR)) {
	return 0;
    }
    switch (cursorPtr->cursorKind) {
    case X11_WASM_CURSOR_KIND_PIXMAP:
	return BrowserCreatePixmapCursorImageFromSnapshot(cursorPtr);
    case X11_WASM_CURSOR_KIND_GLYPH:
	return BrowserCreateGlyphCursorImage(cursorPtr,
		cursorPtr->cursorSourceChar, cursorPtr->cursorMaskChar,
		&cursorPtr->cursorForeground, &cursorPtr->cursorBackground);
    default:
	return 1;
    }
}

int
BrowserCursorGlyphDefined(X11WasmResource *font, unsigned int code)
{
    if (font->bdfMetrics)
        return BrowserBdfFontHasGlyph(font->bdfMetrics, code);
    if (BrowserCursorFontResource(font))
        return code < XC_num_glyphs;
    /* BrowserAllocFontStruct exposes byte values 0 through 255. */
    return code <= 255;
}
