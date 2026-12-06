#include "browser/CoreFont.h"

char *
BrowserFontXLFDForFamily(
    const char *family,
    int pixelSize)
{
    char buffer[256];

    if ((family == NULL) || (family[0] == '\0')) {
	family = "fixed";
    }
    if (pixelSize <= 0) {
	pixelSize = 14;
    }
    snprintf(buffer, sizeof(buffer),
	    "-browser-%.80s-medium-r-normal--%d-0-0-0-p-0-iso8859-1",
	    family, pixelSize);
    return BrowserDupString(buffer);
}

static int
FreeCanvasFontData(XExtData *extension)
{
    /* The family is stored in the extension node itself. */
    (void)extension;
    return 0;
}

const BrowserCanvasFont *
BrowserCanvasFontInfo(const XFontStruct *font)
{
    for (XExtData *ext = font ? font->ext_data : NULL; ext; ext = ext->next) {
        if (ext->free_private == FreeCanvasFontData) return (const BrowserCanvasFont *)ext;
    }
    return NULL;
}

static int
BrowserCanvasTextWidth(int pixels, const char *family, int fallbackCharWidth,
        const char *utf8, int length)
{
    if (!utf8 || length <= 0) return 0;
    int measured = X11WasmJsMeasureText(pixels, family, utf8, length);
    if (measured >= 0) return measured;
    int width = fallbackCharWidth > 0 ? fallbackCharWidth : 8;
    return length > INT_MAX / width ? INT_MAX : length * width;
}

int
BrowserFontResourceTextWidth(X11WasmResource *resource, int fallbackCharWidth,
        const char *utf8, int length)
{
    int pixels = 14;
    const char *family = "sans-serif";
    if (resource && resource->type == X11_WASM_RESOURCE_FONT) {
        if (resource->fontPixelSize > 0) pixels = resource->fontPixelSize;
        if (resource->fontFamily) family = resource->fontFamily;
    }
    return BrowserCanvasTextWidth(pixels, family, fallbackCharWidth, utf8, length);
}

int
BrowserFontTextWidth(const XFontStruct *font, const char *utf8, int length)
{
    const BrowserCanvasFont *canvas = BrowserCanvasFontInfo(font);
    return BrowserCanvasTextWidth(canvas ? canvas->pixels : 14,
            canvas ? canvas->family : "sans-serif", BrowserFontCharWidth(font), utf8, length);
}

XFontStruct *
BrowserAllocFontStruct(
    Display *display,
    Font fid,
    const char *fontName,
    const char *familyName,
    int pixelSize,
    int pointSize)
{
    XFontStruct *fontPtr = (XFontStruct *)ckalloc(sizeof(XFontStruct));
    XCharStruct *perCharPtr;
    int charWidth;
    int minWidth = 0;
    int maxWidth = 0;
    int ascent;
    int descent;
    int propIndex = 0;
    int i;

    BrowserFontMetricsForPixelSize(pixelSize, &charWidth, &ascent, &descent);
    memset(fontPtr, 0, sizeof(XFontStruct));
    size_t familyBytes = strlen(familyName) + 1;
    BrowserCanvasFont *canvas = ckalloc(sizeof(*canvas) + familyBytes);
    canvas->extension = (XExtData){ .number = -1, .free_private = FreeCanvasFontData };
    canvas->pixels = pixelSize;
    memcpy(canvas->family, familyName, familyBytes);
    fontPtr->ext_data = &canvas->extension;
    fontPtr->fid = fid;
    fontPtr->direction = FontLeftToRight;
    fontPtr->min_char_or_byte2 = 0;
    fontPtr->max_char_or_byte2 = 255;
    fontPtr->all_chars_exist = True;
    fontPtr->default_char = '?';
    perCharPtr = (XCharStruct *)ckalloc(sizeof(XCharStruct) * 256);
    memset(perCharPtr, 0, sizeof(XCharStruct) * 256);
    for (i = 0; i < 256; i++) {
	char utf8[2];
	int measured = 0;
	int width;

	if ((i >= 32) && (i < 127)) {
	    utf8[0] = (char)i;
	    utf8[1] = '\0';
	    measured = X11WasmJsMeasureText(pixelSize, familyName, utf8, 1);
	}
	width = (measured > 0) ? measured : charWidth;
	perCharPtr[i].width = BrowserClampShort(width);
	perCharPtr[i].rbearing = BrowserClampShort(width);
	perCharPtr[i].ascent = BrowserClampShort(ascent);
	perCharPtr[i].descent = BrowserClampShort(descent);
	if ((minWidth == 0) || (width < minWidth)) {
	    minWidth = width;
	}
	if (width > maxWidth) {
	    maxWidth = width;
	}
    }
    if (minWidth <= 0) {
	minWidth = charWidth;
    }
    if (maxWidth <= 0) {
	maxWidth = charWidth;
    }
    fontPtr->per_char = perCharPtr;
    fontPtr->min_bounds.width = BrowserClampShort(minWidth);
    fontPtr->max_bounds.width = BrowserClampShort(maxWidth);
    fontPtr->min_bounds.rbearing = BrowserClampShort(minWidth);
    fontPtr->max_bounds.rbearing = BrowserClampShort(maxWidth);
    fontPtr->min_bounds.ascent = BrowserClampShort(ascent);
    fontPtr->max_bounds.ascent = BrowserClampShort(ascent);
    fontPtr->min_bounds.descent = BrowserClampShort(descent);
    fontPtr->max_bounds.descent = BrowserClampShort(descent);
    fontPtr->ascent = ascent;
    fontPtr->descent = descent;
    fontPtr->n_properties = 10;
    fontPtr->properties = (XFontProp *)ckalloc(sizeof(XFontProp)
	    * (size_t)fontPtr->n_properties);
    BrowserSetFontProperty(fontPtr, &propIndex, XA_FONT,
	    XInternAtom(display, fontName, False));
    BrowserSetFontProperty(fontPtr, &propIndex, XA_FONT_NAME,
	    fontPtr->properties[0].card32);
    BrowserSetFontProperty(fontPtr, &propIndex, XA_FAMILY_NAME,
	    XInternAtom(display, familyName, False));
    BrowserSetFontProperty(fontPtr, &propIndex,
	    XInternAtom(display, "PIXEL_SIZE", False), (unsigned long)pixelSize);
    BrowserSetFontProperty(fontPtr, &propIndex, XA_POINT_SIZE,
	    (unsigned long)pointSize);
    BrowserSetFontProperty(fontPtr, &propIndex, XA_RESOLUTION, 96UL);
    BrowserSetFontProperty(fontPtr, &propIndex, XA_UNDERLINE_POSITION,
	    (unsigned long)BrowserFontUnderlinePosition(fontPtr));
    BrowserSetFontProperty(fontPtr, &propIndex, XA_UNDERLINE_THICKNESS,
	    (unsigned long)BrowserFontUnderlineThickness(fontPtr));
    BrowserSetFontProperty(fontPtr, &propIndex, XA_QUAD_WIDTH,
	    (unsigned long)charWidth);
    BrowserSetFontProperty(fontPtr, &propIndex, XA_CAP_HEIGHT,
	    (unsigned long)ascent);
    fontPtr->n_properties = propIndex;
    return fontPtr;
}

