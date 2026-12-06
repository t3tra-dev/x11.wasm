#include "XlibInt.h"

int XRaiseWindow(Display *display, Window window)
{
    XWindowChanges changes;

    changes.stack_mode = Above;
    return XConfigureWindow(display, window, CWStackMode, &changes);
}
