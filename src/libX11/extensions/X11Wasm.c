#include "XlibInt.h"

int
X11WasmInstallBrowserMarker(void)
{
    static const X11WasmExtensionInfo marker = {
        X11_WASM_EXTENSION_NAME, X11_WASM_EXTENSION_MAJOR_OPCODE, 0, 0
    };
    return X11WasmRegisterExtension(&marker, NULL, NULL);
}
