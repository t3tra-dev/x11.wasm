/* Font matching, BDF metrics and multibyte text drawing. */

#ifndef X11WASM_LIBX11_BROWSER_FONTS_H
#define X11WASM_LIBX11_BROWSER_FONTS_H

#include <X11Wasm/Browser.h>
#include <wchar.h>

struct _XOC {
    Display *display;
    char *baseFontNameList;
    char *localeName;
    char *fontName;
    XFontStruct *fontStruct;
    int fontCount;
    XFontStruct **fontStructList;
    char **fontNameList;
    XFontSetExtents extents;
};

typedef enum { FontSetMb, FontSetWc, FontSetUtf8 } BrowserFontEncoding;

extern const char *const x11wasm_browserFontFallbackFamilies[];

/* Font loading, metrics and matching. */
void BrowserClearFontPath(void);
char *BrowserFirstFontName(
    const char *nameList);
int BrowserFontCharWidth(
    const XFontStruct *fontPtr);
char *BrowserFontFamilyFromName(
    const char *name);
int BrowserFontField(
    const char *name,
    int field,
    const char **startPtr,
    size_t *lengthPtr);
int BrowserFontFieldInt(
    const char *name,
    int field);
void BrowserFontMetricsForPixelSize(
    int pixelSize,
    int *charWidthPtr,
    int *ascentPtr,
    int *descentPtr);
void BrowserFontMetricsFromName(
    const char *name,
    int *pixelSizePtr,
    int *charWidthPtr,
    int *ascentPtr,
    int *descentPtr);
int BrowserFontNameListCount(
    const char *nameList);
int BrowserFontPatternHasWildcards(
    const char *pattern,
    size_t patternLength);
int BrowserFontPatternIsWildcard(
    const char *pattern,
    size_t patternLength);
int BrowserFindBdfFonts(Display *display, const char *pattern, char **names, int limit,
        XFontStruct **metrics);
void BrowserLoadBdfFont(Display *display, const char *name, X11WasmResource *font);
int BrowserBdfGlyphRun(const X11WasmResource *font, X11WasmResource *target, GC gc, GC style,
        int x, int y, const unsigned char *text, int count, int twoByte);
int BrowserBdfFontHasGlyph(const XFontStruct *metrics, unsigned int code);
XFontStruct *BrowserCopyFontMetrics(const XFontStruct *source, Font fid);
int BrowserFontPatternMatches(
    const char *pattern,
    size_t patternLength,
    const char *string);
int BrowserFontPixelSize(
    const char *name);
int BrowserFontPointSize(
    const char *name,
    int pixelSize);
X11WasmResource *BrowserFontResourceOrError(
    Display **displayPtr,
    Font font,
    unsigned char requestCode);
int BrowserFontResourceTextWidth(
    X11WasmResource *resourcePtr,
    int fallbackCharWidth,
    const char *utf8,
    int length);
int BrowserFontTextWidth(
    const XFontStruct *fontPtr,
    const char *utf8,
    int length);
int BrowserFontUnderlinePosition(
    const XFontStruct *fontPtr);
int BrowserFontUnderlineThickness(
    const XFontStruct *fontPtr);
char *BrowserFontXLFD(
    const char *name,
    int scalable);
X11WasmResource *BrowserFontableResourceOrError(
    Display **displayPtr,
    XID fontable,
    unsigned char requestCode,
    XID *resolvedId);
char *BrowserNextFontName(
    const char **cursorPtr);
void BrowserFreeBdfBitmaps(struct BrowserBdfBitmaps *bitmaps);
void BrowserSetFontProperty(
    XFontStruct *fontPtr,
    int *indexPtr,
    Atom name,
    unsigned long value);

/* Font sets and text drawing. */
void BrowserDrawUtf8ImageText(
    Display *display,
    Drawable drawable,
    XFontSet fontSet,
    GC gc,
    int x,
    int y,
    const char *utf8,
    int length);
int BrowserDrawUtf8Text(
    Display *display,
    Drawable drawable,
    GC gc,
    int x,
    int y,
    const char *utf8,
    int length,
    unsigned char requestCode);
Bool BrowserBdfDrawFontSet(XFontSet fs, BrowserFontEncoding encoding, const void *text,
        int count, Display *display, Drawable drawable, GC gc, int x, int y, Bool image);
Bool BrowserBdfExtents(XFontSet fs, BrowserFontEncoding encoding, const void *text, int count,
        int *width, int *chars, XRectangle *ink, XRectangle *logical, int capacity,
        XRectangle *inkBuffer, XRectangle *logicalBuffer);
void BrowserFontSetMetrics(
    XFontSet fontSet,
    int *ascentPtr,
    int *descentPtr);
int BrowserFontSetTextEscapement(
    XFontSet fontSet,
    const char *utf8,
    int byteCount);
int BrowserFontSetTextExtents(
    XFontSet fontSet,
    const char *utf8,
    int byteCount,
    XRectangle *overallInkReturn,
    XRectangle *overallLogicalReturn);
Status BrowserFontSetTextPerCharExtents(
    XFontSet fontSet,
    const char *utf8,
    int byteCount,
    XRectangle *inkExtentsBuffer,
    XRectangle *logicalExtentsBuffer,
    int bufferSize,
    int *numChars,
    XRectangle *overallInkReturn,
    XRectangle *overallLogicalReturn);
void BrowserSetFontSetExtents(
    XFontSetExtents *extentsPtr,
    int charWidth,
    int ascent,
    int descent);
GC BrowserImageTextStyle(GC gc, X11WasmGC *effective);

/* Text encoding and character counts. */
int BrowserUtf8DecodeOneCounted(const unsigned char *bytes, int length, unsigned int *codepoint);
int BrowserTextByteCount(
    const char *text,
    int byteCount);
int BrowserUtf8CharacterCount(
    const char *utf8,
    int length);
int BrowserUtf8CodepointLength(
    unsigned int codepoint);
unsigned int BrowserUtf8DecodeOne(
    const unsigned char **cursorPtr);
int BrowserUtf8FromCodepoint(
    unsigned int codepoint,
    char *buffer,
    int bufferLength);
char *BrowserUtf8FromLatin1String(
    const char *string,
    int count,
    int *lengthPtr);
char *BrowserUtf8FromLatin1OrUnicodeEscapes(
    const char *string,
    int count,
    int *lengthPtr);
char *BrowserUtf8FromWideString(
    const wchar_t *string);
char *BrowserUtf8FromWideStringCount(
    const wchar_t *string,
    int count,
    int *lengthPtr);
int BrowserWideCharCountFromUtf8(
    const char *utf8,
    int utf8Length);
int BrowserWideCharsFromUtf8(
    const char *utf8,
    int utf8Length,
    wchar_t *buffer,
    int wchars);
char *BrowserUtf8FromXChar2bString(
    const XChar2b *string,
    int count,
    int *lengthPtr);
int BrowserUtf8SequenceLength(
    const char *text,
    int available);
wchar_t *BrowserWideStringFromUtf8(
    const char *utf8);

#endif /* X11WASM_LIBX11_BROWSER_FONTS_H */
