#include "XlibInt.h"

int
BrowserRequestTimeIsValid(
    Time time,
    Time lastChangeTime)
{
    if (time == CurrentTime) {
	return 1;
    }
    if ((lastChangeTime != CurrentTime) && ((int32_t)(time - lastChangeTime) < 0)) {
	return 0;
    }
    if ((int32_t)(time - x11wasm_eventTime) > 0) {
	return 0;
    }
    return 1;
}

Time
BrowserRequestEffectiveTime(
    Time time)
{
    if (time != CurrentTime) {
        return time;
    }
    /* Requests using CurrentTime can change the last-grab or last-focus
     * timestamp even between two event deliveries. Zero is reserved. */
    if (++x11wasm_eventTime == CurrentTime) {
        ++x11wasm_eventTime;
    }
    return x11wasm_eventTime;
}

int
BrowserFlushToJs(
    Display *display)
{
    BrowserFlushPixmapRequests(display);
    if (display == &x11wasm_browserDisplay.display) {
	x11wasm_browserDisplay.flushSerial++;
	BrowserSyncRequestState(display);
    }
    return X11WasmJsFlush();
}

void
BrowserSyncRequestState(
    Display *display)
{
    if (display == &x11wasm_browserDisplay.display) {
	(void)X11WasmJsSetRequestState(
		(unsigned int)LastKnownRequestProcessed(display),
		(unsigned int)x11wasm_browserDisplay.flushSerial,
		(unsigned int)x11wasm_browserDisplay.syncSerial);
    }
}

void
BrowserSyncSynchronizeState(
    Display *display)
{
    if (display == &x11wasm_browserDisplay.display) {
	(void)X11WasmJsSetSynchronizeState(x11wasm_primaryClient.synchronize != 0);
    }
}

int
BrowserSynchronizedAfterFunction(
    Display *display)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (display == &x11wasm_browserDisplay.display) {
	x11wasm_browserDisplay.syncSerial++;
    }
    return BrowserFlushToJs(display);
}

int
BrowserInvokeAfterFunction(
    Display *display)
{
    XAfterFunction afterFunction;
    int result;

    BrowserClient *client = BrowserClientForDisplay(display);
    if (!client || client->closing || !client->afterFunction || client->runningAfterFunction) return Success;
    afterFunction = client->afterFunction;
    client->runningAfterFunction = 1;
    result = afterFunction(display);
    if (BrowserClientForDisplay(display) == client) client->runningAfterFunction = 0;
    return result;
}

int
BrowserCompleteRequest(
    Display *display,
    int flush)
{
    int result = Success;
    int afterResult;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    BrowserFlushPixmapRequests(display);
    LastKnownRequestProcessed(display)++;
    if (flush) {
	result = BrowserFlushToJs(display);
    } else {
	BrowserSyncRequestState(display);
    }
    afterResult = BrowserInvokeAfterFunction(display);
    return (result != Success) ? result : afterResult;
}
