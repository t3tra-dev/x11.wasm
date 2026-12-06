#include "XlibInt.h"

Pixmap
XCreatePixmapFromBitmapData(
    Display *display,
    Drawable drawable,
    char *data,
    unsigned int width,
    unsigned int height,
    unsigned long foreground,
    unsigned long background,
    unsigned int depth)
{
    Pixmap pixmap = XCreatePixmap(display, drawable, width, height, depth);
    XGCValues gcValues;
    XImage *imagePtr;
    GC gc;

    if ((pixmap == None) || (data == NULL)) {
	return pixmap;
    }
    memset(&gcValues, 0, sizeof(gcValues));
    gcValues.foreground = foreground;
    gcValues.background = background;
    gc = XCreateGC(display, pixmap, GCForeground | GCBackground, &gcValues);
    if (gc == NULL) {
	return pixmap;
    }
    imagePtr = XCreateImage(display, DefaultVisual(display,
	    DefaultScreen(display)), 1, XYBitmap, 0, data, width, height, 8,
	    BrowserBitmapBytesPerLine(width));
    if (imagePtr != NULL) {
	(void)XPutImage(display, pixmap, gc, imagePtr, 0, 0, 0, 0, width,
		height);
	(void)BrowserImageDestroy(imagePtr);
    }
    (void)XFreeGC(display, gc);
    return pixmap;
}
