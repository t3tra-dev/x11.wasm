#ifndef X11_WASM_BROWSER_WM_SIZE_HINTS_H
#define X11_WASM_BROWSER_WM_SIZE_HINTS_H

#include "XlibInt.h"

#define X11_WASM_OLD_SIZE_HINTS_ELEMENTS 15UL
#define X11_WASM_SIZE_HINTS_ELEMENTS ((unsigned long)(sizeof(XSizeHints) / 4U))
#define X11_WASM_OLD_SIZE_HINTS_SUPPLIED \
	(USPosition | USSize | PAllHints)
#define X11_WASM_SIZE_HINTS_SUPPLIED \
	(X11_WASM_OLD_SIZE_HINTS_SUPPLIED | PBaseSize | PWinGravity)

#endif
