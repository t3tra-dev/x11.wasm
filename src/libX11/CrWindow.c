#include "XlibInt.h"

Window
XCreateSimpleWindow(
    Display *display,
    Window parent,
    int x,
    int y,
    unsigned int width,
    unsigned int height,
    unsigned int borderWidth,
    unsigned long border,
    unsigned long background)
{
    XSetWindowAttributes attributes;

    memset(&attributes, 0, sizeof(attributes));
    attributes.background_pixel = background;
    attributes.border_pixel = border;
    return XCreateWindow(display, parent, x, y, width, height, borderWidth,
	    CopyFromParent, InputOutput, (Visual *)CopyFromParent,
	    CWBackPixel | CWBorderPixel, &attributes);
}
