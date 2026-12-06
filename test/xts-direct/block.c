/* Browser implementation of the XTS block() helper, using the upstream Block_Info ABI. */
#include <emscripten.h>
#include <emscripten/eventloop.h>
#include <xtest.h>
#include <xtestlib.h>

extern int xts_current_verdict(void);

typedef struct {
    Bool ran;
    Bool has_event;
    XEvent event;
} BlockObserver;

static int observer_xerror(Display *display, XErrorEvent *error)
{
    (void)display;
    delete("block: observer request %u failed with X error %u (resource 0x%lx)",
           error->request_code, error->error_code, error->resourceid);
    return 0;
}

/* This callback must finish synchronously while the target's Asyncify stack is suspended. */
static void wake_reader(void *data)
{
    BlockObserver *observer = data;
    observer->ran = True;
    Display *sender = XOpenDisplay(NULL);
    if (sender) {
        XErrorHandler previous = XSetErrorHandler(observer_xerror);
        if (observer->has_event) {
            if (!XSendEvent(sender, observer->event.xany.window, False, NoEventMask,
                            &observer->event))
                delete("block: observer could not send the requested event");
        } else {
            /* Setting the current mapping generates the upstream helper's MappingNotify. */
            unsigned char map[256];
            int count = XGetPointerMapping(sender, map, sizeof(map));
            if (count <= 0 || count > (int)sizeof(map) ||
                    XSetPointerMapping(sender, map, count) != MappingSuccess)
                delete("block: observer could not generate MappingNotify");
        }
        XSync(sender, False);
        XCloseDisplay(sender);
        XSetErrorHandler(previous);
    } else {
        delete("block: observer could not open a second X connection");
    }
    if (isdeleted()) {
        /* A failed send may leave the target asleep. Finish this isolated page's run. */
        EM_ASM({ Module['x11XtsObserverFailed']($0); }, xts_current_verdict());
    }
}

static void call_reader(Display *display, Block_Info *info)
{
    XEvent *event = &info->event_return;
    switch (info->p_type) {
    case XEventsQueued_Like:
        info->int_return = info->XEventsQueued_Like_Proc(display, info->XEventsQueued_Args.mode);
        break;
    case XPending_Like:
        info->int_return = info->XPending_Like_Proc(display);
        break;
    case XIfEvent_Like:
    case XPeekIfEvent_Like:
        info->XIfEvent_Like_Proc(display, event, info->XIfEvent_Args.predicate, info->XIfEvent_Args.arg);
        break;
    case XMaskEvent_Like:
        info->XMaskEvent_Like_Proc(display, info->XMaskEvent_Args.event_mask, event);
        break;
    case XNextEvent_Like:
    case XPeekEvent_Like:
        info->XNextEvent_Like_Proc(display, event);
        break;
    case XWindowEvent_Like:
        info->XWindowEvent_Like_Proc(display, info->XWindowEvent_Args.w,
                                     info->XWindowEvent_Args.event_mask, event);
        break;
    default:
        delete("block: unknown Block_Info type 0x%x", info->p_type);
    }
}

Status block(Display *display, XEvent *event, Block_Info *info)
{
    /* One purpose runs at a time. Keep callback data outside the suspended C stack. */
    static BlockObserver observer;
    if (isdeleted()) return -1;
    _startcall(display);
    observer.ran = False;
    observer.has_event = event != NULL;
    if (event) observer.event = *event;

    int timer = emscripten_set_timeout(wake_reader, 0, &observer);
    call_reader(display, info);
    if (!observer.ran) emscripten_clear_timeout(timer);
    _endcall(display);
    if (isdeleted()) return -1;

    if (!(info->p_type & Ignore_Event_Return)) {
        XAnyEvent *received = &info->event_return.xany;
        int expected_type = event ? event->type : MappingNotify;
        if (received->type != expected_type) {
            delete("block: expected event type %d, received %d", expected_type, received->type);
            return -1;
        }
        if (event && (!received->send_event || received->window != event->xany.window)) {
            delete("block: expected a sent event for window 0x%lx, got send_event=%d window=0x%lx",
                   event->xany.window, received->send_event, received->window);
            return -1;
        }
    }
    return observer.ran;
}
