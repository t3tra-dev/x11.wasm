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
