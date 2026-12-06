/* Callback probes and inspection helpers used by the browser regression tests. */

#ifndef X11WASM_BROWSER_PROBE_CALLBACKS_H
#define X11WASM_BROWSER_PROBE_CALLBACKS_H

#include <X11Wasm/Browser.h>

extern int x11wasm_browserTestXErrorCount;
extern int x11wasm_browserTestXIOErrorCount;
extern int x11wasm_browserTestIMInstantiateCount;
extern Display *x11wasm_browserTestIMInstantiateDisplay;
extern XPointer x11wasm_browserTestIMInstantiateClientData;
extern XPointer x11wasm_browserTestIMInstantiateCallData;
extern int x11wasm_browserTestIMDestroyCount;
extern XIM x11wasm_browserTestIMDestroyMethod;
extern XPointer x11wasm_browserTestIMDestroyClientData;
extern XPointer x11wasm_browserTestIMDestroyCallData;
extern unsigned char x11wasm_browserTestLastErrorCode;
extern unsigned char x11wasm_browserTestLastRequestCode;
extern XID x11wasm_browserTestLastResourceId;
extern unsigned long x11wasm_browserTestLastSerial;
extern unsigned int x11wasm_browserTestRequestCodeSum;
extern unsigned long long x11wasm_browserTestRequestCodeMask;

int BrowserTestAtomListContains(
    const Atom *atoms,
    int count,
    Atom atom);
int BrowserTestExternalClipboardTarget(
    Atom target,
    Atom expectedType,
    const unsigned char *expectedBytes,
    unsigned long expectedByteCount,
    const char *expectedUtf8);
void BrowserTestIMDestroyCallback(
    XIM inputMethod,
    XPointer clientData,
    XPointer callData);
void BrowserTestIMInstantiateCallback(
    Display *display,
    XPointer clientData,
    XPointer callData);
int BrowserTestTextPropertyEquals(
    const XTextProperty *textProp,
    const char *value);
int BrowserTestXErrorHandler(
    Display *display,
    XErrorEvent *eventPtr);
int BrowserTestXIOErrorHandler(
    Display *display);

#endif /* X11WASM_BROWSER_PROBE_CALLBACKS_H */
