#include "browser/CoreFont.h"

/* A browser font is shaped using Canvas. Xlib callers may also supply their
 * own XFontStruct, whose character table is authoritative without a server. */
static const XCharStruct *
BrowserCharMetrics(const XFontStruct *font, unsigned code)
{
    unsigned row = font->max_byte1 ? code >> 8 : 0;
    unsigned col = font->max_byte1 ? code & 255 : code;
    if (row < font->min_byte1 || row > font->max_byte1 ||
            col < font->min_char_or_byte2 || col > font->max_char_or_byte2)
        return NULL;
    if (!font->per_char) return &font->min_bounds;
    unsigned cols = font->max_char_or_byte2 - font->min_char_or_byte2 + 1;
    const XCharStruct *c = font->per_char + (row - font->min_byte1) * cols +
            (col - font->min_char_or_byte2);
    if (!c->width && !c->ascent && !c->descent && !c->lbearing && !c->rbearing)
        return NULL;
    return c;
}

static int
BrowserMetricInt(int64_t value)
{
    if (value > INT_MAX) return INT_MAX;
    if (value < INT_MIN) return INT_MIN;
    return (int)value;
}

int
BrowserMeasureCoreText(const XFontStruct *font, const char *bytes, const XChar2b *wide,
        int count, int *direction, int *ascent, int *descent, XCharStruct *overall)
{
    int64_t advance = 0, left = 0, right = 0;
    XCharStruct result = {0};
    const XCharStruct *fallback = BrowserCharMetrics(font, font->default_char);
    int haveGlyph = 0;
    for (int i = 0; (bytes || wide) && i < count; ++i) {
        unsigned code = wide ? ((unsigned)wide[i].byte1 << 8) | wide[i].byte2 :
                (unsigned char)bytes[i];
        const XCharStruct *glyph = BrowserCharMetrics(font, code);
        if (!glyph) glyph = fallback;
        if (!glyph) continue;
        if (!haveGlyph || advance + glyph->lbearing < left) left = advance + glyph->lbearing;
        if (!haveGlyph || advance + glyph->rbearing > right) right = advance + glyph->rbearing;
        if (!haveGlyph || glyph->ascent > result.ascent) result.ascent = glyph->ascent;
        if (!haveGlyph || glyph->descent > result.descent) result.descent = glyph->descent;
        advance += glyph->width;
        haveGlyph = 1;
    }
    if (direction) *direction = font->direction;
    if (ascent) *ascent = font->ascent;
    if (descent) *descent = font->descent;
    if (overall) {
        result.width = BrowserClampShort(BrowserMetricInt(advance));
        result.lbearing = BrowserClampShort(BrowserMetricInt(left));
        result.rbearing = BrowserClampShort(BrowserMetricInt(right));
        *overall = result;
    }
    return BrowserMetricInt(advance);
}

void
BrowserSetTextExtents(
    int width,
    int ascent,
    int descent,
    int *directionReturn,
    int *fontAscentReturn,
    int *fontDescentReturn,
    XCharStruct *overallReturn)
{
    if (directionReturn != NULL) {
	*directionReturn = FontLeftToRight;
    }
    if (fontAscentReturn != NULL) {
	*fontAscentReturn = ascent;
    }
    if (fontDescentReturn != NULL) {
	*fontDescentReturn = descent;
    }
    if (overallReturn != NULL) {
	memset(overallReturn, 0, sizeof(*overallReturn));
	overallReturn->lbearing = 0;
	overallReturn->rbearing = BrowserClampShort(width);
	overallReturn->width = BrowserClampShort(width);
	overallReturn->ascent = BrowserClampShort(ascent);
	overallReturn->descent = BrowserClampShort(descent);
    }
}

Status
BrowserQueryTextMetrics(Display *display, XID fontId, const char *bytes, const XChar2b *wide,
        int count, int *direction, int *ascent, int *descent, XCharStruct *overall)
{
    XID fid;
    X11WasmResource *font = BrowserFontableResourceOrError(&display, fontId,
            X11_WASM_XREQ_QUERY_TEXT_EXTENTS, &fid);
    if (fid == None) return False;
    if (font && font->bdfMetrics) {
        BrowserMeasureCoreText(font->bdfMetrics, bytes, wide, count, direction, ascent,
                descent, overall);
    } else {
        int pixels = font && font->fontPixelSize > 0 ? font->fontPixelSize : 14;
        int charWidth, fontAscent, fontDescent, length, width = 0;
        BrowserFontMetricsForPixelSize(pixels, &charWidth, &fontAscent, &fontDescent);
        char *utf8 = wide ? BrowserUtf8FromXChar2bString(wide, count, &length) :
                BrowserUtf8FromLatin1OrUnicodeEscapes(bytes, count, &length);
        if (utf8) {
            width = BrowserFontResourceTextWidth(font, charWidth, utf8, length);
            ckfree(utf8);
        }
        BrowserSetTextExtents(width, fontAscent, fontDescent, direction, ascent, descent, overall);
    }
    return True;
}
