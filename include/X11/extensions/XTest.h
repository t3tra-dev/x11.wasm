#ifndef _XTEST_H_
#define _XTEST_H_

#include <X11/Xlib.h>
#include <X11/extensions/xtestconst.h>
#include <X11/extensions/XInput.h>

_XFUNCPROTOBEGIN
Bool XTestQueryExtension(Display *, int *, int *, int *, int *);
Bool XTestCompareCursorWithWindow(Display *, Window, Cursor);
Bool XTestCompareCurrentCursorWithWindow(Display *, Window);
int XTestFakeKeyEvent(Display *, unsigned int, Bool, unsigned long);
int XTestFakeButtonEvent(Display *, unsigned int, Bool, unsigned long);
int XTestFakeMotionEvent(Display *, int, int, int, unsigned long);
int XTestFakeRelativeMotionEvent(Display *, int, int, unsigned long);
int XTestFakeDeviceKeyEvent(Display *, XDevice *, unsigned int, Bool, int *, int, unsigned long);
int XTestFakeDeviceButtonEvent(Display *, XDevice *, unsigned int, Bool, int *, int, unsigned long);
int XTestFakeDeviceMotionEvent(Display *, XDevice *, Bool, int, int *, int, unsigned long);
int XTestFakeProximityEvent(Display *, XDevice *, Bool, int *, int, unsigned long);
int XTestGrabControl(Display *, Bool);
void XTestSetGContextOfGC(GC, GContext);
void XTestSetVisualIDOfVisual(Visual *, VisualID);
Status XTestDiscard(Display *);
_XFUNCPROTOEND
#endif
