#include <X11/Xlib.h>

int
main(void)
{
    Display *display = XOpenDisplay(NULL);
    if (!display) return 1;
    Window window = XCreateSimpleWindow(display, DefaultRootWindow(display),
            30, 30, 200, 100, 0, 0, 0);
    Atom protocols = XInternAtom(display, "WM_PROTOCOLS", False);
    Atom close = XInternAtom(display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(display, window, &close, 1);
    XMapWindow(display, window);

    XEvent event;
    while (XNextEvent(display, &event) == Success) {
        if (event.type == ClientMessage && event.xclient.window == window
                && event.xclient.message_type == protocols && event.xclient.format == 32
                && (Atom)event.xclient.data.l[0] == close) {
            XDestroyWindow(display, window);
            XCloseDisplay(display);
            return 0;
        }
    }
    return 1;
}
