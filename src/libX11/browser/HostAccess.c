#include "XlibInt.h"

void
BrowserClearHostAccessList(void)
{
    int i;

    for (i = 0; i < x11wasm_browserDisplay.hostCount; i++) {
	if (x11wasm_browserDisplay.hosts[i].address != NULL) {
	    ckfree(x11wasm_browserDisplay.hosts[i].address);
	}
    }
    if (x11wasm_browserDisplay.hosts != NULL) {
	ckfree(x11wasm_browserDisplay.hosts);
    }
    x11wasm_browserDisplay.hosts = NULL;
    x11wasm_browserDisplay.hostCount = 0;
}

void
BrowserResetHostAccessControl(void)
{
    BrowserClearHostAccessList();
    x11wasm_browserDisplay.hostAccessEnabled = True;
    BrowserSyncHostAccessControl();
}

int
BrowserHostFamilyIsValid(
    int family)
{
    return (family == FamilyInternet) || (family == FamilyInternet6)
	    || (family == FamilyDECnet) || (family == FamilyChaos)
	    || (family == FamilyServerInterpreted);
}

int
BrowserValidateHostAddress(
    Display **displayPtr,
    XHostAddress *hostPtr,
    unsigned char requestCode)
{
    if (hostPtr == NULL) {
	return BrowserValueOrError(displayPtr, 0, 0, requestCode);
    }
    if (!BrowserHostFamilyIsValid(hostPtr->family)) {
	return BrowserValueOrError(displayPtr, hostPtr->family, 0,
		requestCode);
    }
    if (hostPtr->length < 0
            || (hostPtr->family == FamilyInternet && hostPtr->length != 4)
            || (hostPtr->family == FamilyInternet6 && hostPtr->length != 16)) {
	return BrowserValueOrError(displayPtr, hostPtr->length, 0,
		requestCode);
    }
    if ((hostPtr->length > 0) && (hostPtr->address == NULL)) {
	return BrowserValueOrError(displayPtr, 0, 0, requestCode);
    }
    return 1;
}

int
BrowserHostAddressMatches(
    const X11WasmHostEntry *entryPtr,
    const XHostAddress *hostPtr)
{
    if ((entryPtr->family != hostPtr->family)
	    || (entryPtr->length != hostPtr->length)) {
	return 0;
    }
    if (entryPtr->length == 0) {
	return 1;
    }
    return memcmp(entryPtr->address, hostPtr->address,
	    (size_t)entryPtr->length) == 0;
}

int
BrowserFindHostAddress(
    const XHostAddress *hostPtr)
{
    int i;

    for (i = 0; i < x11wasm_browserDisplay.hostCount; i++) {
	if (BrowserHostAddressMatches(&x11wasm_browserDisplay.hosts[i], hostPtr)) {
	    return i;
	}
    }
    return -1;
}

void
BrowserRememberHostAddress(
    const XHostAddress *hostPtr)
{
    X11WasmHostEntry *newHosts;
    X11WasmHostEntry *entryPtr;

    if (BrowserFindHostAddress(hostPtr) >= 0) {
	return;
    }
    newHosts = (X11WasmHostEntry *)ckalloc(sizeof(X11WasmHostEntry)
	    * (size_t)(x11wasm_browserDisplay.hostCount + 1));
    if (x11wasm_browserDisplay.hostCount > 0) {
	memcpy(newHosts, x11wasm_browserDisplay.hosts, sizeof(X11WasmHostEntry)
		* (size_t)x11wasm_browserDisplay.hostCount);
	ckfree(x11wasm_browserDisplay.hosts);
    }
    x11wasm_browserDisplay.hosts = newHosts;
    entryPtr = &x11wasm_browserDisplay.hosts[x11wasm_browserDisplay.hostCount];
    entryPtr->family = hostPtr->family;
    entryPtr->length = hostPtr->length;
    entryPtr->address = NULL;
    if (hostPtr->length > 0) {
	entryPtr->address = (char *)ckalloc((size_t)hostPtr->length);
	memcpy(entryPtr->address, hostPtr->address, (size_t)hostPtr->length);
    }
    x11wasm_browserDisplay.hostCount++;
    BrowserSyncHostAccessControl();
}

void
BrowserForgetHostAddress(
    const XHostAddress *hostPtr)
{
    int index = BrowserFindHostAddress(hostPtr);

    if (index < 0) {
	return;
    }
    if (x11wasm_browserDisplay.hosts[index].address != NULL) {
	ckfree(x11wasm_browserDisplay.hosts[index].address);
    }
    x11wasm_browserDisplay.hostCount--;
    if (index < x11wasm_browserDisplay.hostCount) {
	memmove(&x11wasm_browserDisplay.hosts[index], &x11wasm_browserDisplay.hosts[index + 1],
		sizeof(X11WasmHostEntry)
		* (size_t)(x11wasm_browserDisplay.hostCount - index));
    }
    if (x11wasm_browserDisplay.hostCount == 0) {
	ckfree(x11wasm_browserDisplay.hosts);
	x11wasm_browserDisplay.hosts = NULL;
    }
    BrowserSyncHostAccessControl();
}
