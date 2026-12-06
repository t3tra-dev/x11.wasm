#include "XlibInt.h"

int XSetWindowBorderWidth(Display *display, Window window, unsigned int width)
{
    XWindowChanges changes;

    changes.border_width = (int)width;
    return XConfigureWindow(display, window, CWBorderWidth, &changes);
}
