#include "XlibInt.h"

Pixmap
XCreateBitmapFromData(
    Display *display,
    Drawable drawable,
    _Xconst char *data,
    unsigned int width,
    unsigned int height)
{
    Pixmap pixmap = XCreatePixmap(display, drawable, width, height, 1);
    XImage *imagePtr;

    if ((pixmap == None) || (data == NULL)) {
	return pixmap;
    }
    imagePtr = XCreateImage(display, DefaultVisual(display,
	    DefaultScreen(display)), 1, XYBitmap, 0, (char *)data, width,
	    height, 8, BrowserBitmapBytesPerLine(width));
    if (imagePtr == NULL) {
	return pixmap;
    }
    (void)XPutImage(display, pixmap, NULL, imagePtr, 0, 0, 0, 0, width,
	    height);
    (void)BrowserImageDestroy(imagePtr);
    return pixmap;
}
