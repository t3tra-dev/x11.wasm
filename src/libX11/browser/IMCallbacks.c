#include "XlibInt.h"

int
BrowserLocaleModifiersDisableIM(void)
{
    return (x11wasm_localeModifiers != NULL)
	    && (strstr(x11wasm_localeModifiers, "@im=none") != NULL);
}

int
BrowserIMInstantiateCallbackExists(
    Display *display,
    XIDProc callback,
    XPointer clientData)
{
    X11WasmIMInstantiateCallback *callbackPtr;

    for (callbackPtr = x11wasm_imInstantiateCallbackList; callbackPtr != NULL;
	    callbackPtr = callbackPtr->nextPtr) {
	if ((callbackPtr->display == display)
		&& (callbackPtr->callback == callback)
		&& (callbackPtr->clientData == clientData)) {
	    return 1;
	}
    }
    return 0;
}

void
BrowserForgetIMInstantiateCallbacks(
    Display *display)
{
    X11WasmIMInstantiateCallback **linkPtr = &x11wasm_imInstantiateCallbackList;

    while (*linkPtr != NULL) {
	X11WasmIMInstantiateCallback *callbackPtr = *linkPtr;

	if (callbackPtr->display == display) {
	    *linkPtr = callbackPtr->nextPtr;
	    ckfree(callbackPtr);
	} else {
	    linkPtr = &callbackPtr->nextPtr;
	}
    }
}

void
BrowserNotifyIMInstantiateCallbacks(void)
{
    X11WasmIMInstantiateCallback *callbackPtr;
    X11WasmIMInstantiateCallback *snapshot = NULL;
    int count = 0;
    int i = 0;

    if (BrowserLocaleModifiersDisableIM()) {
	return;
    }
    for (callbackPtr = x11wasm_imInstantiateCallbackList; callbackPtr != NULL;
	    callbackPtr = callbackPtr->nextPtr) {
	count++;
    }
    if (count == 0) {
	return;
    }
    snapshot = (X11WasmIMInstantiateCallback *)ckalloc(
	    sizeof(X11WasmIMInstantiateCallback) * (size_t)count);
    for (callbackPtr = x11wasm_imInstantiateCallbackList; callbackPtr != NULL;
	    callbackPtr = callbackPtr->nextPtr) {
	snapshot[i++] = *callbackPtr;
    }
    for (i = 0; i < count; i++) {
	if (BrowserIMInstantiateCallbackExists(snapshot[i].display,
		snapshot[i].callback, snapshot[i].clientData)) {
	    snapshot[i].callback(snapshot[i].display, snapshot[i].clientData,
		    NULL);
	}
    }
    ckfree(snapshot);
}
