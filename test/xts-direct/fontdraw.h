#include "drawing.h"
#include <stdint.h>

void openfonts(Font *, int);
Font badfont(Display *);
Window crechild(Display *, Window, struct area *);
XImage *savimage(Display *, Drawable);
Status compsavimage(Display *, Drawable, XImage *);
void pattern(Display *, Drawable);
void setwidth(Display *, GC, unsigned int);
int Errnum;

/* The browser Xlib exposes a GC handle directly. Use the invalid value from
 * the XTS badgc helper without requiring the XTEST client extension. */
static GC badgc(Display *display)
{
    (void)display;
    return (GC)(uintptr_t)0xffffffffu;
}

static int checkclear(Display *display, Drawable drawable)
{
    return checkarea(display, drawable, NULL, W_BG, W_BG, CHECK_IN);
}
