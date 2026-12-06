#include "XlibInt.h"
#include "browser/FontSetText.h"

int
XmbTextEscapement(
    XFontSet fontSet,
    _Xconst char *text,
    int bytesText)
{
    int advance;
    if (BrowserBdfExtents(fontSet, FontSetMb, text, bytesText, &advance, NULL,
            NULL, NULL, 0, NULL, NULL))
        return advance;
    return Xutf8TextEscapement(fontSet, text, bytesText);
}

int
XmbTextExtents(
    XFontSet fontSet,
    _Xconst char *text,
    int bytesText,
    XRectangle *overallInkReturn,
    XRectangle *overallLogicalReturn)
{
    int advance;
    if (BrowserBdfExtents(fontSet, FontSetMb, text, bytesText, &advance, NULL,
            overallInkReturn, overallLogicalReturn, 0, NULL, NULL))
        return advance;
    return Xutf8TextExtents(fontSet, text, bytesText, overallInkReturn,
	    overallLogicalReturn);
}

Status
XmbTextPerCharExtents(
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
    if (BrowserBdfExtents(fontSet, FontSetMb, text, bytesText, NULL, &required,
            overallInkReturn, overallLogicalReturn, bufferSize, inkExtentsBuffer, logicalExtentsBuffer)) {
        if (numChars) *numChars = required;
        return required <= bufferSize;
    }
    return Xutf8TextPerCharExtents(fontSet, text, bytesText,
	    inkExtentsBuffer, logicalExtentsBuffer, bufferSize, numChars,
	    overallInkReturn, overallLogicalReturn);
}

void
XmbDrawString(
    Display *display,
    Drawable drawable,
    XFontSet fontSet,
    GC gc,
    int x,
    int y,
    _Xconst char *text,
    int bytesText)
{
    if (BrowserBdfDrawFontSet(fontSet, FontSetMb, text, bytesText,
            display, drawable, gc, x, y, False))
        return;
    Xutf8DrawString(display, drawable, fontSet, gc, x, y, text, bytesText);
}

void
XmbDrawImageString(
    Display *display,
    Drawable drawable,
    XFontSet fontSet,
    GC gc,
    int x,
    int y,
    _Xconst char *text,
    int bytesText)
{
    if (BrowserBdfDrawFontSet(fontSet, FontSetMb, text, bytesText,
            display, drawable, gc, x, y, True))
        return;
    Xutf8DrawImageString(display, drawable, fontSet, gc, x, y, text,
	    bytesText);
}

void
XmbDrawText(Display *display, Drawable drawable, GC gc, int x, int y,
        XmbTextItem *items, int count)
{
    BrowserDrawByteTextItems(display, drawable, gc, x, y, items, count, False);
}
