#ifndef X11WASM_XI_GRABS_H
#define X11WASM_XI_GRABS_H
#include <X11/Xlib.h>

/* Hooks for the core pointer and keyboard to participate in XI SyncAll. */
int BrowserXIIsFrozen(XID device);
int BrowserXIGrabStatus(Display *requester, XID device);
void BrowserXICoreGrabReported(Display *owner, int keyboard);
void BrowserXICoreGrabEnded(int keyboard);
void BrowserXIResetGrabs(void);
#endif
