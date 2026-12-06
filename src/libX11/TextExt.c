#include "browser/CoreFont.h"

int
XTextWidth(
    XFontStruct *font,
    _Xconst char *string,
    int count)
{
    char *utf8;
    int utf8Length;
    int width;

    if (font && !BrowserCanvasFontInfo(font))
        return BrowserMeasureCoreText(font, string, NULL, count, NULL, NULL, NULL, NULL);
    utf8 = BrowserUtf8FromLatin1OrUnicodeEscapes(string, count, &utf8Length);
    if (utf8 == NULL) {
	return 0;
    }
    width = BrowserFontTextWidth(font, utf8, utf8Length);
    ckfree(utf8);
    return width;
}

int
XTextExtents(
    XFontStruct *font,
    _Xconst char *string,
    int nchars,
    int *directionReturn,
    int *fontAscentReturn,
    int *fontDescentReturn,
    XCharStruct *overallReturn)
{
    if (font && !BrowserCanvasFontInfo(font)) {
        BrowserMeasureCoreText(font, string, NULL, nchars, directionReturn, fontAscentReturn,
                fontDescentReturn, overallReturn);
        return Success;
    }
    int width = XTextWidth(font, string, nchars);
    int ascent = (font != NULL) ? font->ascent : 11;
    int descent = (font != NULL) ? font->descent : 3;

    BrowserSetTextExtents(width, ascent, descent, directionReturn,
	    fontAscentReturn, fontDescentReturn, overallReturn);
    return Success;
}
