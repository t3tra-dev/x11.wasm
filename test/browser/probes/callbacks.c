#include "XlibInt.h"
#include "callbacks.h"

int x11wasm_browserTestXErrorCount;
int x11wasm_browserTestXIOErrorCount;
int x11wasm_browserTestIMInstantiateCount;
Display *x11wasm_browserTestIMInstantiateDisplay;
XPointer x11wasm_browserTestIMInstantiateClientData;
XPointer x11wasm_browserTestIMInstantiateCallData;
int x11wasm_browserTestIMDestroyCount;
XIM x11wasm_browserTestIMDestroyMethod;
XPointer x11wasm_browserTestIMDestroyClientData;
XPointer x11wasm_browserTestIMDestroyCallData;
unsigned char x11wasm_browserTestLastErrorCode;
unsigned char x11wasm_browserTestLastRequestCode;
XID x11wasm_browserTestLastResourceId;
unsigned long x11wasm_browserTestLastSerial;
unsigned int x11wasm_browserTestRequestCodeSum;
unsigned long long x11wasm_browserTestRequestCodeMask;

int
BrowserTestXErrorHandler(
    Display *display,
    XErrorEvent *eventPtr)
{
    (void)display;
    x11wasm_browserTestXErrorCount++;
    x11wasm_browserTestLastErrorCode = eventPtr->error_code;
    x11wasm_browserTestLastRequestCode = eventPtr->request_code;
    x11wasm_browserTestLastResourceId = eventPtr->resourceid;
    x11wasm_browserTestLastSerial = eventPtr->serial;
    x11wasm_browserTestRequestCodeSum += eventPtr->request_code;
    if (eventPtr->request_code < 64) {
	x11wasm_browserTestRequestCodeMask |= 1ULL << eventPtr->request_code;
    }
    return 0;
}

int
BrowserTestXIOErrorHandler(
    Display *display)
{
    (void)display;
    x11wasm_browserTestXIOErrorCount++;
    return 0;
}

void
BrowserTestIMInstantiateCallback(
    Display *display,
    XPointer clientData,
    XPointer callData)
{
    x11wasm_browserTestIMInstantiateCount++;
    x11wasm_browserTestIMInstantiateDisplay = display;
    x11wasm_browserTestIMInstantiateClientData = clientData;
    x11wasm_browserTestIMInstantiateCallData = callData;
    (void)XUnregisterIMInstantiateCallback(display, NULL, NULL, NULL,
	    BrowserTestIMInstantiateCallback, clientData);
}

void
BrowserTestIMDestroyCallback(
    XIM inputMethod,
    XPointer clientData,
    XPointer callData)
{
    x11wasm_browserTestIMDestroyCount++;
    x11wasm_browserTestIMDestroyMethod = inputMethod;
    x11wasm_browserTestIMDestroyClientData = clientData;
    x11wasm_browserTestIMDestroyCallData = callData;
}

int
BrowserTestTextPropertyEquals(
    const XTextProperty *textProp,
    const char *value)
{
    size_t length = (value != NULL) ? strlen(value) : 0U;

    return (textProp != NULL)
	    && BrowserPropertyIsTextEncoding(textProp->encoding)
	    && (textProp->format == 8)
	    && (textProp->nitems == (unsigned long)length)
	    && (textProp->value != NULL)
	    && (memcmp(textProp->value, value, length) == 0)
	    && (textProp->value[length] == '\0');
}

int
BrowserTestAtomListContains(
    const Atom *atoms,
    int count,
    Atom atom)
{
    int i;

    for (i = 0; i < count; i++) {
	if (atoms[i] == atom) {
	    return 1;
	}
    }
    return 0;
}
