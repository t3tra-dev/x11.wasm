#ifndef X11WASM_XTEST_DEVICE_H
#define X11WASM_XTEST_DEVICE_H

#include <X11/Xlib.h>
#include <stdint.h>

/* XTEST provides the core input and timing operations; XI owns device state. */
typedef struct {
    int (*coreInput)(Display *, int, unsigned, Window, int, int, uint32_t);
    int (*delay)(Display *, uint32_t);
} BrowserXTestDeviceCallbacks;

typedef int BrowserXIFakeDeviceInputFn(const BrowserXTestDeviceCallbacks *,
        Display *, XID, int, unsigned, int, int, const int *, uint32_t);

extern BrowserXIFakeDeviceInputFn BrowserXIFakeDeviceInput;

#endif
