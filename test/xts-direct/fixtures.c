#include "harness.h"
#include <stdint.h>

Display *opendisplay(void)
{
    return XOpenDisplay(NULL);
}

int getevent(Display *display, XEvent *event)
{
    int count = XQLength(display);
    if (count)
        XNextEvent(display, event);
    return count;
}

static Font fixtureFont;

void setgcfont(Font font) { fixtureFont = font; }

GC makegc(Display *display, Drawable drawable)
{
    GC gc = XCreateGC(display, drawable, 0, NULL);
    if (gc) {
        if (fixtureFont) XSetFont(display, gc, fixtureFont);
        XSetState(display, gc, W_FG, W_BG, GXcopy, AllPlanes);
        XSetLineAttributes(display, gc, 1, LineSolid, CapButt, JoinMiter);
    }
    return gc;
}

Pixmap makepixm(Display *display, XVisualInfo *visual)
{
    Pixmap pixmap = XCreatePixmap(display, RootWindow(display, visual->screen), W_STDWIDTH, W_STDHEIGHT,
                                  visual->depth);
    GC gc = makegc(display, pixmap);
    if (gc) {
        XSetForeground(display, gc, W_BG);
        XFillRectangle(display, pixmap, gc, 0, 0, W_STDWIDTH, W_STDHEIGHT);
        XFreeGC(display, gc);
    }
    return pixmap;
}

/* XTS places successive standard-sized windows at distinct visible positions. */
static void next_area(Display *display, int screen, int border, struct area *area)
{
    int width = DisplayWidth(display, screen);
    int height = DisplayHeight(display, screen);
    area->x += 23;
    area->y += W_STDHEIGHT + 2 * border + 1;
    while (width > 0 && area->x + W_STDWIDTH + 2 * border > width)
        area->x -= width;
    while (area->x <= 0)
        area->x += W_STDWIDTH;
    while (height > 0 && area->y + W_STDHEIGHT + 2 * border > height)
        area->y -= height;
    while (area->y <= 0)
        area->y += W_STDHEIGHT;
}

static Window create_window(Display *display, XVisualInfo *visual, struct area *area,
                            Window parent, int border, int allocation)
{
    XSetWindowAttributes attributes = {0};
    attributes.override_redirect = config.debug_override_redirect;
    attributes.background_pixel = W_BG;
    attributes.border_pixel = 1;
    unsigned long mask = CWBackPixel | CWBorderPixel | CWOverrideRedirect;
    if (visual) {
        attributes.colormap = XCreateColormap(display, RootWindow(display, visual->screen),
                                             visual->visual, allocation);
        mask |= CWColormap;
    }
    return XCreateWindow(display, parent, area->x, area->y, area->width, area->height,
                         border, visual ? visual->depth : CopyFromParent, InputOutput,
                         visual ? visual->visual : CopyFromParent, mask, &attributes);
}

Window mkwinchild(Display *display, XVisualInfo *visual, struct area *area,
                  int map, Window parent, int border)
{
    static struct area placement = {10, 5, W_STDWIDTH, W_STDHEIGHT};
    if (!area) {
        next_area(display, visual ? visual->screen : DefaultScreen(display), border, &placement);
        area = &placement;
    }
    Window window = create_window(display, visual, area, parent, border, AllocNone);
    if (window && map)
        XMapWindow(display, window);
    return window;
}

Window mkwin(Display *display, XVisualInfo *visual, struct area *area, int map)
{
    int screen = visual ? visual->screen : DefaultScreen(display);
    return mkwinchild(display, visual, area, map, RootWindow(display, screen), 1);
}

Window makewin(Display *display, XVisualInfo *visual)
{
    static struct area placement = {10, 5, W_STDWIDTH, W_STDHEIGHT};
    next_area(display, visual->screen, 1, &placement);
    return makewinpos(display, visual, placement.x, placement.y);
}

Drawable makewinpos(Display *display, XVisualInfo *visual, int x, int y)
{
    struct area placement = {x, y, W_STDWIDTH, W_STDHEIGHT};
    if (!visual->visual)
        return makepixm(display, visual);

    int writable = visual->class == GrayScale || visual->class == PseudoColor ||
                   visual->class == DirectColor;
    Window window = create_window(display, visual, &placement, RootWindow(display, visual->screen),
                                  1, writable ? AllocAll : AllocNone);
    if (window) {
        XEvent event;
        XSelectInput(display, window, ExposureMask);
        XMapWindow(display, window);
        XWindowEvent(display, window, ExposureMask, &event);
        XSelectInput(display, window, NoEventMask);
    }
    return window;
}

/* nextvinf.c provides its own default-window helper for hierarchy programs. */
__attribute__((weak)) Window defwin(Display *display)
{
    int screen = DefaultScreen(display);
    XVisualInfo visual;
    if (!XMatchVisualInfo(display, screen, DefaultDepth(display, screen),
                          DefaultVisual(display, screen)->class, &visual))
        return None;
    return makewin(display, &visual);
}

Window badwin(Display *display)
{
    Window window = XCreateSimpleWindow(display, DRW(display), 0, 0, 5, 5, 0, 0, 0);
    XDestroyWindow(display, window);
    return window;
}

/* A freed client GC is no longer in the Wasm port's GC registry. */
GC badgc(Display *display)
{
    GC gc = XCreateGC(display, DefaultRootWindow(display), 0, NULL);
    if (!gc) {
        delete("Could not create the GC to invalidate");
        return NULL;
    }
    uintptr_t token = (uintptr_t)gc;
    XFreeGC(display, gc);
    return (GC)token;
}

Window iponlywin(Display *display)
{
    XSetWindowAttributes attributes = {0};
    return XCreateWindow(display, DRW(display), 1, 1, 5, 5, 0, 0, InputOnly,
                         CopyFromParent, CWOverrideRedirect, &attributes);
}

void getsize(Display *display, Drawable drawable, unsigned int *width, unsigned int *height)
{
    Window root;
    int x, y;
    unsigned int w, h, border, depth;
    if (XGetGeometry(display, drawable, &root, &x, &y, &w, &h, &border, &depth)) {
        if (width)
            *width = w;
        if (height)
            *height = h;
    }
}

unsigned int getdepth(Display *display, Drawable drawable)
{
    Window root;
    int x, y;
    unsigned int width, height, border, depth = 0;
    XGetGeometry(display, drawable, &root, &x, &y, &width, &height, &border, &depth);
    return depth;
}
