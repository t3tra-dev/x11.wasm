#include "protocol-server/WireInt.h"
#include "browser/ScreenSaverHooks.h"
#include "browser/XInputHooks.h"

typedef struct {
    BrowserClient client;
    Display display;
    Screen screens[];
} BrowserOpenedDisplay;

/* The embedding API exposes one stable Display. The first XOpenDisplay uses
 * that connection, so host input and an existing single-client app agree. */
BrowserClient x11wasm_primaryClient = {
    .display = &x11wasm_browserDisplay.display, .id = 1
};
static enum { PrimaryImplicit, PrimaryOpen, PrimaryClosed } primaryState = PrimaryImplicit;

BrowserClient *
BrowserClientForDisplay(Display *display)
{
    if (display == NULL) return &x11wasm_primaryClient;
    for (BrowserClient *c = &x11wasm_primaryClient; c; c = c->next) {
        if (c->display == display) return c;
    }
    return NULL;
}

BrowserClient *
BrowserClientForId(unsigned long id)
{
    for (BrowserClient *c = &x11wasm_primaryClient; c; c = c->next) {
        if (c->id == id) return c;
    }
    return NULL;
}

Display *
BrowserOpenConnection(const char *name)
{
    char *displayName = BrowserDisplayName(XDisplayName(name));
    if (!displayName) return NULL;
    Display *primary = X11WasmGetDisplay(NULL);
    if (primaryState != PrimaryOpen) {
        if (primaryState == PrimaryClosed) {
            BrowserClearClientQueue(&x11wasm_primaryClient);
            BrowserDeleteGCClip(primary->screens[0].default_gc);
            BrowserDeleteGCDashes(primary->screens[0].default_gc);
            BrowserInitGC(&x11wasm_browserDisplay.defaultGC);
            primary->screens[0].default_gc->foreground = primary->screens[0].black_pixel;
            primary->screens[0].default_gc->background = primary->screens[0].white_pixel;
            x11wasm_browserDisplay.defaultGCContext = X11WasmAllocXId(primary);
            for (int i = 1; i < primary->nscreens; i++)
                primary->screens[i].default_gc = BrowserCreateScreenGC(&primary->screens[i]);
        }
        primaryState = PrimaryOpen;
        primary->display_name = displayName;
        primary->default_screen = BrowserDisplayScreenNumber(name);
        primary->xdefaults = BrowserCopyStringProperty(
                &x11wasm_browserDisplay.rootResource, XA_RESOURCE_MANAGER);
        primary->request = 0;
        return primary;
    }
    Display *display = BrowserOpenAdditionalConnection();
    if (display) {
        display->display_name = displayName;
        display->default_screen = BrowserDisplayScreenNumber(name);
    }
    return display;
}

Display *
BrowserOpenAdditionalConnection(void)
{
    Display *primary = x11wasm_primaryClient.display;
    BrowserOpenedDisplay *opened = calloc(1, sizeof(*opened) + primary->nscreens * sizeof(Screen));
    if (!opened) return NULL;
    BrowserClient *client = &opened->client;
    client->display = &opened->display;
    client->id = x11wasm_browserDisplay.nextClientSerial++;
    opened->display = *primary;
    memset(&opened->display.cms, 0, sizeof(opened->display.cms));
    memcpy(opened->screens, primary->screens, primary->nscreens * sizeof(Screen));
    opened->display.screens = opened->screens;
    opened->display.default_screen = 0;
    opened->display.db = NULL;
    opened->display.qlen = 0;
    opened->display.request = 0;
    opened->display.xdefaults = NULL;
    client->next = x11wasm_primaryClient.next;
    x11wasm_primaryClient.next = client;
    for (int i = 0; i < primary->nscreens; i++) {
        Screen *screen = &opened->screens[i];
        screen->display = client->display;
        screen->default_gc = BrowserCreateScreenGC(screen);
        if (!screen->default_gc) {
            while (i > 0) XFreeGC(client->display, opened->screens[--i].default_gc);
            x11wasm_primaryClient.next = client->next;
            free(opened);
            return NULL;
        }
    }
    opened->display.xdefaults = BrowserCopyStringProperty(
            &x11wasm_browserDisplay.rootResource, XA_RESOURCE_MANAGER);
    return client->display;
}

