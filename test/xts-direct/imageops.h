#ifndef X11WASM_XTS_IMAGEOPS_H
#define X11WASM_XTS_IMAGEOPS_H

#include "drawing.h"

Pixmap maketile(Display *, Drawable);
Colormap makecolmap(Display *, Visual *, int);
Pixmap badpixm(Display *);
Font badfont(Display *);
Window crechild(Display *, Window, struct area *);
void pattern(Display *, Drawable);
void patternimg(XImage *, unsigned long);
Status checkpattern(Display *, Drawable, struct area *);
unsigned long getpix(unsigned long, unsigned long);
#define REG_PIXMAP 2
union regtypes;
void regid(Display *, union regtypes *, int);

static Drawable makewinpos(Display *display, XVisualInfo *visual, int x, int y) {
    struct area area = {x, y, W_STDWIDTH, W_STDHEIGHT};
    return visual->visual ? mkwinchild(display, visual, &area, True,
                                       RootWindow(display, visual->screen), 1)
                          : makepixm(display, visual);
}

static void winpair(Display *display, XVisualInfo *visual, Window *first, Window *second) {
    *first = makewin(display, visual);
    *second = makewin(display, visual);
}

#endif
