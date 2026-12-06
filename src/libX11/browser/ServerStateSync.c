#include "XlibInt.h"

void
BrowserSyncHostAccessControl(void)
{
    X11WasmDString hosts;
    int i;

    X11WasmDStringInit(&hosts);
    for (i = 0; i < x11wasm_browserDisplay.hostCount; i++) {
	X11WasmHostEntry *hostPtr = &x11wasm_browserDisplay.hosts[i];
	char prefix[64];
	int j;

	if (i > 0) {
	    X11WasmDStringAppend(&hosts, ";", 1);
	}
	snprintf(prefix, sizeof(prefix), "%d:%d:", hostPtr->family,
		hostPtr->length);
	X11WasmDStringAppend(&hosts, prefix, -1);
	for (j = 0; (hostPtr->address != NULL) && (j < hostPtr->length); j++) {
	    BrowserDStringAppendHexByte(&hosts,
		    (unsigned char)hostPtr->address[j]);
	}
    }
    (void)X11WasmJsSetHostAccessControl(x11wasm_browserDisplay.hostAccessEnabled,
	    X11WasmDStringValue(&hosts), X11WasmDStringLength(&hosts),
	    x11wasm_browserDisplay.hostCount);
    X11WasmDStringFree(&hosts);
}

void
BrowserSyncServerGrabState(void)
{
    (void)X11WasmJsSetServerGrabState(x11wasm_browserDisplay.serverGrabDepth);
}

unsigned int
BrowserJsXId(
    XID xid)
{
    return (unsigned int)xid;
}