void
BrowserResizeClientScreens(int screen)
{
    Screen *root = &x11wasm_browserDisplay.display.screens[screen];
    for (BrowserClient *c = x11wasm_primaryClient.next; c; c = c->next) {
        Screen *s = &c->display->screens[screen];
        s->width = root->width;
        s->height = root->height;
        s->mwidth = root->mwidth;
        s->mheight = root->mheight;
    }
}

long
BrowserClientMask(X11WasmResource *window, BrowserClient *client)
{
    for (BrowserSubscription *s = window->subscriptions; s; s = s->next) {
        if (s->client == client) return s->mask;
    }
    return NoEventMask;
}

int
BrowserRedirectsRequest(Display *display, X11WasmResource *window, long mask)
{
    return BrowserResourceWantsEvent(window, mask)
            && !(BrowserClientMask(window, BrowserClientForDisplay(display)) & mask);
}

int
BrowserSelectMask(Display *display, X11WasmResource *window, long mask)
{
    BrowserClient *client = BrowserClientForDisplay(display);
    BrowserSubscription **link = &window->subscriptions;
    long others = 0;
    if (!client) return 0;
    for (BrowserSubscription *s = window->subscriptions; s; s = s->next) {
        if (s->client != client) others |= s->mask;
    }
    if (others & mask & (ButtonPressMask | ResizeRedirectMask | SubstructureRedirectMask)) {
        BrowserReportXError(display, BadAccess, window->id,
                X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES, 0);
        return 0;
    }
    while (*link && (*link)->client != client) link = &(*link)->next;
    if (mask) {
        if (!*link) {
            *link = ckalloc(sizeof(**link));
            (*link)->client = client;
            (*link)->next = NULL;
        }
        (*link)->mask = mask;
    } else if (*link) {
        BrowserSubscription *old = *link;
        *link = old->next;
        ckfree(old);
    }
    window->atts.event_mask = others | mask;
    return 1;
}

void
BrowserFreeSubscriptions(X11WasmResource *window)
{
    while (window->subscriptions) {
        BrowserSubscription *s = window->subscriptions;
        window->subscriptions = s->next;
        ckfree(s);
    }
}

void
BrowserClearClientQueue(BrowserClient *client)
{
    if (!client) return;
    client->head = 0;
    client->display->qlen = 0;
    BrowserClearCompositionPayloads(client->id);
}

int
BrowserEnqueue(BrowserClient *client, const XEvent *event, int internal, int prepend)
{
    if (!client) return 0;
    int count = client->display->qlen;
    if (count == client->capacity) {
        if (count > INT_MAX / 2 / (int)sizeof(*client->queue)) return 0;
        int capacity = count ? 2 * count : X11_WASM_EVENT_QUEUE_INITIAL_CAPACITY;
        X11WasmQueuedEvent *queue = ckalloc((size_t)capacity * sizeof(*queue));
        for (int i = 0; i < count; i++) {
            queue[i] = client->queue[(client->head + i) % client->capacity];
        }
        if (client->queue) ckfree(client->queue);
        client->queue = queue;
        client->head = 0;
        client->capacity = capacity;
    }
    int index;
    if (prepend) {
        client->head = (client->head + client->capacity - 1) % client->capacity;
        index = client->head;
    } else {
        index = (client->head + count) % client->capacity;
    }
    client->queue[index].queueSerial = ++client->lastQueueSerial;
    client->queue[index].event = *event;
    client->queue[index].event.xany.display = client->display;
    if (!prepend) client->queue[index].event.xany.serial = client->wire
            ? client->wire->sequence : LastKnownRequestProcessed(client->display);
    client->queue[index].requestorId = 0;
    client->queue[index].internal = internal;
    client->display->qlen++;
    X11WasmJsNotifyEvent(client->id, 1);
    return 1;
}

