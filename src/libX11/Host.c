#include "XlibInt.h"

int
XAddHosts(
    Display *display,
    XHostAddress *hosts,
    int nhosts)
{
    int i;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    if (!BrowserValueOrError(&display, nhosts, nhosts >= 0,
	    X11_WASM_XREQ_CHANGE_HOSTS)
	    || ((nhosts > 0) && !BrowserValueOrError(&display, 0,
		    hosts != NULL, X11_WASM_XREQ_CHANGE_HOSTS))) {
	return Success;
    }
    for (i = 0; i < nhosts; i++) {
	if (!BrowserValidateHostAddress(&display, &hosts[i],
		X11_WASM_XREQ_CHANGE_HOSTS)) {
	    return Success;
	}
    }
    if (BrowserClientForDisplay(display) != NULL) {
	for (i = 0; i < nhosts; i++) {
	    BrowserRememberHostAddress(&hosts[i]);
	}
    }
    return XNoOp(display);
}

int
XAddHost(
    Display *display,
    XHostAddress *host)
{
    return XAddHosts(display, host, 1);
}

int
XRemoveHosts(
    Display *display,
    XHostAddress *hosts,
    int nhosts)
{
    int i;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    if (!BrowserValueOrError(&display, nhosts, nhosts >= 0,
	    X11_WASM_XREQ_CHANGE_HOSTS)
	    || ((nhosts > 0) && !BrowserValueOrError(&display, 0,
		    hosts != NULL, X11_WASM_XREQ_CHANGE_HOSTS))) {
	return Success;
    }
    for (i = 0; i < nhosts; i++) {
	if (!BrowserValidateHostAddress(&display, &hosts[i],
		X11_WASM_XREQ_CHANGE_HOSTS)) {
	    return Success;
	}
    }
    if (BrowserClientForDisplay(display) != NULL) {
	for (i = 0; i < nhosts; i++) {
	    BrowserForgetHostAddress(&hosts[i]);
	}
    }
    return XNoOp(display);
}

int
XRemoveHost(
    Display *display,
    XHostAddress *host)
{
    return XRemoveHosts(display, host, 1);
}
