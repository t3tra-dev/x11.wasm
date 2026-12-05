/* Core font names and metrics from BDF files indexed by fonts.dir. */
#include "XlibInt.h"
#include <strings.h>

typedef struct {
    int code;
    XCharStruct metrics, ink;
    unsigned char *bitmap;
} BdfGlyph;

typedef struct BrowserBdfBitmaps {
    BdfGlyph *glyphs;
    int count;
} BrowserBdfBitmaps;

static int
CompareGlyphs(const void *a, const void *b)
{
    return ((const BdfGlyph *)a)->code - ((const BdfGlyph *)b)->code;
}

void
BrowserFreeBdfBitmaps(BrowserBdfBitmaps *font)
{
    if (!font) return;
    for (int i = 0; i < font->count; i++) free(font->glyphs[i].bitmap);
    free(font->glyphs);
    free(font);
}


/* Keep glyph presence separate from metrics: a defined blank glyph may have
 * precisely the same zero metrics as an absent glyph. */
typedef struct {
    XFontStruct metrics;
    unsigned char defined[65536 / 8];
} BdfFont;

int
BrowserBdfFontHasGlyph(const XFontStruct *metrics, unsigned int code)
{
    const BdfFont *font = (const BdfFont *)metrics;
    return code < 65536 && (font->defined[code / 8] & (1u << (code % 8))) != 0;
}

/* Fixed terminal cells report the ink bearings while retaining their advance. */
static int
ReadInkRow(BdfGlyph *glyph, const char *line, int row)
{
    int width = glyph->metrics.rbearing - glyph->metrics.lbearing;
    int ascent = glyph->metrics.ascent - row;
    if (row >= glyph->metrics.ascent + glyph->metrics.descent ||
            strlen(line) != (size_t)((width + 7) / 8) * 2) return 0;
    for (int x = 0; x < width; x += 4) {
        int nibble = BrowserHexDigit(line[x / 4]);
        if (nibble < 0) return 0;
        if (glyph->bitmap) {
            size_t offset = (size_t)row * ((width + 7) / 8) + x / 8;
            glyph->bitmap[offset] |= nibble << ((x & 4) ? 0 : 4);
        }
        for (int bit = 0; bit < 4 && x + bit < width; bit++) {
            if (!(nibble & (8 >> bit))) continue;
            int left = glyph->metrics.lbearing + x + bit;
            if (glyph->ink.lbearing == glyph->ink.rbearing) {
                glyph->ink.lbearing = left;
                glyph->ink.rbearing = left + 1;
                glyph->ink.ascent = ascent;
            }
            if (left < glyph->ink.lbearing) glyph->ink.lbearing = left;
            if (left >= glyph->ink.rbearing) glyph->ink.rbearing = left + 1;
            glyph->ink.descent = 1 - ascent;
        }
    }
    return 1;
}

static int
SetGlyphTable(XFontStruct *font, const BdfGlyph *glyphs, int count)
{
    if (!count) return 0;
    font->min_byte1 = font->min_char_or_byte2 = 255;
    int terminal = 1;
    for (int i = 0; i < count; i++) {
        const XCharStruct *c = &glyphs[i].metrics;
        if (c->width != glyphs[0].metrics.width || c->lbearing != 0 || c->rbearing != c->width ||
                c->ascent != font->ascent || c->descent != font->descent) terminal = 0;
        unsigned row = glyphs[i].code >> 8, col = glyphs[i].code & 255;
        if (row < font->min_byte1) font->min_byte1 = row;
        if (row > font->max_byte1) font->max_byte1 = row;
        if (col < font->min_char_or_byte2) font->min_char_or_byte2 = col;
        if (col > font->max_char_or_byte2) font->max_char_or_byte2 = col;
    }
    unsigned cols = font->max_char_or_byte2 - font->min_char_or_byte2 + 1;
    unsigned slots = (font->max_byte1 - font->min_byte1 + 1) * cols;
    unsigned char *seen = ((BdfFont *)font)->defined;
    font->per_char = calloc(slots, sizeof(*font->per_char));
    if (!font->per_char) return 0;
    int haveBounds = 0, direction = 0;
    for (int i = 0; i < count; i++) {
        XCharStruct c = terminal ? glyphs[i].ink : glyphs[i].metrics;
        unsigned row = (glyphs[i].code >> 8) - font->min_byte1;
        unsigned col = (glyphs[i].code & 255) - font->min_char_or_byte2;
        unsigned code = glyphs[i].code;
        if (seen[code / 8] & (1u << (code % 8))) return 0;
        seen[code / 8] |= 1u << (code % 8);
        font->per_char[row * cols + col] = c;
        direction += (c.width > 0) - (c.width < 0);
        /* Empty, zero-advance glyphs do not contribute to the font bounds. */
        if (!c.width && c.lbearing == c.rbearing && c.ascent == -c.descent)
            continue;
        if (!haveBounds) {
            font->min_bounds = font->max_bounds = c;
            haveBounds = 1;
            continue;
        }
#define BOUND(field) do { \
    if (c.field < font->min_bounds.field) font->min_bounds.field = c.field; \
    if (c.field > font->max_bounds.field) font->max_bounds.field = c.field; \
} while (0)
        BOUND(lbearing); BOUND(rbearing); BOUND(width); BOUND(ascent); BOUND(descent);
#undef BOUND
        font->min_bounds.attributes &= c.attributes;
        font->max_bounds.attributes |= c.attributes;
    }
    font->all_chars_exist = (unsigned)count == slots;
    font->direction = direction < 0 ? FontRightToLeft : FontLeftToRight;
    return 1;
}

