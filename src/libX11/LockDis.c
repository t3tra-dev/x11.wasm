#include "XlibInt.h"

void
XLockDisplay(
    Display *display)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserClient *client = BrowserClientForDisplay(display);
    if (client) client->lockDepth++;
}

void
XUnlockDisplay(
    Display *display)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserClient *client = BrowserClientForDisplay(display);
    if (client && client->lockDepth > 0) client->lockDepth--;
}
