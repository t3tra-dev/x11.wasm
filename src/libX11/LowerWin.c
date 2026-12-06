#include "XlibInt.h"

int XLowerWindow(Display *display, Window window)
{
    XWindowChanges changes;

    changes.stack_mode = Below;
    return XConfigureWindow(display, window, CWStackMode, &changes);
}
