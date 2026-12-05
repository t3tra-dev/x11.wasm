/* XFlushGC gets its helpers from the XTS R5 library. */
#if !defined(T_XFlushGC) && !defined(X11WASM_XTS_GC_H)
#define X11WASM_XTS_GC_H

#include "drawing.h"

Font badfont(Display *);
Pixmap badpixm(Display *);
Window crechild(Display *, Window, struct area *);
XImage *savimage(Display *, Drawable);
Status compsavimage(Display *, Drawable, XImage *);
Status diffsavimage(Display *, Drawable, XImage *);
Status checkpixels(Display *, Drawable, int, int, int, int, int, unsigned long);
int Errnum; /* Counter for the XTS savimage diagnostic files. */

static Pixmap nondepth1pixmap(Display *display, Drawable drawable)
{
    int count = 0;
    int *depths = XListDepths(display, DefaultScreen(display), &count);
    Pixmap pixmap = None;
    for (int i = 0; i < count; i++) {
        if (depths[i] != 1) {
            pixmap = XCreatePixmap(display, drawable, 1, 1, depths[i]);
            break;
        }
    }
    XFree(depths);
    return pixmap;
}
#endif
