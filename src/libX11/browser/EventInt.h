#ifndef X11_WASM_BROWSER_EVENT_INT_H
#define X11_WASM_BROWSER_EVENT_INT_H

#include "XlibInt.h"

Status BrowserSendClientEvent(Display *display, Window window, Bool propagate, long mask, XEvent *event);

int BrowserFindQueuedEvent(
    Display *display,
    X11WasmQueuedEventPredicate predicate,
    XPointer arg,
    int remove,
    XEvent *event,
    int wait);
Bool BrowserFindTypedQueuedEvent(Display *display, Window window, Bool matchWindow,
        int type, XEvent *event);
int BrowserFindIfQueuedEvent(Display *display, Bool (*predicate)(Display *, XEvent *, XPointer),
        XPointer arg, int remove, XEvent *event, int wait);

int BrowserQueueDeviceFocusPath(XID device, Window from, Window to, Time time, int mode);
int BrowserQueueFocusEventPath(Window from, Window to, Time time, int mode);

int BrowserPassiveGrabButtonIsValid(
    unsigned int button);
int BrowserPassiveGrabKeycodeIsValid(
    Display *display,
    int keycode);
int BrowserPassiveGrabModifierMaskIsValid(
    unsigned int modifiers);
void BrowserRemovePassiveButtonGrabs(
    Display *display,
    Window window,
    unsigned int button,
    unsigned int modifiers);
void BrowserRemovePassiveKeyGrabs(
    Display *display,
    Window window,
    int keycode,
    unsigned int modifiers);
void BrowserEnterPointerGrab(Window grab, Window confine, Time time);
int BrowserRegisterPassiveKeyGrab(
    Display *display,
    int keycode,
    unsigned int modifiers,
    Window grabWindow,
    Bool ownerEvents,
    int pointerMode,
    int keyboardMode);
int BrowserRegisterPassiveButtonGrab(
    Display *display,
    unsigned int button,
    unsigned int modifiers,
    Window grabWindow,
    Bool ownerEvents,
    unsigned int eventMask,
    int pointerMode,
    int keyboardMode,
    Window confineTo,
    Cursor cursor);

unsigned long BrowserScreenSaverIdle(void);
void BrowserForceScreenSaverMode(
    int mode);

#endif
