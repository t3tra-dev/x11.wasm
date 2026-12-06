#include "XlibInt.h"

int
XCloseDisplay(
    Display *display)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserClient *client = BrowserClientForDisplay(display);
    if (!client || client->closing) return Success;
    if (BrowserServerGrabBlocks(display)) {
        client->closePending = True;
        return Success;
    }
    return BrowserCloseClientDisplay(client);
}