int
BrowserDeliverEvent(XEvent *event, Window target, long mask, int internal)
{
    X11WasmResource *window = BrowserWindowResource(target);
    int delivered = 0;
    if (event->type == MappingNotify && !event->xany.send_event) {
        for (BrowserClient *c = &x11wasm_primaryClient; c; c = c->next) {
            if (c != &x11wasm_primaryClient || primaryState != PrimaryClosed)
                delivered |= BrowserEnqueue(c, event, internal, 0);
        }
    } else if (window && mask) {
        for (BrowserSubscription *s = window->subscriptions; s; s = s->next) {
            if (s->mask & mask) delivered |= BrowserEnqueue(s->client, event, internal, 0);
        }
    } else if (window) {
        BrowserClient *owner = BrowserIsRoot(window)
                ? &x11wasm_primaryClient : BrowserClientForId(window->clientSerial);
        return BrowserEnqueue(owner, event, internal, 0);
    }
    return delivered;
}

/* On a retained connection, destruction (including processing its save-set)
 * is deferred until KillClient or the next server reset. */
typedef struct RetainedSaveSet {
    unsigned long owner;
    int mode;
    BrowserSavedWindow *windows;
    struct RetainedSaveSet *next;
} RetainedSaveSet;

static RetainedSaveSet *retainedSaveSets;

static void
ChangeSavedWindow(BrowserSavedWindow **link, Window window, int insert)
{
    while (*link && (*link)->window != window) link = &(*link)->next;
    if (insert && !*link) {
        *link = ckalloc(sizeof(**link));
        (*link)->window = window;
        (*link)->next = NULL;
    } else if (!insert && *link) {
        BrowserSavedWindow *entry = *link;
        *link = entry->next;
        ckfree(entry);
    }
}

void
BrowserSaveWindow(BrowserClient *client, Window window, int insert)
{
    ChangeSavedWindow(&client->saveSet, window, insert);
}

void
BrowserForgetSavedWindow(Window window)
{
    for (BrowserClient *c = &x11wasm_primaryClient; c; c = c->next)
        ChangeSavedWindow(&c->saveSet, window, 0);
    for (RetainedSaveSet *s = retainedSaveSets; s; s = s->next)
        ChangeSavedWindow(&s->windows, window, 0);
}

static void
RestoreSavedWindows(Display *display, unsigned long owner, BrowserSavedWindow *windows)
{
    while (windows) {
        Window id = windows->window;
        BrowserSavedWindow *entry = windows;
        windows = entry->next;
        ckfree(entry);
        X11WasmResource *window = BrowserWindowResource(id);
        if (!window) continue;
        X11WasmResource *safeParent = NULL;
        for (X11WasmResource *p = window->parentPtr; p; p = p->parentPtr) {
            if (p->clientSerial == owner) safeParent = p->parentPtr;
        }
        if (safeParent) {
            int x, y, px, py;
            BrowserWindowRootOffset(id, &x, &y);
            BrowserWindowRootOffset(safeParent->id, &px, &py);
            int border = (int)window->borderWidth;
            XReparentWindow(display, id, safeParent->id, x - px - border, y - py - border);
        }
        if (!window->mapped) XMapWindow(display, id);
    }
}

static void
CloseSaveSet(BrowserClient *client)
{
    BrowserSavedWindow *windows = client->saveSet;
    if (!windows) return;
    client->saveSet = NULL;
    if (client->closeMode == DestroyAll) {
        RestoreSavedWindows(client->display, client->id, windows);
    } else {
        RetainedSaveSet *set = ckalloc(sizeof(*set));
        *set = (RetainedSaveSet){client->id, client->closeMode, windows, retainedSaveSets};
        retainedSaveSets = set;
    }
}

void
BrowserRestoreRetainedSaveSets(unsigned long owner, Bool temporaryOnly)
{
    RetainedSaveSet **link = &retainedSaveSets;
    while (*link) {
        RetainedSaveSet *set = *link;
        if ((!owner || set->owner == owner) && (!temporaryOnly || set->mode == RetainTemporary)) {
            *link = set->next;
            RestoreSavedWindows(x11wasm_primaryClient.display, set->owner, set->windows);
            ckfree(set);
        } else {
            link = &set->next;
        }
    }
}

