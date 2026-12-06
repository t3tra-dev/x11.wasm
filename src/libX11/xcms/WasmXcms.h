#ifndef X11WASM_XCMS_PRIVATE_H
#define X11WASM_XCMS_PRIVATE_H

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xmd.h>
#include <stdlib.h>
#include <string.h>

#define Xmalloc malloc
#define Xcalloc calloc
#define Xfree free
#define Xmallocarray(n, size) calloc((n), (size))
#define _XFopenFile fopen
#define XCMSDIR "/usr/share/X11"
#define LockDisplay(dpy) XLockDisplay(dpy)
#define UnlockDisplay(dpy) XUnlockDisplay(dpy)
/* Xlib requests in this port are processed synchronously. */
#define SyncHandle() ((void)0)

void _XcmsWasmRelease(Display *, Colormap);
void _XcmsFreeDefaultCCCs(Display *);
void _XcmsFreeIntensityMaps(Display *);

#endif
