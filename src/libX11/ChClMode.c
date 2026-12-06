#include "XlibInt.h"

int
XSetCloseDownMode(
    Display *display,
    int mode)
{
    if (!BrowserValueOrError(&display, mode, mode >= DestroyAll && mode <= RetainTemporary,
            X11_WASM_XREQ_SET_CLOSE_DOWN_MODE)) return Success;
    BrowserClient *client = BrowserClientForDisplay(display);
    if (client) client->closeMode = mode;
    return XNoOp(display);
}
