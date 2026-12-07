#ifndef X11WASM_LIBX11_XIINT_H
#define X11WASM_LIBX11_XIINT_H

#include "XlibInt.h"
#include <X11/extensions/XInput.h>
#include <X11/extensions/XIproto.h>

enum {
    BROWSER_XI_OPCODE = X11_WASM_XINPUT_MAJOR_OPCODE,
    BROWSER_XI_EVENT = 82,
    BROWSER_XI_ERROR = 160,
    BROWSER_XI_CORE_POINTER = 2,
    BROWSER_XI_CORE_KEYBOARD = 3,
    BROWSER_XI_POINTER = 4,
    BROWSER_XI_KEYBOARD = 5
};

extern XID BrowserXiCorePointer;
extern XID BrowserXiCoreKeyboard;

/* A public libXi call owns one request from dispatch through every return
 * path. Clang's cleanup runs SyncHandle semantics after outputs are ready.
 * Raw wire dispatch and helpers that only inspect local data own no scope. */
unsigned long BrowserXiBeginRequest(Display **display);
void BrowserXiEndRequest(unsigned long *clientId);
#define BROWSER_XI_REQUEST(display, absent) \
    if (!BrowserExtensionEnabled(BROWSER_XI_OPCODE)) return absent; \
    unsigned long xiRequestClient __attribute__((cleanup(BrowserXiEndRequest))) = \
            BrowserXiBeginRequest(&(display))

int BrowserXiIsPointer(XID id);
int BrowserXiIsKeyboard(XID id);
int BrowserXiRequireDevice(Display *display, XID id, int minor);
int BrowserXiError(Display *display, int code, XID value, int minor);
int BrowserXiCloseDevice(Display *display, XID id);

#endif
