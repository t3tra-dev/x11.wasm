#include "browser/EventInt.h"
#include "browser/ScreenSaverHooks.h"

unsigned long
BrowserScreenSaverIdle(void)
{
    int idle = X11WasmJsGetUserIdleTime();

    return (idle > 0) ? (unsigned long)idle : 0UL;
}

static void NotifyScreenSaver(int state, Bool forced)
{
    const BrowserScreenSaverHooks *hooks = BrowserScreenSaverExtension();
    if (hooks) hooks->notify(state, forced);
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
	    NotifyScreenSaver(ScreenSaverOn, True);
	}
    } else {
	x11wasm_browserDisplay.screenSaverActive = 0;
	x11wasm_browserDisplay.screenSaverActivatedIdle = 0UL;
	x11wasm_browserDisplay.screenSaverTimerResetIdle = idle;
	if (wasActive) {
	    NotifyScreenSaver(ScreenSaverOff, True);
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
	NotifyScreenSaver(ScreenSaverOff, False);
	(void)X11WasmJsForceScreenSaver(ScreenSaverReset);
    }
}
