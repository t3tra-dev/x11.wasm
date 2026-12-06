#include "XlibInt.h"

int
XwcTextEscapement(
    XFontSet fontSet,
    _Xconst wchar_t *text,
    int numWchars)
{
    int advance;
    if (BrowserBdfExtents(fontSet, FontSetWc, text, numWchars, &advance, NULL,
            NULL, NULL, 0, NULL, NULL))
        return advance;
    char *utf8;
    int utf8Length;
    int width;

    utf8 = BrowserUtf8FromWideStringCount(text, numWchars, &utf8Length);
    width = BrowserFontSetTextEscapement(fontSet, utf8, utf8Length);
    ckfree(utf8);
    return width;
}

int
XwcTextExtents(
    XFontSet fontSet,
    _Xconst wchar_t *text,
    int numWchars,
    XRectangle *overallInkReturn,
    XRectangle *overallLogicalReturn)
{
    int advance;
    if (BrowserBdfExtents(fontSet, FontSetWc, text, numWchars, &advance, NULL,
            overallInkReturn, overallLogicalReturn, 0, NULL, NULL))
        return advance;
    char *utf8;
    int utf8Length;
    int width;

    utf8 = BrowserUtf8FromWideStringCount(text, numWchars, &utf8Length);
    width = BrowserFontSetTextExtents(fontSet, utf8, utf8Length,
	    overallInkReturn, overallLogicalReturn);
    ckfree(utf8);
    return width;
}

Status
XwcTextPerCharExtents(
    XFontSet fontSet,
    _Xconst wchar_t *text,
    int numWchars,
    XRectangle *inkExtentsBuffer,
    XRectangle *logicalExtentsBuffer,
    int bufferSize,
    int *numChars,
    XRectangle *overallInkReturn,
    XRectangle *overallLogicalReturn)
{
    int required;
    if (BrowserBdfExtents(fontSet, FontSetWc, text, numWchars, NULL, &required,
            overallInkReturn, overallLogicalReturn, bufferSize, inkExtentsBuffer, logicalExtentsBuffer)) {
        if (numChars) *numChars = required;
        return required <= bufferSize;
    }
    char *utf8;
    int utf8Length;
    Status status;

    utf8 = BrowserUtf8FromWideStringCount(text, numWchars, &utf8Length);
    status = BrowserFontSetTextPerCharExtents(fontSet, utf8, utf8Length,
	    inkExtentsBuffer, logicalExtentsBuffer, bufferSize, numChars,
	    overallInkReturn, overallLogicalReturn);
    ckfree(utf8);
    return status;
}

void
XwcDrawString(
    Display *display,
    Drawable drawable,
    XFontSet fontSet,
    GC gc,
    int x,
    int y,
    _Xconst wchar_t *text,
    int numWchars)
{
    if (BrowserBdfDrawFontSet(fontSet, FontSetWc, text, numWchars,
            display, drawable, gc, x, y, False))
        return;
    char *utf8;
    int utf8Length;

    utf8 = BrowserUtf8FromWideStringCount(text, numWchars, &utf8Length);
    Xutf8DrawString(display, drawable, fontSet, gc, x, y, utf8, utf8Length);
    ckfree(utf8);
}

void
XwcDrawImageString(
    Display *display,
    Drawable drawable,
    XFontSet fontSet,
    GC gc,
    int x,
    int y,
    _Xconst wchar_t *text,
    int numWchars)
{
    if (BrowserBdfDrawFontSet(fontSet, FontSetWc, text, numWchars,
            display, drawable, gc, x, y, True))
        return;
    char *utf8;
    int utf8Length;

    utf8 = BrowserUtf8FromWideStringCount(text, numWchars, &utf8Length);
    Xutf8DrawImageString(display, drawable, fontSet, gc, x, y, utf8,
	    utf8Length);
    ckfree(utf8);
}

void
XwcDrawText(Display *display, Drawable drawable, GC gc, int x, int y,
        XwcTextItem *items, int count)
{
    XFontSet font = NULL;
    for (int i = 0; items && i < count; i++) {
        if (items[i].font_set) font = items[i].font_set;
        x += items[i].delta;
        XwcDrawString(display, drawable, font, gc, x, y, items[i].chars, items[i].nchars);
        x += XwcTextEscapement(font, items[i].chars, items[i].nchars);
    }
}
