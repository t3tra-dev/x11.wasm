#include "XlibInt.h"

XIM
XOpenIM(
    Display *display,
    struct _XrmHashBucketRec *rdb,
    char *resourceName,
    char *resourceClass)
{
    XIM inputMethod;
    const char *localeName;

    (void)rdb;
    (void)resourceName;
    (void)resourceClass;
    if (display == NULL) {
	return NULL;
    }
    if (BrowserLocaleModifiersDisableIM()) {
	return NULL;
    }
    inputMethod = (XIM)ckalloc(sizeof(*inputMethod));
    memset(inputMethod, 0, sizeof(*inputMethod));
    inputMethod->display = display;
    localeName = setlocale(LC_CTYPE, NULL);
    inputMethod->localeName = BrowserDupString(
	    (localeName != NULL) ? localeName : "C");
    inputMethod->styleCount = 2;
    inputMethod->styles[0] = XIMPreeditPosition | XIMStatusNothing;
    inputMethod->styles[1] = XIMPreeditNothing | XIMStatusNothing;
    return inputMethod;
}

Status
XCloseIM(
    XIM inputMethod)
{
    if (inputMethod != NULL) {
	if (inputMethod->hasDestroyCallback
		&& (inputMethod->destroyCallback.callback != NULL)) {
	    inputMethod->destroyCallback.callback(inputMethod,
		    inputMethod->destroyCallback.client_data, NULL);
	}
	if (inputMethod->localeName != NULL) {
	    ckfree(inputMethod->localeName);
	}
	ckfree(inputMethod);
    }
    return True;
}

Display *
XDisplayOfIM(
    XIM inputMethod)
{
    return (inputMethod != NULL) ? inputMethod->display : NULL;
}

char *
XLocaleOfIM(
    XIM inputMethod)
{
    return (inputMethod != NULL) ? inputMethod->localeName : NULL;
}

Bool
XRegisterIMInstantiateCallback(
    Display *display,
    struct _XrmHashBucketRec *rdb,
    char *resourceName,
    char *resourceClass,
    XIDProc callback,
    XPointer clientData)
{
    X11WasmIMInstantiateCallback *callbackPtr;

    (void)rdb;
    (void)resourceName;
    (void)resourceClass;
    if ((display == NULL) || (callback == NULL)) {
	return False;
    }
    for (callbackPtr = x11wasm_imInstantiateCallbackList; callbackPtr != NULL;
	    callbackPtr = callbackPtr->nextPtr) {
	if ((callbackPtr->display == display)
		&& (callbackPtr->callback == callback)
		&& (callbackPtr->clientData == clientData)) {
	    return True;
	}
    }
    callbackPtr = (X11WasmIMInstantiateCallback *)ckalloc(
	    sizeof(X11WasmIMInstantiateCallback));
    memset(callbackPtr, 0, sizeof(X11WasmIMInstantiateCallback));
    callbackPtr->display = display;
    callbackPtr->callback = callback;
    callbackPtr->clientData = clientData;
    callbackPtr->nextPtr = x11wasm_imInstantiateCallbackList;
    x11wasm_imInstantiateCallbackList = callbackPtr;
    return True;
}

Bool
XUnregisterIMInstantiateCallback(
    Display *display,
    struct _XrmHashBucketRec *rdb,
    char *resourceName,
    char *resourceClass,
    XIDProc callback,
    XPointer clientData)
{
    X11WasmIMInstantiateCallback **linkPtr = &x11wasm_imInstantiateCallbackList;

    (void)rdb;
    (void)resourceName;
    (void)resourceClass;
    while (*linkPtr != NULL) {
	X11WasmIMInstantiateCallback *callbackPtr = *linkPtr;

	if ((callbackPtr->display == display)
		&& (callbackPtr->callback == callback)
		&& (callbackPtr->clientData == clientData)) {
	    *linkPtr = callbackPtr->nextPtr;
	    ckfree(callbackPtr);
	    return True;
	}
	linkPtr = &callbackPtr->nextPtr;
    }
    return False;
}
