#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/XlibWasm.h>
#include <emscripten.h>

/* These application symbols must not collide with Xlib's private state. */
int errorHandler;
int eventQueue;
int atomList;
int localeModifiers;
int browserDisplay;
int damageSerial;

static Bool
IsExpose(Display *display, XEvent *event, XPointer arg)
{
    (void)display;
    (void)arg;
    return event->type == Expose;
}

EMSCRIPTEN_KEEPALIVE void
X11WasmTestPostWaitEvent(int unrelated, int putBack)
{
    Display *display = XOpenDisplay(NULL);
    Window root = DefaultRootWindow(display);
    XEvent event = {0};

    event.xany.type = unrelated ? ClientMessage : Expose;
    event.xany.window = root;
    event.xany.display = display;
    if (putBack) {
        XPutBackEvent(display, &event);
    } else {
        XSendEvent(display, root, False, NoEventMask, &event);
    }
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestBlockingRead(int mode)
{
    Display *display = XOpenDisplay(NULL);
    XEvent event;
    int status;

    XSync(display, True);
    switch (mode) {
    case 0: status = XNextEvent(display, &event); break;
    case 1: status = XPeekEvent(display, &event); break;
    case 2: status = XMaskEvent(display, ExposureMask, &event); break;
    case 3: status = XWindowEvent(display, DefaultRootWindow(display),
                ExposureMask, &event); break;
    case 4: status = XIfEvent(display, &event, IsExpose, NULL); break;
    default: status = XPeekIfEvent(display, &event, IsExpose, NULL); break;
    }
    return status == Success && event.type == Expose
            && XCheckTypedEvent(display, ClientMessage, &event) == (mode >= 2)
            && XCheckTypedEvent(display, Expose, &event) == (mode == 1 || mode == 5)
            && XPending(display) == 0;
}

static void
SetStatus(
    const char *text)
{
    EM_ASM({
	const status = document.getElementById("x11-wasm-status");
	if (status) {
	    status.textContent = UTF8ToString($0);
	}
    }, text);
}

static void
SetResult(
    int code,
    const char *text)
{
    EM_ASM({
	const result = document.getElementById("x11-wasm-result");
	if (result) {
	    result.dataset.code = String($0);
	    result.textContent = UTF8ToString($1);
	}
    }, code, text);
}

int
main(
    void)
{
    Display *display = XOpenDisplay(NULL);

    if (display == NULL) {
	SetStatus("failed");
	SetResult(1, "XOpenDisplay failed");
	return 1;
    }

    SetResult(0, ServerVendor(display));
    SetStatus("running");
    return 0;
}
