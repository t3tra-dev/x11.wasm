#include "browser/EventInt.h"

unsigned long
BrowserScreenSaverIdle(void)
{
    int idle = X11WasmJsGetUserIdleTime();

    return (idle > 0) ? (unsigned long)idle : 0UL;
}

static int
BrowserQueueScreenSaverNotify(
    int state,
    int forced)
{
    XEvent event;
    XScreenSaverNotifyEvent *notifyPtr;

    BrowserSetCommonEventFields(&event,
	    X11_WASM_SCREENSAVER_EVENT_BASE + ScreenSaverNotify,
	    x11wasm_browserDisplay.rootWindow, CurrentTime);
    notifyPtr = (XScreenSaverNotifyEvent *)&event;
    notifyPtr->root = x11wasm_browserDisplay.rootWindow;
    notifyPtr->state = state;
    notifyPtr->kind = ScreenSaverInternal;
    notifyPtr->forced = forced ? True : False;
    notifyPtr->time = x11wasm_eventTime;
    int delivered = 0;
    for (BrowserClient *c = &x11wasm_primaryClient; c; c = c->next) {
        if (c->screenSaverMask & ScreenSaverNotifyMask)
            delivered |= BrowserEnqueue(c, &event, 0, 0);
    }
    return delivered;
}

void
BrowserForceScreenSaverMode(
    int mode)
{
    unsigned long idle = BrowserScreenSaverIdle();
    int wasActive = x11wasm_browserDisplay.screenSaverActive;

    if (mode == ScreenSaverActive) {
	if (!x11wasm_browserDisplay.screenSaverActive) {
	    x11wasm_browserDisplay.screenSaverActivatedIdle = idle;
	}
	x11wasm_browserDisplay.screenSaverActive = 1;
	if (!wasActive) {
	    (void)BrowserQueueScreenSaverNotify(ScreenSaverOn, True);
	}
    } else {
	x11wasm_browserDisplay.screenSaverActive = 0;
	x11wasm_browserDisplay.screenSaverActivatedIdle = 0UL;
	x11wasm_browserDisplay.screenSaverTimerResetIdle = idle;
	if (wasActive) {
	    (void)BrowserQueueScreenSaverNotify(ScreenSaverOff, True);
	}
    }
    (void)X11WasmJsForceScreenSaver(mode);
}

void
BrowserResetScreenSaverForInput(void)
{
    int wasActive = x11wasm_browserDisplay.screenSaverActive;

    x11wasm_browserDisplay.screenSaverActive = 0;
    x11wasm_browserDisplay.screenSaverActivatedIdle = 0UL;
    x11wasm_browserDisplay.screenSaverTimerResetIdle = BrowserScreenSaverIdle();
    if (wasActive) {
	(void)BrowserQueueScreenSaverNotify(ScreenSaverOff, False);
	(void)X11WasmJsForceScreenSaver(ScreenSaverReset);
    }
}
