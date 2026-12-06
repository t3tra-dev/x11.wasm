#include "XlibInt.h"

XHostAddress *
XListHosts(
    Display *display,
    int *nhosts,
    Bool *state)
{
    BrowserFlushPixmapRequests(display);
    XHostAddress *hosts;
    char *addressPtr;
    size_t addressBytes = 0;
    size_t headerBytes;
    int i;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    if (nhosts != NULL) {
	*nhosts = x11wasm_browserDisplay.hostCount;
    }
    if (state != NULL) {
	*state = x11wasm_browserDisplay.hostAccessEnabled ? True : False;
    }
    (void)XNoOp(display);
    if (x11wasm_browserDisplay.hostCount == 0) {
	return NULL;
    }
    for (i = 0; i < x11wasm_browserDisplay.hostCount; i++) {
	addressBytes += (size_t)x11wasm_browserDisplay.hosts[i].length;
    }
    headerBytes = sizeof(XHostAddress) * (size_t)x11wasm_browserDisplay.hostCount;
    hosts = (XHostAddress *)ckalloc(headerBytes + addressBytes);
    addressPtr = ((char *)hosts) + headerBytes;
    for (i = 0; i < x11wasm_browserDisplay.hostCount; i++) {
	hosts[i].family = x11wasm_browserDisplay.hosts[i].family;
	hosts[i].length = x11wasm_browserDisplay.hosts[i].length;
	if (hosts[i].length > 0) {
	    hosts[i].address = addressPtr;
	    memcpy(addressPtr, x11wasm_browserDisplay.hosts[i].address,
		    (size_t)hosts[i].length);
	    addressPtr += hosts[i].length;
	} else {
	    hosts[i].address = NULL;
	}
    }
    return hosts;
}
