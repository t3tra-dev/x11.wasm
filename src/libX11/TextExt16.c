#include "browser/CoreFont.h"

int
XTextWidth16(
    XFontStruct *font,
    _Xconst XChar2b *string,
    int count)
{
    char *utf8;
    int length;
    int width;

    if (font && !BrowserCanvasFontInfo(font))
        return BrowserMeasureCoreText(font, NULL, string, count, NULL, NULL, NULL, NULL);
    utf8 = BrowserUtf8FromXChar2bString(string, count, &length);
    if (utf8 == NULL) {
	return 0;
    }
    width = BrowserFontTextWidth(font, utf8, length);
    ckfree(utf8);
    return width;
}

int
XTextExtents16(
    XFontStruct *font,
    _Xconst XChar2b *string,
    int nchars,
    int *directionReturn,
    int *fontAscentReturn,
    int *fontDescentReturn,
    XCharStruct *overallReturn)
{
    if (font && !BrowserCanvasFontInfo(font)) {
        BrowserMeasureCoreText(font, NULL, string, nchars, directionReturn, fontAscentReturn,
                fontDescentReturn, overallReturn);
        return Success;
    }
    int width = XTextWidth16(font, string, nchars);
    int ascent = (font != NULL) ? font->ascent : 11;
    int descent = (font != NULL) ? font->descent : 3;

    BrowserSetTextExtents(width, ascent, descent, directionReturn,
	    fontAscentReturn, fontDescentReturn, overallReturn);
    return Success;
}