static int
ReadProperty(Display *display, XFontStruct *font, char *line)
{
    char *value = strpbrk(line, " \t");
    if (!value) return 0;
    *value++ = 0;
    value += strspn(value, " \t");
    XFontProp *prop = &font->properties[font->n_properties++];
    prop->name = XInternAtom(display, line, False);
    if (*value == '"') {
        size_t len = strlen(++value);
        if (!len || value[len - 1] != '"') return 0;
        value[len - 1] = 0;
        /* BDF escapes a literal quote by doubling it. */
        char *out = value;
        for (char *in = value; *in; in++) {
            *out++ = *in;
            if (*in == '"' && in[1] == '"') in++;
        }
        *out = 0;
        prop->card32 = XInternAtom(display, value, False);
    } else {
        char *end;
        long n = strtol(value, &end, 10);
        if (end == value || *end) return 0;
        prop->card32 = (unsigned long)n;
        if (!strcmp(line, "FONT_ASCENT")) font->ascent = n;
        if (!strcmp(line, "FONT_DESCENT")) font->descent = n;
        if (!strcmp(line, "DEFAULT_CHAR")) font->default_char = n;
    }
    return 1;
}

static XFontStruct *
ReadMetrics(Display *display, const char *path, BrowserBdfBitmaps **bitmaps)
{
    FILE *file = fopen(path, "r");
    if (!file) return NULL;
    XFontStruct *font = calloc(1, sizeof(BdfFont));
    BdfGlyph *glyphs = NULL, glyph = { .code = -1 };
    char *line = NULL;
    size_t capacity = 0;
    int bitmapRow = -1, properties = -1, glyphCapacity = 0, parsed = 0, count = 0, complete = 0;
    while (font && getline(&line, &capacity, file) >= 0) {
        line[strcspn(line, "\r\n")] = 0;
        if (!strncmp(line, "COMMENT ", 8)) continue;
        if (bitmapRow >= 0 && strcmp(line, "ENDCHAR")) {
            if (!ReadInkRow(&glyph, line, bitmapRow++)) break;
        } else if (!strcmp(line, "BITMAP")) {
            if (bitmaps && glyph.code >= 0 && glyph.code <= 65535) {
                size_t stride = (glyph.metrics.rbearing - glyph.metrics.lbearing + 7) / 8;
                int height = glyph.metrics.ascent + glyph.metrics.descent;
                if (glyph.bitmap) break;
                if (stride && height > 0) {
                    glyph.bitmap = calloc(height, stride);
                    if (!glyph.bitmap) break;
                }
            }
            bitmapRow = 0;
            glyph.ink.width = glyph.metrics.width;
            glyph.ink.attributes = glyph.metrics.attributes;
        } else if (!strcmp(line, "ENDPROPERTIES")) {
            if (font->n_properties != properties) break;
            properties = -1;
        } else if (properties >= 0) {
            if (font->n_properties >= properties || !ReadProperty(display, font, line)) break;
        } else if (!strncmp(line, "STARTPROPERTIES ", 16)) {
            if (font->properties || sscanf(line + 16, "%d", &properties) != 1 ||
                    properties < 0 || properties > 65535) break;
            font->properties = calloc(properties, sizeof(*font->properties));
            if (properties && !font->properties) break;
        } else if (!strncmp(line, "CHARS ", 6)) {
            if (glyphs || sscanf(line + 6, "%d", &glyphCapacity) != 1 ||
                    glyphCapacity < 1 || glyphCapacity > 65536) break;
            glyphs = calloc(glyphCapacity, sizeof(*glyphs));
            if (!glyphs) break;
        } else if (!strncmp(line, "STARTCHAR ", 10)) {
            free(glyph.bitmap);
            glyph = (BdfGlyph){ .code = -1 };
        } else if (!strncmp(line, "ENCODING ", 9)) {
            int alternate;
            int fields = sscanf(line + 9, "%d %d", &glyph.code, &alternate);
            if (fields < 1) break;
            if (fields == 2 && glyph.code == -1) glyph.code = alternate;
        } else if (!strncmp(line, "DWIDTH ", 7)) {
            int advance;
            if (sscanf(line + 7, "%d", &advance) != 1 || advance < SHRT_MIN || advance > SHRT_MAX)
                break;
            glyph.metrics.width = advance;
        } else if (!strncmp(line, "BBX ", 4)) {
            int w, h, x, y;
            if (sscanf(line + 4, "%d %d %d %d", &w, &h, &x, &y) != 4 ||
                    w < 0 || h < 0 || w > 65535 || h > 65535 ||
                    x < SHRT_MIN || x > SHRT_MAX || y <= SHRT_MIN || y > SHRT_MAX ||
                    x + w > SHRT_MAX || y + h > SHRT_MAX) break;
            glyph.metrics.lbearing = x;
            glyph.metrics.rbearing = x + w;
            glyph.metrics.descent = -y;
            glyph.metrics.ascent = h + y;
        } else if (!strncmp(line, "ATTRIBUTES ", 11)) {
            if (sscanf(line + 11, "%hx", &glyph.metrics.attributes) != 1) break;
        } else if (!strcmp(line, "ENDCHAR")) {
            if (++parsed > glyphCapacity || bitmapRow != glyph.metrics.ascent + glyph.metrics.descent) break;
            bitmapRow = -1;
            if (glyph.code < 0 || glyph.code > 65535) continue;
            glyphs[count++] = glyph;
            glyph.bitmap = NULL;
        } else if (!strcmp(line, "ENDFONT")) {
            complete = parsed == glyphCapacity && SetGlyphTable(font, glyphs, count);
            break;
        }
    }
    if (complete && bitmaps) {
        *bitmaps = malloc(sizeof(**bitmaps));
        if (*bitmaps) {
            qsort(glyphs, count, sizeof(*glyphs), CompareGlyphs);
            (*bitmaps)->glyphs = glyphs;
            (*bitmaps)->count = count;
            glyphs = NULL;
        } else {
            complete = 0;
        }
    }
    free(line);
    free(glyph.bitmap);
    if (glyphs) {
        for (int i = 0; i < count; i++) free(glyphs[i].bitmap);
        free(glyphs);
    }
    fclose(file);
    if (!complete && font) {
        XFreeFontInfo(NULL, font, 1);
        return NULL;
    }
    return font;
}

