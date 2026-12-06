#include "XlibInt.h"

int
XRestackWindows(
    Display *display,
    Window *windows,
    int nwindows)
{
    XWindowChanges changes;
    int i;

    if ((nwindows < 2) || (windows == NULL)) {
	return Success;
    }
    memset(&changes, 0, sizeof(changes));
    changes.stack_mode = Below;
    for (i = 1; i < nwindows; i++) {
	changes.sibling = windows[i - 1];
	(void)XConfigureWindow(display, windows[i], CWSibling | CWStackMode,
		&changes);
    }
    return Success;
}
