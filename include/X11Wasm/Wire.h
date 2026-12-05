#ifndef X11_WASM_WIRE_H
#define X11_WASM_WIRE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Byte-stream endpoint on the same server as XOpenDisplay. Start with the
 * X11 connection prefix. Reads are nonblocking, and may return short. */
typedef struct X11WasmWire X11WasmWire;
X11WasmWire *X11WasmWireOpen(void);
int X11WasmWireWrite(X11WasmWire *wire, const void *bytes, size_t length);
size_t X11WasmWireRead(X11WasmWire *wire, void *bytes, size_t capacity);
size_t X11WasmWirePending(const X11WasmWire *wire);
int X11WasmWireClosed(const X11WasmWire *wire);
void X11WasmWireClose(X11WasmWire *wire);

#ifdef __cplusplus
}
#endif
#endif