/* Search the current font path in order. Loading and listing use the same
 * names, including the spelling recorded by the font directory. */
static int
FindBdfFonts(Display *display, const char *pattern, char **names, int limit,
        XFontStruct **metrics, BrowserBdfBitmaps **bitmaps)
{
    if (!pattern || limit <= 0) return 0;
    int dirs, count = 0;
    char **paths = XGetFontPath(display, &dirs);
    for (int i = 0; i < dirs && count < limit; i++) {
        char path[PATH_MAX];
        if (snprintf(path, sizeof(path), "%s/fonts.dir", paths[i]) >= (int)sizeof(path)) continue;
        FILE *index = fopen(path, "r");
        if (!index) continue;
        char *line = NULL;
        size_t cap = 0;
        while (count < limit && getline(&line, &cap, index) >= 0) {
            char *name = strpbrk(line, " \t");
            if (!name) continue;
            *name++ = 0;
            name += strspn(name, " \t");
            name[strcspn(name, "\r\n")] = 0;
            size_t len = strlen(line);
            if (len < 5 || strcasecmp(line + len - 4, ".bdf") || strchr(line, '/') ||
                    !BrowserFontPatternMatches(pattern, strlen(pattern), name)) continue;
            if (metrics) {
                if (snprintf(path, sizeof(path), "%s/%s", paths[i], line) >= (int)sizeof(path)) continue;
                *metrics = ReadMetrics(display, path, bitmaps);
                if (!*metrics) continue;
            }
            if (names) {
                int duplicate = 0;
                for (int j = 0; j < count; j++)
                    if (!strcasecmp(names[j], name)) duplicate = 1;
                if (duplicate) continue;
                names[count] = BrowserDupString(name);
            }
            count++;
        }
        free(line);
        fclose(index);
    }
    XFreeFontPath(paths);
    return count;
}

