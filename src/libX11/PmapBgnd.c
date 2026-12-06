#include "XlibInt.h"

int XSetWindowBackgroundPixmap(Display *display, Window window, Pixmap pixmap)
{
    XSetWindowAttributes attributes = { .background_pixmap = pixmap };
    return XChangeWindowAttributes(display, window, CWBackPixmap, &attributes);
}
