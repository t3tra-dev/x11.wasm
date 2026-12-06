#include "XlibInt.h"
#include "browser/FontSetText.h"

int
Xutf8TextEscapement(
    XFontSet fontSet,
    _Xconst char *text,
    int bytesText)
{
    int advance;
    if (BrowserBdfExtents(fontSet, FontSetUtf8, text, bytesText, &advance, NULL,
            NULL, NULL, 0, NULL, NULL))
        return advance;
    return BrowserFontSetTextEscapement(fontSet, text, bytesText);
}

int
Xutf8TextExtents(
    XFontSet fontSet,
    _Xconst char *text,
    int bytesText,
    XRectangle *overallInkReturn,
    XRectangle *overallLogicalReturn)
{
    int advance;
    if (BrowserBdfExtents(fontSet, FontSetUtf8, text, bytesText, &advance, NULL,
            overallInkReturn, overallLogicalReturn, 0, NULL, NULL))
        return advance;
    return BrowserFontSetTextExtents(fontSet, text, bytesText,
	    overallInkReturn, overallLogicalReturn);
}

Status
Xutf8TextPerCharExtents(
    XFontSet fontSet,
    _Xconst char *text,
    int bytesText,
    XRectangle *inkExtentsBuffer,
    XRectangle *logicalExtentsBuffer,
    int bufferSize,
    int *numChars,
    XRectangle *overallInkReturn,
    XRectangle *overallLogicalReturn)
{
    int required;
    if (BrowserBdfExtents(fontSet, FontSetUtf8, text, bytesText, NULL, &required,
            overallInkReturn, overallLogicalReturn, bufferSize, inkExtentsBuffer, logicalExtentsBuffer)) {
        if (numChars) *numChars = required;
        return required <= bufferSize;
    }
    return BrowserFontSetTextPerCharExtents(fontSet, text, bytesText,
	    inkExtentsBuffer, logicalExtentsBuffer, bufferSize, numChars,
	    overallInkReturn, overallLogicalReturn);
}

void
Xutf8DrawString(
    Display *display,
    Drawable drawable,
    XFontSet fontSet,
    GC gc,
    int x,
    int y,
    _Xconst char *text,
    int bytesText)
{
    if (BrowserBdfDrawFontSet(fontSet, FontSetUtf8, text, bytesText,
            display, drawable, gc, x, y, False))
        return;
    int length = BrowserTextByteCount(text, bytesText);

    (void)BrowserDrawUtf8Text(display, drawable, gc, x, y, text, length,
	    X11_WASM_XREQ_POLY_TEXT_8);
}

void
Xutf8DrawImageString(
    Display *display,
    Drawable drawable,
    XFontSet fontSet,
    GC gc,
    int x,
    int y,
    _Xconst char *text,
    int bytesText)
{
    if (BrowserBdfDrawFontSet(fontSet, FontSetUtf8, text, bytesText,
            display, drawable, gc, x, y, True))
        return;
    int length = BrowserTextByteCount(text, bytesText);

    BrowserDrawUtf8ImageText(display, drawable, fontSet, gc, x, y, text,
	    length);
}

void
Xutf8DrawText(Display *display, Drawable drawable, GC gc, int x, int y,
        XmbTextItem *items, int count)
{
    BrowserDrawByteTextItems(display, drawable, gc, x, y, items, count, True);
}
