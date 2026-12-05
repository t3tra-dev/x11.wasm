#ifndef X11_WASM_XTS_FIXTURES_H
#define X11_WASM_XTS_FIXTURES_H

#include <X11/Xlib.h>
#include <X11/Xutil.h>

struct area {
    int x, y;
    unsigned int width, height;
};

Display *opendisplay(void);
int getevent(Display *display, XEvent *event);
Window mkwinchild(Display *display, XVisualInfo *visual, struct area *area,
                  int map, Window parent, int border);
Window mkwin(Display *display, XVisualInfo *visual, struct area *area, int map);
Window crechild(Display *, Window, struct area *);
Window creunmapchild(Display *, Window, struct area *);
Window defwin(Display *display);
Window makewin(Display *display, XVisualInfo *visual);
Drawable makewinpos(Display *display, XVisualInfo *visual, int x, int y);
Window badwin(Display *display);
GC badgc(Display *display);
Window iponlywin(Display *display);
Pixmap makepixm(Display *display, XVisualInfo *visual);
void setgcfont(Font font);
GC makegc(Display *display, Drawable drawable);
void getsize(Display *display, Drawable drawable, unsigned int *width, unsigned int *height);
unsigned int getdepth(Display *display, Drawable drawable);

#endif
