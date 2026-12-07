#include <X11/Intrinsic.h>
#include <X11/Shell.h>
#include <X11/StringDefs.h>
#include <X11/Xatom.h>
#include <emscripten.h>
#include <unistd.h>

static XtAppContext app;
static Display *first, *second;
static Widget shell;
static int property_seen, timer_seen, input_seen;
static int channel[2];
static XtSignalId signal_id;
static int signal_seen;

static void property_changed(Widget widget, XtPointer closure, XEvent *event, Boolean *dispatch)
{
    (void)closure;
    (void)dispatch;
    if (event->type == PropertyNotify && event->xproperty.display == second &&
            event->xproperty.window == XtWindow(widget) &&
            event->xproperty.atom == XA_WM_NAME)
        ++property_seen;
}

static void timer_callback(XtPointer closure, XtIntervalId *id)
{
    (void)closure;
    (void)id;
    ++timer_seen;
}

static void input_callback(XtPointer closure, int *fd, XtInputId *id)
{
    (void)closure;
    char value;
    if (read(*fd, &value, 1) == 1 && value == 'x')
        ++input_seen;
    XtRemoveInput(*id);
}

static void signal_callback(XtPointer closure, XtSignalId *id)
{
    (void)closure;
    if (*id == signal_id)
        ++signal_seen;
}

EMSCRIPTEN_KEEPALIVE Window xt_open(void)
{
    static char name[] = "xt-smoke";
    char *argv[] = { name, NULL };
    int argc = 1;
    XtToolkitInitialize();
    app = XtCreateApplicationContext();
    first = XtOpenDisplay(app, NULL, "first", "Test", NULL, 0, &argc, argv);
    second = XtOpenDisplay(app, NULL, "second", "Test", NULL, 0, &argc, argv);
    if (!first || !second || pipe(channel))
        return None;

    shell = XtVaAppCreateShell("test", "Test", applicationShellWidgetClass, second,
                              XtNwidth, 64, XtNheight, 48, NULL);
    XtAddEventHandler(shell, PropertyChangeMask, False, property_changed, NULL);
    XtRealizeWidget(shell);
    signal_id = XtAppAddSignal(app, signal_callback, NULL);
    XSync(first, True);
    XSync(second, True);
    return XtWindow(shell);
}

EMSCRIPTEN_KEEPALIVE int xt_extension_count(void)
{
    int count = -1;
    char **names = XListExtensions(first, &count);
    if (names)
        XFreeExtensionList(names);
    return count;
}

EMSCRIPTEN_KEEPALIVE void xt_arm_input(void)
{
    XtAppAddInput(app, channel[0], (XtPointer)XtInputReadMask, input_callback, NULL);
}

EMSCRIPTEN_KEEPALIVE int xt_write_input(void)
{
    return write(channel[1], "x", 1);
}

EMSCRIPTEN_KEEPALIVE int xt_timer(void)
{
    /* Let the JS event loop make a pipe readable while this mask excludes it. */
    XtAppAddTimeOut(app, 50, timer_callback, NULL);
    XtAppProcessEvent(app, XtIMTimer);
    return timer_seen == 1 && input_seen == 0 && property_seen == 0;
}

EMSCRIPTEN_KEEPALIVE int xt_wait_input(void)
{
    XtAppProcessEvent(app, XtIMAlternateInput);
    return input_seen;
}

EMSCRIPTEN_KEEPALIVE void xt_notice(void)
{
    XtNoticeSignal(signal_id);
}

EMSCRIPTEN_KEEPALIVE int xt_wait_signal(void)
{
    XtAppProcessEvent(app, XtIMSignal);
    return signal_seen;
}

EMSCRIPTEN_KEEPALIVE int xt_wait_property(void)
{
    while (!property_seen)
        XtAppProcessEvent(app, XtIMXEvent);
    return property_seen;
}

EMSCRIPTEN_KEEPALIVE int xt_change_property(Window id)
{
    Display *writer = XOpenDisplay(NULL);
    if (!writer)
        return 0;
    XStoreName(writer, id, "Xt client");
    XCloseDisplay(writer);
    return 1;
}

EMSCRIPTEN_KEEPALIVE void xt_close(void)
{
    XtRemoveSignal(signal_id);
    close(channel[0]);
    close(channel[1]);
    XtDestroyWidget(shell);
    XtDestroyApplicationContext(app);
}
