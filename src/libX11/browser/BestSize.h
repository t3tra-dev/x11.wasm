#ifndef X11WASM_BROWSER_BEST_SIZE_H
#define X11WASM_BROWSER_BEST_SIZE_H

#include "XlibInt.h"

Status BrowserQueryBestSize(
    Display *display,
    int shape,
    Drawable drawable,
    unsigned int width,
    unsigned int height,
    unsigned int *widthReturn,
    unsigned int *heightReturn);

#endif
