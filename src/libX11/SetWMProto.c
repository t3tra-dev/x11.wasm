#include "browser/WMPropertyList.h"

Status
XSetWMProtocols(
    Display *display,
    Window window,
    Atom *protocols,
    int count)
{
    if (!BrowserValidatePropertyList(&display, protocols, count,
	    X11_WASM_XREQ_CHANGE_PROPERTY)) {
	return False;
    }
    (void)XChangeProperty(display, window, BrowserWmProtocolsAtom(), XA_ATOM,
	    32, PropModeReplace, (const unsigned char *)protocols, count);
    return True;
}
