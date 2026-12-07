#include "protocol-server/WireInt.h"

static void Enable(X11WasmWire *wire, const unsigned char *request, size_t size)
{
    if (request[1] != 0) {
        WireError(wire, BadRequest, 0);
        return;
    }
    if (size != 4) {
        WireError(wire, BadLength, 0);
        return;
    }
    unsigned char *reply = WireReply(wire, 0);
    if (reply) {
        wire->bigRequests = 1;
        WirePut32(wire, reply + 8, X11_WASM_EXTENDED_MAX_REQUEST_SIZE);
    }
}

int X11WasmInstallBigRequests(void)
{
    static const X11WasmExtensionInfo info = {
        X11_WASM_BIG_REQUESTS_EXTENSION_NAME, X11_WASM_BIG_REQUESTS_MAJOR_OPCODE, 0, 0
    };
    return X11WasmRegisterExtension(&info, Enable, NULL);
}
