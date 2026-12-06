#include "XlibInt.h"

int XSetWindowColormap(Display *display, Window window, Colormap colormap)
{
    XSetWindowAttributes atts = { .colormap = colormap };
    return XChangeWindowAttributes(display, window, CWColormap, &atts);
}
