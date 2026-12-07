#include "XlibInt.h"

const X11WasmKeySymName x11wasm_browserKeySymNames[] = {
#include "tables/KeySyms.inc"
};
const size_t x11wasm_browserKeySymNameCount = sizeof(x11wasm_browserKeySymNames) / sizeof(x11wasm_browserKeySymNames[0]);

const X11WasmNamedColor x11wasm_browserNamedColors[] = {
#include "tables/XColors.inc"
};
const size_t x11wasm_browserNamedColorCount = sizeof(x11wasm_browserNamedColors) / sizeof(x11wasm_browserNamedColors[0]);
