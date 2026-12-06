#include "XlibInt.h"

int XSetWindowBorderPixmap(Display *display, Window window, Pixmap pixmap)
{
    XSetWindowAttributes attributes = { .border_pixmap = pixmap };
    return XChangeWindowAttributes(display, window, CWBorderPixmap, &attributes);
}
