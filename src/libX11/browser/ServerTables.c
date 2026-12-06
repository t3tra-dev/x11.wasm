#include "extensions/XiInt.h"
#include <X11/extensions/xtestconst.h>

const X11WasmKeySymName x11wasm_browserKeySymNames[] = {
#include "tables/KeySyms.inc"
};
const size_t x11wasm_browserKeySymNameCount = sizeof(x11wasm_browserKeySymNames) / sizeof(x11wasm_browserKeySymNames[0]);

const X11WasmExtensionInfo x11wasm_browserExtensions[] = {
    {
	X11_WASM_EXTENSION_NAME,
	X11_WASM_EXTENSION_MAJOR_OPCODE,
	0,
	0
    },
    {
	X11_WASM_BIG_REQUESTS_EXTENSION_NAME,
	X11_WASM_BIG_REQUESTS_MAJOR_OPCODE,
	0,
	0,
	True
    },
    { XTestExtensionName, X11_WASM_XTEST_MAJOR_OPCODE, 0, 0, True },
    {
	ScreenSaverName,
	X11_WASM_SCREENSAVER_MAJOR_OPCODE,
	X11_WASM_SCREENSAVER_EVENT_BASE,
	0
    },
    { "SHAPE", X11_WASM_SHAPE_MAJOR_OPCODE, X11_WASM_SHAPE_EVENT_BASE, 0, True },
    {INAME, BROWSER_XI_OPCODE, BROWSER_XI_EVENT, BROWSER_XI_ERROR, True}
};
const size_t x11wasm_browserExtensionCount = sizeof(x11wasm_browserExtensions) / sizeof(x11wasm_browserExtensions[0]);

const X11WasmNamedColor x11wasm_browserNamedColors[] = {
#include "tables/XColors.inc"
};
const size_t x11wasm_browserNamedColorCount = sizeof(x11wasm_browserNamedColors) / sizeof(x11wasm_browserNamedColors[0]);
