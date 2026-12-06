#include "XlibInt.h"

void
BrowserRecordPointerMotion(
    int rootX,
    int rootY,
    Time time)
{
    int index;

    BrowserInitDisplay();
    if (time == CurrentTime) {
	time = x11wasm_eventTime;
    }
    if (x11wasm_browserDisplay.motionHistoryCount < X11_WASM_MOTION_BUFFER_SIZE) {
	index = (x11wasm_browserDisplay.motionHistoryStart
		+ x11wasm_browserDisplay.motionHistoryCount)
		% X11_WASM_MOTION_BUFFER_SIZE;
	x11wasm_browserDisplay.motionHistoryCount++;
    } else {
	index = x11wasm_browserDisplay.motionHistoryStart;
	x11wasm_browserDisplay.motionHistoryStart =
		(x11wasm_browserDisplay.motionHistoryStart + 1)
		% X11_WASM_MOTION_BUFFER_SIZE;
    }
    x11wasm_browserDisplay.motionHistory[index].time = time;
    x11wasm_browserDisplay.motionHistory[index].screen = x11wasm_browserDisplay.pointerScreen;
    x11wasm_browserDisplay.motionHistory[index].rootX = rootX;
    x11wasm_browserDisplay.motionHistory[index].rootY = rootY;
}

static int
BrowserMotionEventInRange(
    Time time,
    Time start,
    Time stop)
{
    return (int32_t)(time - start) >= 0 && (int32_t)(stop - time) >= 0;
}

static int
BrowserMotionRecordMatchesWindow(
    X11WasmResource *resourcePtr,
    X11WasmMotionRecord *recordPtr,
    Time start,
    Time stop,
    int *xPtr,
    int *yPtr)
{
    int x;
    int y;

    if (recordPtr->screen != resourcePtr->screen
	    || !BrowserMotionEventInRange(recordPtr->time, start, stop)) {
	return 0;
    }
    BrowserWindowCoordinatesFromRoot((Window)resourcePtr->id, recordPtr->rootX,
	    recordPtr->rootY, &x, &y);
    int border = (int)resourcePtr->borderWidth;
    if (x < -border || y < -border || x >= (int)resourcePtr->width + border
            || y >= (int)resourcePtr->height + border) {
	return 0;
    }
    if (xPtr != NULL) {
	*xPtr = x;
    }
    if (yPtr != NULL) {
	*yPtr = y;
    }
    return 1;
}

XTimeCoord *
XGetMotionEvents(
    Display *display,
    Window window,
    Time start,
    Time stop,
    int *neventsReturn)
{
    X11WasmResource *resourcePtr;
    XTimeCoord *events;
    int count = 0;
    int i;
    int out = 0;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (neventsReturn != NULL) {
	*neventsReturn = 0;
    }
    start = BrowserRequestEffectiveTime(start);
    stop = BrowserRequestEffectiveTime(stop);
    resourcePtr = BrowserWindowResourceOrError(&display, window,
	    X11_WASM_XREQ_GET_MOTION_EVENTS);
    if (resourcePtr == NULL) {
	return NULL;
    }
    Time now = x11wasm_eventTime;
    if (start == CurrentTime) start = now;
    if (stop == CurrentTime || (int32_t)(stop - now) > 0) stop = now;
    if ((BrowserClientForDisplay(display) == NULL)
	    || (x11wasm_browserDisplay.motionHistoryCount == 0)
	    || (int32_t)(start - stop) > 0 || (int32_t)(start - now) > 0) {
	(void)XNoOp(display);
	return NULL;
    }
    for (i = 0; i < x11wasm_browserDisplay.motionHistoryCount; i++) {
	int index = (x11wasm_browserDisplay.motionHistoryStart + i)
		% X11_WASM_MOTION_BUFFER_SIZE;
	X11WasmMotionRecord *recordPtr =
		&x11wasm_browserDisplay.motionHistory[index];

	if (BrowserMotionRecordMatchesWindow(resourcePtr, recordPtr, start, stop,
		NULL, NULL)) {
	    count++;
	}
    }
    if (count == 0) {
	(void)XNoOp(display);
	return NULL;
    }
    events = (XTimeCoord *)ckalloc(sizeof(XTimeCoord) * (size_t)count);
    for (i = 0; i < x11wasm_browserDisplay.motionHistoryCount; i++) {
	int index = (x11wasm_browserDisplay.motionHistoryStart + i)
		% X11_WASM_MOTION_BUFFER_SIZE;
	X11WasmMotionRecord *recordPtr =
		&x11wasm_browserDisplay.motionHistory[index];
	int x;
	int y;

	if (!BrowserMotionRecordMatchesWindow(resourcePtr, recordPtr, start, stop,
		&x, &y)) {
	    continue;
	}
	events[out].time = recordPtr->time;
	events[out].x = BrowserClampShort(x);
	events[out].y = BrowserClampShort(y);
	out++;
    }
    if (neventsReturn != NULL) {
	*neventsReturn = count;
    }
    (void)XNoOp(display);
    return events;
}
