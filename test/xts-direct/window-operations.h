#ifndef X11_WASM_XTS_WINDOW_OPERATIONS_H
#define X11_WASM_XTS_WINDOW_OPERATIONS_H

#include "window-attributes.h"

Status exposefill(Display *, Window);
Region makeregion(void);
Status checkregion(Display *, Drawable, Region, unsigned long, unsigned long, int);

#endif
