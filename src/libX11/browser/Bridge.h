/* Event entry points used by JavaScript and X state mirrored to the browser. */

#ifndef X11WASM_LIBX11_BROWSER_BRIDGE_H
#define X11WASM_LIBX11_BROWSER_BRIDGE_H

#include <X11Wasm/Browser.h>

/* Events and data from the browser. */
int X11WasmCancelPointerInput(void);
int X11WasmQueueCompositionEvent(
    int phase,
    unsigned int window,
    const char *utf8,
    int utf8Length);
int X11WasmQueueCrossingEvent(
    int type, unsigned int window, unsigned int state,
    int x, int y, unsigned int time);
int X11WasmQueueFullscreenState(
    unsigned int window,
    int fullscreen,
    unsigned int time);
int X11WasmQueuePointerEvent(
    int type,
    unsigned int window,
    unsigned int button,
    unsigned int state,
    int x,
    int y,
    unsigned int time);
int X11WasmQueueTextEventFields(
    int type, unsigned int window, unsigned int codepoint,
    unsigned int state, unsigned int time);
int X11WasmQueueTextEventFieldsAtWindow(
    int type, unsigned int window, unsigned int codepoint,
    unsigned int state, unsigned int time);
int X11WasmQueueWheelEvent(
    unsigned int window,
    int delta,
    unsigned int state,
    int x,
    int y,
    unsigned int time);
char *X11WasmTakeCompositionText(
    XEvent *eventPtr,
    int *utf8LengthReturn);

/* Synchronizing the browser with the X server. */
int BrowserFlushToJs(
    Display *display);
unsigned int BrowserJsXId(
    XID xid);
void BrowserSyncClipboardProperty(
    Atom property,
    const X11WasmProperty *propertyPtr);
void BrowserSyncHostAccessControl(void);
void BrowserSyncInputContext(
    XIC inputContext);
void BrowserSyncKeyboardGrabState(void);
void BrowserSyncPointerGrabCursor(void);
void BrowserSyncPointerGrabState(void);
void BrowserSyncPointerState(void);
void BrowserSyncRequestState(
    Display *display);
void BrowserSyncSelectionOwner(
    Atom selection,
    Window owner,
    Time time);
void BrowserSyncServerGrabState(void);
void BrowserSyncSynchronizeState(
    Display *display);
void BrowserSyncWindowAttributes(
    X11WasmResource *resourcePtr);
void BrowserSyncWindowColormap(
    X11WasmResource *resourcePtr);
void BrowserSyncWindowEventMask(
    X11WasmResource *resourcePtr);
void BrowserSyncWindowStyle(
    X11WasmResource *resourcePtr);

#endif /* X11WASM_LIBX11_BROWSER_BRIDGE_H */
