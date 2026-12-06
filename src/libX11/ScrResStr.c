#include "XlibInt.h"

char *
XScreenResourceString(
    Screen *screen)
{
    Display *display;
    X11WasmResource *rootPtr;
    Atom screenResourcesAtom;

    if (screen == NULL) {
	return NULL;
    }
    BrowserInitDisplay();
    display = XDisplayOfScreen(screen);
    screenResourcesAtom = XInternAtom(display, "SCREEN_RESOURCES", False);
    rootPtr = X11WasmFindResource((XID)XRootWindowOfScreen(screen));
    return BrowserCopyStringProperty(rootPtr, screenResourcesAtom);
}