void
BrowserFreeFontStruct(
    XFontStruct *fontPtr)
{
    XFreeFontInfo(NULL, fontPtr, 1);
}

const char *const BrowserDefaultFontPath[] = {
    "/browser/fonts"
};

char **
BrowserCopyStringList(
    const char *const *source,
    int count)
{
    char **copy;
    int i;

    if (count <= 0) {
	return NULL;
    }
    copy = (char **)ckalloc(sizeof(char *) * (size_t)(count + 1));
    for (i = 0; i < count; i++) {
	copy[i] = BrowserDupString((source[i] != NULL) ? source[i] : "");
    }
    copy[count] = NULL;
    return copy;
}

void
BrowserClearFontPath(void)
{
    int i;

    if (x11wasm_browserDisplay.fontPath != NULL) {
	for (i = 0; i < x11wasm_browserDisplay.fontPathCount; i++) {
	    if (x11wasm_browserDisplay.fontPath[i] != NULL) {
		ckfree(x11wasm_browserDisplay.fontPath[i]);
	    }
	}
	ckfree(x11wasm_browserDisplay.fontPath);
    }
    x11wasm_browserDisplay.fontPathSet = 0;
    x11wasm_browserDisplay.fontPathCount = 0;
    x11wasm_browserDisplay.fontPath = NULL;
}

int
BrowserIsSystemFontDirectory(const char *path)
{
    if (!path) return 0;
    size_t len = strlen(BrowserDefaultFontPath[0]);
    return !strncmp(path, BrowserDefaultFontPath[0], len) &&
            path[len + strspn(path + len, "/")] == '\0';
}

int
BrowserHasSystemFontPath(void)
{
    if (!x11wasm_browserDisplay.fontPathSet) return 1;
    for (int i = 0; i < x11wasm_browserDisplay.fontPathCount; ++i) {
        if (BrowserIsSystemFontDirectory(x11wasm_browserDisplay.fontPath[i]))
            return 1;
    }
    return 0;
}

X11WasmResource *
BrowserOpenFont(Display *display, const char *name)
{
    BrowserFlushPixmapRequests(display);
    if (!name || !*name) return NULL;
    X11WasmResource *font = X11WasmCreateResource(display, X11_WASM_RESOURCE_FONT);
    if (!font) return NULL;
    BrowserLoadBdfFont(display, name, font);
    if (!font->bdfMetrics && !BrowserHasSystemFontPath()) {
        X11WasmDeleteResource(font->id);
        return NULL;
    }
    font->fontFamily = BrowserFontFamilyFromName(name);
    font->fontPixelSize = BrowserFontPixelSize(name);
    font->fontPointSize = BrowserFontPointSize(name, font->fontPixelSize);
    return font;
}

Bool
XGetFontProperty(
    XFontStruct *font,
    Atom atom,
    unsigned long *valueReturn)
{
    int i;

    if ((font == NULL) || (valueReturn == NULL)) {
	return False;
    }
    for (i = 0; i < font->n_properties; i++) {
	if (font->properties[i].name == atom) {
	    *valueReturn = font->properties[i].card32;
	    return True;
	}
    }
    return False;
}
int
X11WasmTextRunWidths(
    XFontStruct *font,
    const char *source,
    int numBytes,
    int *widths)
{
    const BrowserCanvasFont *canvas = BrowserCanvasFontInfo(font);
    if (!canvas || !source || numBytes < 0 || !widths) return -1;
    return X11WasmJsTextRunWidths(canvas->pixels, canvas->family, source, numBytes, widths);
}
