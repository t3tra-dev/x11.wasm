#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <xcb/xcb.h>
#include <emscripten.h>
#include <stdlib.h>
#include <string.h>

static Display *observer;
static Window watched;

/* The Xlib output buffer is private to its Display. Use an independent XCB
 * connection to observe exactly when requests reach the display server. */
EMSCRIPTEN_KEEPALIVE int check_buffers(void)
{
    Display *display = XOpenDisplay(NULL);
    xcb_connection_t *xcb = xcb_connect(":0", NULL);
    if (!display || xcb_connection_has_error(xcb))
        return 1;
    Pixmap pixmap = XCreatePixmap(display, DefaultRootWindow(display), 7, 13, 1);
    xcb_generic_error_t *error = NULL;
    xcb_get_geometry_reply_t *reply = xcb_get_geometry_reply(xcb, xcb_get_geometry(xcb, pixmap), &error);
    if (reply || !error || error->error_code != BadDrawable)
        return 2;
    free(error);
    XFlush(display);
    reply = xcb_get_geometry_reply(xcb, xcb_get_geometry(xcb, pixmap), &error);
    if (error || !reply || reply->width != 7 || reply->height != 13 || reply->depth != 1)
        return 3;
    free(reply);
    xcb_void_cookie_t cookie = xcb_free_pixmap_checked(xcb, pixmap);
    if ((error = xcb_request_check(xcb, cookie)))
        return 4;
    xcb_disconnect(xcb);
    XCloseDisplay(display);
    return 0;
}

EMSCRIPTEN_KEEPALIVE unsigned long watch_window(void)
{
    observer = XOpenDisplay(":0");
    if (!observer)
        return 0;
    watched = XCreateSimpleWindow(observer, DefaultRootWindow(observer), 1, 2, 10, 10, 0, 0, 0);
    XSelectInput(observer, watched, PropertyChangeMask);
    XSync(observer, True);
    return watched;
}

EMSCRIPTEN_KEEPALIVE int wait_for_property(void)
{
    XEvent event;
    XNextEvent(observer, &event);
    if (event.type != PropertyNotify || event.xproperty.window != watched || event.xproperty.atom != XA_WM_NAME)
        return 1;
    char *name = NULL;
    int ok = XFetchName(observer, watched, &name) && !strcmp(name, "wire");
    XFree(name);
    XCloseDisplay(observer);
    return ok ? 0 : 2;
}

EMSCRIPTEN_KEEPALIVE int change_property(Window window)
{
    Display *writer = XOpenDisplay(":0");
    if (!writer)
        return 1;
    XStoreName(writer, window, "wire");
    XSync(writer, False);
    XCloseDisplay(writer);
    return 0;
}