int
BrowserServerGrabBlocks(Display *display)
{
    Display *owner = x11wasm_browserDisplay.serverGrabClient;
    return owner && display && owner != display &&
        !BrowserClientForDisplay(display)->imperviousToServerGrabs;
}

Bool
BrowserWaitForServer(Display *display)
{
    BrowserClient *client = BrowserClientForDisplay(display);
    if (!client) return False;
    unsigned long id = client->id;
    while (!client->closing) {
        if (BrowserServerGrabBlocks(client->display)) {
            client->waitingForServer = True;
            int waited = X11WasmJsWaitForEvent(id);
            if (BrowserClientForId(id) != client) return False;
            client->waitingForServer = False;
            if (!waited) return False;
        } else if (client->firstProperty) {
            BrowserProcessDeferredProperty(client);
            if (BrowserClientForId(id) != client) return False;
        } else {
            break;
        }
    }
    return True;
}

int
BrowserIsLastConnection(BrowserClient *client)
{
    if (client == &x11wasm_primaryClient) return !client->next;
    return primaryState != PrimaryOpen && x11wasm_primaryClient.next == client && !client->next;
}

void
BrowserCloseConnection(BrowserClient *client)
{
    Display *display = client->display;
    if (client->wire) client->wire->display = NULL;
    BrowserDiscardDeferredProperties(client);
    const BrowserScreenSaverHooks *screenSaver = BrowserScreenSaverExtension();
    if (screenSaver) screenSaver->closeClient(client);
    client->imperviousToServerGrabs = False;
    const BrowserXInputHooks *xi = BrowserXInputExtension();
    if (xi) xi->closeClient(client);
    BrowserForgetClientSelections(client);
    BrowserForgetContexts(display);
    BrowserForgetClientGrabs(display);
    for (int i = 0; i < display->nscreens; i++) {
        GC gc = display->screens[i].default_gc;
        if (client == &x11wasm_primaryClient && i == 0)
            BrowserReleaseGCResources(gc);
        else
            XFreeGC(display, gc);
    }
    CloseSaveSet(client);
    BrowserApplyCloseDownMode(client->id, client->closeMode);
    for (X11WasmResource *r = x11wasm_browserDisplay.resourceList; r; r = r->nextPtr) {
        BrowserForgetShapeSelection(r, client);
        if (BrowserClientMask(r, client)) {
            BrowserSelectMask(display, r, NoEventMask);
            BrowserSyncWindowEventMask(r);
        }
        /* Retained resources can outlive their creator's Display. */
        if (r->display == display) r->display = x11wasm_primaryClient.display;
    }
    if (display->cms.release) display->cms.release(display, None);
    if (client->closePollFd) {
        client->closePollFd(client->pollFd);
        client->closePollFd = NULL;
    }
    BrowserFreeConnectionWatches(client);
    BrowserClearClientQueue(client);
    if (client->queue) ckfree(client->queue);
    X11WasmJsNotifyEvent(client->id, 0);
    if (display->xdefaults != NULL) {
        ckfree(display->xdefaults);
        display->xdefaults = NULL;
    }
    x11wasm_browserDisplay.closeSerial++;
    if (client == &x11wasm_primaryClient) {
        primaryState = PrimaryClosed;
        client->closing = 0;
        client->queue = NULL;
        client->capacity = 0;
        client->closeMode = DestroyAll;
        display->db = NULL;
        client->afterFunction = NULL;
        client->runningAfterFunction = 0;
        client->synchronize = 0;
        BrowserSyncSynchronizeState(display);
        client->lockDepth = 0;
        BrowserStartNextClient();
    } else {
        BrowserClient **link = &x11wasm_primaryClient.next;
        while (*link != client) link = &(*link)->next;
        *link = client->next;
        free(client);
    }
    BrowserSyncPointerGrabCursor();
    BrowserSyncPointerGrabState();
    BrowserSyncKeyboardGrabState();
    WireServiceConnections();
}