int
BrowserFindBdfFonts(Display *display, const char *pattern, char **names, int limit,
        XFontStruct **metrics)
{
    return FindBdfFonts(display, pattern, names, limit, metrics, NULL);
}

void
BrowserLoadBdfFont(Display *display, const char *name, X11WasmResource *font)
{
    FindBdfFonts(display, name, NULL, 1, &font->bdfMetrics, &font->bdfBitmaps);
}

static const BdfGlyph *
LookupGlyph(const X11WasmResource *font, unsigned int code)
{
    const BrowserBdfBitmaps *bitmaps = font->bdfBitmaps;
    BdfGlyph key = { .code = code };
    const BdfGlyph *glyph = bsearch(&key, bitmaps->glyphs, bitmaps->count,
            sizeof(*glyph), CompareGlyphs);
    if (!glyph && code != font->bdfMetrics->default_char) {
        key.code = font->bdfMetrics->default_char;
        glyph = bsearch(&key, bitmaps->glyphs, bitmaps->count, sizeof(*glyph), CompareGlyphs);
    }
    return glyph;
}

static void
DrawGlyph(const BdfGlyph *glyph, X11WasmResource *target, GC gc, GC style, int x, int y)
{
    const XCharStruct *c = &glyph->metrics;
    if (target && glyph->bitmap) {
        int width = c->rbearing - c->lbearing;
        int stride = (width + 7) / 8;
        for (int row = 0; row < c->ascent + c->descent; row++) {
            const unsigned char *bits = glyph->bitmap + (size_t)row * stride;
            int left = 0;
            while (left < width) {
                while (left < width && !(bits[left / 8] & (0x80 >> (left % 8)))) left++;
                int right = left;
                while (right < width && (bits[right / 8] & (0x80 >> (right % 8)))) right++;
                if (right > left) {
                    BrowserPaintStyledRectangle(target, gc, style, BrowserGCPixel(gc),
                            x + c->lbearing + left, y - c->ascent + row,
                            right - left, 1);
                }
                left = right;
            }
        }
    }
}

/* Core fonts indexed by fonts.dir are available in the same client-side
 * font path to fontsets and to the individual XFontStructs they expose. */
static X11WasmResource *
FontSetStrike(XFontSet fs)
{
    X11WasmResource *font = fs && fs->fontStruct ? X11WasmFindResource(fs->fontStruct->fid) : NULL;
    return font && font->bdfBitmaps ? font : NULL;
}

typedef struct {
    const unsigned char *bytes;
    const wchar_t *wide;
    int count;
    BrowserFontEncoding encoding;
    Bool singleByte;
} FontSetText;

static FontSetText
TextIterator(XFontSet fs, BrowserFontEncoding encoding, const void *text, int count)
{
    if (!text) count = 0;
    else if (count < 0) count = encoding == FontSetWc ? (int)wcslen(text) : (int)strlen(text);
    Bool singleByte = !strcmp(fs->localeName, "C") || !strcmp(fs->localeName, "POSIX");
    return (FontSetText){text, text, count, encoding, singleByte};
}

static unsigned
NextChar(FontSetText *text)
{
    unsigned code;
    int consumed = 1;
    if (text->encoding == FontSetWc) {
        code = *text->wide++;
        /* Emscripten's libc preserves non-ASCII bytes as wide code units
         * in the C locale. wctob reverses that locale conversion. */
        if (text->singleByte && code > 255) {
            int byte = wctob(code);
            if (byte != EOF) code = byte;
        }
    } else if (text->encoding == FontSetMb && text->singleByte) {
        code = *text->bytes++;
    } else {
        consumed = BrowserUtf8DecodeOneCounted(text->bytes, text->count, &code);
        text->bytes += consumed;
    }
    text->count -= consumed;
    return code;
}

