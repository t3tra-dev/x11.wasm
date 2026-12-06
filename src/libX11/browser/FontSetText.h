#ifndef X11WASM_BROWSER_FONT_SET_TEXT_H
#define X11WASM_BROWSER_FONT_SET_TEXT_H

#include "XlibInt.h"

_X_HIDDEN void BrowserDrawByteTextItems(Display *display, Drawable drawable, GC gc, int x, int y,
        XmbTextItem *items, int count, Bool utf8);

#endif
