#ifndef X11_WASM_XTS_WINDOW_ATTRIBUTES_H
#define X11_WASM_XTS_WINDOW_ATTRIBUTES_H

#include "windows.h"
#include "drawing.h"

Colormap makecolmap(Display *, Visual *, int);
Colormap badcolormap(Display *, Window);
int Errnum;  /* XTS save-image diagnostic sequence. */
XImage *savimage(Display *, Drawable);
Status diffsavimage(Display *, Drawable, XImage *);
Status compsavimage(Display *, Drawable, XImage *);

Status checkclear(Display *, Drawable);

#endif
