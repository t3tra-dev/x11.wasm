#ifndef X11WASM_BROWSER_XINPUT_HOOKS_H
#define X11WASM_BROWSER_XINPUT_HOOKS_H

#include "XlibInt.h"
#include "extensions/XTestDevice.h"
#include <X11Wasm/Wire.h>

/* Core owns the input devices, focus path and wire connection. An installed
 * XInput extension observes those transitions and owns its extra devices. */
typedef struct {
    int (*pointerInput)(int type, unsigned detail, unsigned state, int x, int y, Time time);
    int (*keyInput)(int type, unsigned code, unsigned state, int x, int y, Time time);
    int (*grabStatus)(Display *, BrowserGrabDevice);
    int (*frozen)(BrowserGrabDevice);
    void (*grabReported)(Display *, int keyboard);
    void (*grabEnded)(int keyboard);
    void (*enter)(Window, Time);
    void (*coreFocus)(Window from, Window to, Time, int mode);
    void (*deviceFocus)(XID, Window, int type, int detail, Time, int mode);
    void (*unmapWindow)(Window);
    void (*destroyWindow)(Window);
    void (*closeClient)(BrowserClient *);
    void (*reset)(void);
    int (*writeEvent)(X11WasmWire *, const XEvent *);
    const char *(*errorText)(int);
    int (*errorCode)(const char *, int *);
    BrowserXIFakeDeviceInputFn *fakeDeviceInput;
} BrowserXInputHooks;

static inline const BrowserXInputHooks *BrowserXInputExtension(void)
{
    return X11WasmExtensionHooks(X11_WASM_XINPUT_MAJOR_OPCODE);
}
#endif
