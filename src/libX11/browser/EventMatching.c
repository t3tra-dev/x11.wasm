#include "XlibInt.h"

int
BrowserPopEvent(
    XEvent *eventPtr,
    int *internalPtr)
{
    return BrowserTakeQueuedEvent(&x11wasm_browserDisplay.display, NULL, NULL, 1,
	    eventPtr, internalPtr, NULL);
}

void
BrowserClearEventQueue(void)
{
    BrowserClearClientQueue(&x11wasm_primaryClient);
}

int
BrowserWindowMaskQueuedEvent(
    Display *display,
    XEvent *eventPtr,
    XPointer arg)
{
    const long *matchPtr = (const long *)arg;
    Window window = (Window)matchPtr[0];
    long mask = matchPtr[1];

    (void)display;
    return BrowserEventMatchesWindowMask(eventPtr, window, mask);
}

int
BrowserTakeQueuedEvent(
    Display *display,
    X11WasmQueuedEventPredicate predicate,
    XPointer arg,
    int remove,
    XEvent *eventPtr,
    int *internalPtr,
    uint64_t *checkedThrough)
{
    int offset;
    uint64_t previous = checkedThrough ? *checkedThrough : 0;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    BrowserClient *client = BrowserClientForDisplay(display);
    if (client == NULL) {
        return 0;
    }
    if (checkedThrough) *checkedThrough = client->lastQueueSerial;
    for (offset = 0; offset < display->qlen; offset++) {
	int index = (client->head + offset) % client->capacity;

	if (client->queue[index].queueSerial <= previous) continue;
	if ((predicate != NULL)
		&& !predicate(display, &client->queue[index].event, arg)) {
	    continue;
	}
	if (eventPtr != NULL) {
	    *eventPtr = client->queue[index].event;
	}
	if (internalPtr != NULL) {
	    *internalPtr = client->queue[index].internal;
	}
	if (remove) {
	    if (offset == 0) {
		client->head = (client->head + 1) % client->capacity;
	    } else {
		while (offset < display->qlen - 1) {
		    int dest = (client->head + offset) % client->capacity;
		    int src = (client->head + offset + 1) % client->capacity;

		    client->queue[dest] = client->queue[src];
		    offset++;
		}
	    }
	    display->qlen--;
	}
	return 1;
    }
    if (eventPtr != NULL) {
	memset(eventPtr, 0, sizeof(XEvent));
    }
    if (internalPtr != NULL) {
	*internalPtr = 0;
    }
    return 0;
}

int
BrowserPopMatchingEvent(
    Window window,
    long mask,
    XEvent *eventPtr)
{
    long match[2];

    match[0] = (long)window;
    match[1] = mask;
    return BrowserTakeQueuedEvent(&x11wasm_browserDisplay.display,
	    BrowserWindowMaskQueuedEvent, (XPointer)match, 1, eventPtr, NULL, NULL);
}