Bool
BrowserBdfExtents(XFontSet fs, BrowserFontEncoding encoding, const void *text, int count,
        int *width, int *chars, XRectangle *ink, XRectangle *logical, int capacity,
        XRectangle *inkBuffer, XRectangle *logicalBuffer)
{
    const X11WasmResource *font = FontSetStrike(fs);
    if (!font) return False;
    FontSetText cursor = TextIterator(fs, encoding, text, count);
    int x = 0, n = 0, emptyInk = 1, emptyLogical = 1;
    if (ink) *ink = (XRectangle){0};
    if (logical) *logical = (XRectangle){0};
    while (cursor.count > 0) {
        const BdfGlyph *glyph = LookupGlyph(font, NextChar(&cursor));
        int advance = glyph ? glyph->metrics.width : 0;
        if (ink || inkBuffer) {
            XRectangle extent = {0};
            if (glyph) BrowserSetRectangleBounds(&extent, x + glyph->ink.lbearing, -glyph->ink.ascent,
                    x + glyph->ink.rbearing, glyph->ink.descent);
            if (n < capacity && inkBuffer) inkBuffer[n] = extent;
            BrowserUnionRectangle(ink, &emptyInk, &extent);
        }
        if (logical || logicalBuffer) {
            XRectangle extent;
            BrowserSetRectangleBounds(&extent, advance < 0 ? x + advance : x, -fs->fontStruct->ascent,
                    advance < 0 ? x : x + advance, fs->fontStruct->descent);
            if (n < capacity && logicalBuffer) logicalBuffer[n] = extent;
            BrowserUnionRectangle(logical, &emptyLogical, &extent);
        }
        x += advance;
        n++;
    }
    if (width) *width = x;
    if (chars) *chars = n;
    return True;
}

Bool
BrowserBdfDrawFontSet(XFontSet fs, BrowserFontEncoding encoding, const void *text, int count,
        Display *display, Drawable drawable, GC gc, int x, int y, Bool image)
{
    const X11WasmResource *font = FontSetStrike(fs);
    if (!font) return False;
    FontSetText cursor = TextIterator(fs, encoding, text, count);
    if (!cursor.count) return True;
    unsigned char request = image ? X11_WASM_XREQ_IMAGE_TEXT_8 : X11_WASM_XREQ_POLY_TEXT_8;
    X11WasmResource *target = BrowserDrawableResourceOrError(&display, drawable, request);
    if (!target || !BrowserDrawableGCDepthMatchesOrError(&display, target, drawable, gc, request))
        return True;
    X11WasmGC effective;
    GC style = image ? BrowserImageTextStyle(gc, &effective) : gc;
    BrowserApplyGCStyle(style);
    BrowserApplyGCClip(gc, drawable);
    if (image) {
        int advance;
        BrowserBdfExtents(fs, encoding, text, count, &advance, NULL, NULL, NULL, 0, NULL, NULL);
        BrowserPaintStyledRectangle(target, gc, style, gc ? gc->background : 0,
                advance < 0 ? x + advance : x, y - fs->fontStruct->ascent,
                abs(advance), fs->fontStruct->ascent + fs->fontStruct->descent);
    }
    while (cursor.count > 0) {
        const BdfGlyph *glyph = LookupGlyph(font, NextChar(&cursor));
        if (!glyph) continue;
        DrawGlyph(glyph, target, gc, style, x, y);
        x += glyph->metrics.width;
    }
    BrowserMarkResourceDamage(target, 0, 0, target->width, target->height);
    return True;
}

/* Core text uses font encoding indices, including embedded zero bytes. */
int
BrowserBdfGlyphRun(const X11WasmResource *font, X11WasmResource *target, GC gc, GC style,
        int x, int y, const unsigned char *text, int count, int twoByte)
{
    int advance = 0;
    for (int i = 0; i < count; i++) {
        unsigned int code = *text++;
        if (twoByte) code = (code << 8) | *text++;
        const BdfGlyph *glyph = LookupGlyph(font, code);
        if (!glyph) continue;
        const XCharStruct *c = &glyph->metrics;
        DrawGlyph(glyph, target, gc, style, x + advance, y);
        advance += c->width;
    }
    return advance;
}

XFontStruct *
BrowserCopyFontMetrics(const XFontStruct *source, Font id)
{
    XFontStruct *font = ckalloc(sizeof(*font));
    *font = *source;
    font->fid = id;
    if (source->n_properties) {
        size_t bytes = source->n_properties * sizeof(*font->properties);
        font->properties = ckalloc(bytes);
        memcpy(font->properties, source->properties, bytes);
    } else {
        font->properties = NULL;
    }
    if (source->per_char) {
        size_t bytes = (source->max_byte1 - source->min_byte1 + 1) *
                (source->max_char_or_byte2 - source->min_char_or_byte2 + 1) * sizeof(*font->per_char);
        font->per_char = ckalloc(bytes);
        memcpy(font->per_char, source->per_char, bytes);
    }
    return font;
}
