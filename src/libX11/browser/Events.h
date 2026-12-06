/* Client event queues, delivery masks and X event construction. */

#ifndef X11WASM_LIBX11_BROWSER_EVENTS_H
#define X11WASM_LIBX11_BROWSER_EVENTS_H

#include "Server.h"

#define X11_WASM_EVENT_QUEUE_INITIAL_CAPACITY 256
#define X11_WASM_CORE_WINDOW_EVENT_MASK \
	(KeyPressMask | KeyReleaseMask | ButtonPressMask | ButtonReleaseMask \
	| EnterWindowMask | LeaveWindowMask | PointerMotionMask \
	| PointerMotionHintMask | Button1MotionMask | Button2MotionMask \
	| Button3MotionMask | Button4MotionMask | Button5MotionMask \
	| ButtonMotionMask | KeymapStateMask | ExposureMask \
	| VisibilityChangeMask | StructureNotifyMask | ResizeRedirectMask \
	| SubstructureNotifyMask | SubstructureRedirectMask | FocusChangeMask \
	| PropertyChangeMask | ColormapChangeMask | OwnerGrabButtonMask)
#define X11_WASM_DO_NOT_PROPAGATE_EVENT_MASK \
	(KeyPressMask | KeyReleaseMask | ButtonPressMask | ButtonReleaseMask \
	| PointerMotionMask | Button1MotionMask | Button2MotionMask \
	| Button3MotionMask | Button4MotionMask | Button5MotionMask \
	| ButtonMotionMask)

typedef struct BrowserSubscription {
    BrowserClient *client;
    long mask;
    struct BrowserSubscription *next;
} BrowserSubscription;

typedef int (*X11WasmQueuedEventPredicate)(
    Display *display,
    XEvent *eventPtr,
    XPointer arg);

extern unsigned long x11wasm_eventSerial;
extern Time x11wasm_eventTime;

/* Selection masks and delivery targets. */
int BrowserRedirectsRequest(Display *display, X11WasmResource *window, long mask);
long BrowserClientMask(X11WasmResource *window, BrowserClient *client);
int BrowserSelectMask(Display *display, X11WasmResource *window, long mask);
void BrowserFreeSubscriptions(X11WasmResource *window);
long BrowserEventMask(
    const XEvent *eventPtr);
int BrowserEventMatchesWindowMask(
    const XEvent *eventPtr,
    Window window,
    long mask);
Window BrowserEventWindow(
    const XEvent *eventPtr);
int BrowserWindowMaskQueuedEvent(
    Display *display,
    XEvent *eventPtr,
    XPointer arg);
Window BrowserResolveEventWindow(
    Window window);
int BrowserResourceWantsEvent(
    X11WasmResource *resourcePtr,
    long mask);
Window BrowserSelectedInputTarget(Window window, long mask, int propagate, Display *grabber);
Window BrowserSelectedEventTarget(
    Window window,
    long eventMask,
    int propagate);
Window BrowserSendEventTarget(
    Window window, Bool propagate, long *mask);
int BrowserValidateWindowEventMask(
    Display **displayPtr,
    long eventMask,
    unsigned long validMask,
    unsigned char requestCode);
int BrowserWindowCanReceiveEvents(
    Window window);

/* Client queues. */
int BrowserDeliverEvent(XEvent *event, Window target, long mask, int internal);
int BrowserEnqueue(BrowserClient *client, const XEvent *event, int internal, int prepend);
void BrowserClearClientQueue(BrowserClient *client);
void BrowserClearEventQueue(void);
int BrowserPopEvent(
    XEvent *eventPtr,
    int *internalPtr);
int BrowserPopMatchingEvent(
    Window window,
    long mask,
    XEvent *eventPtr);
int BrowserTakeQueuedEvent(
    Display *display,
    X11WasmQueuedEventPredicate predicate,
    XPointer arg,
    int remove,
    XEvent *eventPtr,
    int *internalPtr,
    uint64_t *checkedThrough);
int BrowserQueueEvent(
    XEvent *eventPtr);
int BrowserQueueEventInternal(
    XEvent *eventPtr,
    int internal);
int BrowserQueueEventWhenIdle(
    const XEvent *eventPtr);

/* Event construction and notifications. */
void BrowserNotifyWindowColormap(
    X11WasmResource *resourcePtr,
    Colormap oldColormap);
int BrowserQueueColormapNotify(
    X11WasmResource *resourcePtr,
    Colormap colormap,
    Bool isNew,
    int state);
int BrowserQueueConfigureNotify(
    X11WasmResource *resourcePtr,
    Window above);
int BrowserQueueConfigureRequest(
    X11WasmResource *resourcePtr,
    unsigned int valueMask,
    XWindowChanges *changes);
int BrowserQueueResizeRequest(
    X11WasmResource *resourcePtr,
    unsigned int valueMask,
    XWindowChanges *changes);
int BrowserQueueCirculateNotify(
    X11WasmResource *resourcePtr,
    int place);
int BrowserQueueCirculateRequest(
    X11WasmResource *resourcePtr,
    int place);
int BrowserQueueCreateNotify(
    X11WasmResource *resourcePtr);
int BrowserQueueDestroyNotify(
    X11WasmResource *resourcePtr);
int BrowserQueueTransitionEvent(XEvent *event);
int BrowserQueueMappingNotify(
    int request,
    int firstKeycode,
    int count);
int BrowserQueueExpose(
    X11WasmResource *resourcePtr,
    int x,
    int y,
    unsigned int width,
    unsigned int height);
void BrowserQueueViewableExposeTree(
    X11WasmResource *resourcePtr);
int BrowserQueueGraphicsExposeEvent(
    Display *display,
    Drawable drawable,
    const XRectangle *rectPtr,
    int count,
    unsigned char requestCode);
int BrowserQueueGravityNotify(
    X11WasmResource *resourcePtr);
int BrowserQueueMapNotify(
    X11WasmResource *resourcePtr);
int BrowserQueueMapRequest(
    X11WasmResource *resourcePtr);
int BrowserQueueNoExposeEvent(
    Display *display,
    Drawable drawable,
    unsigned char requestCode);
int BrowserQueueReparentNotify(
    X11WasmResource *resourcePtr,
    Window oldParent,
    Window newParent,
    int x,
    int y);
int BrowserQueueUnmapNotify(
    X11WasmResource *resourcePtr,
    Bool fromConfigure);
int BrowserQueueRawFocusEvent(
    Window window,
    int type,
    Time time);
int BrowserQueueVisibilityNotify(
    X11WasmResource *resourcePtr,
    int state);
void BrowserSetCommonEventFields(
    XEvent *eventPtr,
    int type,
    Window window,
    Time time);

#endif /* X11WASM_LIBX11_BROWSER_EVENTS_H */
