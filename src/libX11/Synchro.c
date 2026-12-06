#include "XlibInt.h"

XAfterFunction
XSetAfterFunction(
    Display *display,
    XAfterFunction procedure)
{
    XAfterFunction oldAfterFunction = NULL;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    BrowserClient *client = BrowserClientForDisplay(display);
    if (client) {
        oldAfterFunction = client->afterFunction;
        client->afterFunction = procedure;
        client->synchronize = procedure == BrowserSynchronizedAfterFunction;
        BrowserSyncSynchronizeState(display);
    }
    return oldAfterFunction;
}

XAfterFunction
XSynchronize(
    Display *display,
    Bool onoff)
{
    XAfterFunction oldAfterFunction;

    oldAfterFunction = XSetAfterFunction(display,
	    onoff ? BrowserSynchronizedAfterFunction : NULL);
    (void)XNoOp(display);
    return oldAfterFunction;
}
