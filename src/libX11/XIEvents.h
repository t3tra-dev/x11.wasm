#ifndef X11WASM_XI_EVENTS_H
#define X11WASM_XI_EVENTS_H

#include "XiInt.h"

typedef struct {
    XID device;
    int type;
    unsigned detail, coreState;
    int rootX, rootY;
    Window root, pointer;
    Time time;
    int firstAxis, axesCount, axes[6];
} XiRawInput;

int BrowserXIClassMask(Display *, XID, int, const XEventClass *, int, unsigned *);
Window BrowserXIEventTarget(const XiRawInput *, Window *);
Window BrowserXIInputTarget(XID, int, int, Window *);
int BrowserXIDeliverInput(const XiRawInput *, Display *, Window, Bool, unsigned, Bool);
int BrowserXIHandleInput(const XiRawInput *);
void BrowserXIImplicitGrab(Display *, XID, Window, Bool, unsigned, Time);
int BrowserXIGrabStatus(Display *, XID);
void BrowserXICleanupGrabs(Display *, XID, Window, Bool);

int BrowserXIInput(XID, int, unsigned, unsigned, int, int, Time, int, int, const int *);
int BrowserQueueCorePointerInput(int, unsigned, unsigned, unsigned, int, int, unsigned);
void BrowserXICloseInputDevice(Display *, XID);
void BrowserXICloseInputClient(Display *);
void BrowserXIResetInput(void);
void BrowserXIDestroyInputWindow(Window);
void BrowserXIUnmapInputWindow(Window);
int BrowserXIRouteSynthetic(Display *, XDevice *, Window, Bool, int, XEventClass *,
        void (*)(Display *, void *), void *);
void BrowserXINotify(XID, Window, XEvent *);
void BrowserXIFocusTransition(XID, Window, Window, Time, int);
void BrowserXIStateNotify(XID, Window, Time);
void BrowserXIResetMotionHint(Display *, XID);

#endif
