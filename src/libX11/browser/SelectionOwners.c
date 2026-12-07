#include "XlibInt.h"

void
BrowserSyncSelectionOwner(
    Atom selection,
    Window owner,
    Time time)
{
    char *selectionName = XGetAtomName(&x11wasm_browserDisplay.display, selection);

    if (selectionName == NULL) {
	return;
    }
    (void)X11WasmJsSetSelectionOwner(selectionName,
	    (int)strlen(selectionName), owner != None ? BrowserJsXId(owner) : 0,
	    (unsigned int)BrowserSelectionEventTime(time));
    XFree(selectionName);
}

X11WasmSelectionOwner *
BrowserFindSelectionOwner(
    Atom selection)
{
    X11WasmSelectionOwner *ownerPtr;

    for (ownerPtr = x11wasm_selectionOwnerList; ownerPtr != NULL;
	    ownerPtr = ownerPtr->nextPtr) {
	if (ownerPtr->selection == selection) {
	    return ownerPtr;
	}
    }
    return NULL;
}

X11WasmSelectionOwner *
BrowserCreateSelectionOwner(
    Atom selection)
{
    X11WasmSelectionOwner *ownerPtr = BrowserFindSelectionOwner(selection);

    if (ownerPtr != NULL) {
	return ownerPtr;
    }
    ownerPtr = (X11WasmSelectionOwner *)ckalloc(
	    sizeof(X11WasmSelectionOwner));
    memset(ownerPtr, 0, sizeof(X11WasmSelectionOwner));
    ownerPtr->selection = selection;
    ownerPtr->nextPtr = x11wasm_selectionOwnerList;
    x11wasm_selectionOwnerList = ownerPtr;
    return ownerPtr;
}

void
BrowserDeleteSelectionOwner(
    Atom selection)
{
    X11WasmSelectionOwner **linkPtr = &x11wasm_selectionOwnerList;

    while (*linkPtr != NULL) {
	X11WasmSelectionOwner *ownerPtr = *linkPtr;

	if (ownerPtr->selection == selection) {
	    *linkPtr = ownerPtr->nextPtr;
	    ckfree(ownerPtr);
	    return;
	}
	linkPtr = &ownerPtr->nextPtr;
    }
}

static void
BrowserForgetSelectionOwners(Window window, BrowserClient *client)
{
    X11WasmSelectionOwner **linkPtr = &x11wasm_selectionOwnerList;

    while (*linkPtr != NULL) {
	X11WasmSelectionOwner *ownerPtr = *linkPtr;

	if (ownerPtr->owner == window || ownerPtr->client == client) {
	    BrowserFailQueuedSelectionRequestsForOwner(ownerPtr->owner, ownerPtr->selection);
	    BrowserSyncSelectionOwner(ownerPtr->selection, None, x11wasm_eventTime);
	    *linkPtr = ownerPtr->nextPtr;
	    ckfree(ownerPtr);
	    continue;
	}
	linkPtr = &ownerPtr->nextPtr;
    }
}

void
BrowserDeleteSelectionOwnersForWindow(Window window)
{
    BrowserForgetSelectionOwners(window, NULL);
}

void
BrowserForgetClientSelections(BrowserClient *client)
{
    BrowserForgetSelectionOwners(None, client);
}

Window
BrowserSelectionOwnerWindow(
    Atom selection)
{
    X11WasmSelectionOwner *ownerPtr = BrowserFindSelectionOwner(selection);

    if ((ownerPtr == NULL) || (ownerPtr->owner == None)) {
	return None;
    }
    if (BrowserWindowResource(ownerPtr->owner) == NULL) {
	BrowserSyncSelectionOwner(selection, None, x11wasm_eventTime);
	BrowserDeleteSelectionOwner(selection);
	return None;
    }
    return ownerPtr->owner;
}

Time
BrowserSelectionEventTime(
    Time time)
{
    return (time == CurrentTime) ? x11wasm_eventTime : time;
}

int
BrowserQueueSelectionClear(
    BrowserClient *client,
    Window owner,
    Atom selection,
    Time time,
    unsigned long serial)
{
    XEvent event;

    if ((owner == None) || (BrowserWindowResource(owner) == NULL)) {
	return 0;
    }
    BrowserSetCommonEventFields(&event, SelectionClear, owner, time);
    event.xselectionclear.serial = serial;
    event.xselectionclear.window = owner;
    event.xselectionclear.selection = selection;
    event.xselectionclear.time = BrowserSelectionEventTime(time);
    return BrowserEnqueue(client, &event, 0, 0);
}

int
BrowserQueueSelectionNotify(
    BrowserClient *client,
    Window requestor,
    Atom selection,
    Atom target,
    Atom property,
    Time time)
{
    XEvent event;

    BrowserSetCommonEventFields(&event, SelectionNotify, requestor, time);
    event.xselection.requestor = requestor;
    event.xselection.selection = selection;
    event.xselection.target = target;
    event.xselection.property = property;
    /* The requestor matches this reply against the original conversion,
     * including CurrentTime when the client sent it verbatim. */
    event.xselection.time = time;
    return BrowserEnqueue(client, &event, 0, 0);
}

void
BrowserFailQueuedSelectionRequestsForOwner(
    Window owner, Atom selection)
{
    for (BrowserClient *client = &x11wasm_primaryClient; client; client = client->next) {
        for (int offset = 0; offset < client->display->qlen; offset++) {
            int index = (client->head + offset) % client->capacity;
            XEvent *event = &client->queue[index].event;
            if (event->type != SelectionRequest || event->xselectionrequest.owner != owner
                    || event->xselectionrequest.selection != selection) {
                continue;
            }
            XSelectionRequestEvent request = event->xselectionrequest;
            BrowserClient *requestor = BrowserClientForId(client->queue[index].requestorId);
            if (requestor == client) {
                BrowserSetCommonEventFields(event, SelectionNotify, request.requestor, request.time);
                event->xselection.display = client->display;
                event->xselection.selection = request.selection;
                event->xselection.target = request.target;
                event->xselection.property = None;
                event->xselection.time = request.time;
            } else {
                for (int pos = offset; pos + 1 < client->display->qlen; pos++) {
                    client->queue[(client->head + pos) % client->capacity] =
                        client->queue[(client->head + pos + 1) % client->capacity];
                }
                client->display->qlen--;
                offset--;
                if (requestor) {
                    BrowserQueueSelectionNotify(requestor, request.requestor, request.selection,
                            request.target, None, request.time);
                }
            }
        }
    }
}

int
BrowserQueueSelectionRequest(
    BrowserClient *client,
    Window owner,
    Window requestor,
    Atom selection,
    Atom target,
    Atom property,
    Time time)
{
    XEvent event;

    if ((owner == None) || (BrowserWindowResource(owner) == NULL)) {
	return 0;
    }
    BrowserSetCommonEventFields(&event, SelectionRequest, owner, time);
    event.xselectionrequest.owner = owner;
    event.xselectionrequest.requestor = requestor;
    event.xselectionrequest.selection = selection;
    event.xselectionrequest.target = target;
    event.xselectionrequest.property = property;
    event.xselectionrequest.time = time;
    X11WasmSelectionOwner *record = BrowserFindSelectionOwner(selection);
    if (!record || !BrowserEnqueue(record->client, &event, 0, 0)) return 0;
    BrowserClient *recipient = record->client;
    int tail = (recipient->head + recipient->display->qlen - 1) % recipient->capacity;
    recipient->queue[tail].requestorId = client->id;
    return 1;
}
