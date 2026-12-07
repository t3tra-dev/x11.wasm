#include "XlibInt.h"

int
XFree(
    void *data)
{
    if (data != NULL) {
	ckfree(data);
    }
    return Success;
}

/* Xlib's auxiliary connections are independent of the main display
 * descriptor. Keep each watcher's private value until this connection closes. */
typedef struct BrowserConnectionWatch {
    XConnectionWatchProc notify;
    XPointer data;
    struct BrowserConnectionWatch *next;
} BrowserConnectionWatch;

typedef struct BrowserInternalConnection {
    int fd;
    _XInternalConnectionProc read;
    XPointer data;
    XPointer *watchData;
    struct BrowserInternalConnection *next;
} BrowserInternalConnection;

Status XAddConnectionWatch(Display *display, XConnectionWatchProc notify, XPointer data)
{
    BrowserClient *client = BrowserClientForDisplay(display);
    if (!client || !notify) return False;
    size_t index = 0;
    BrowserConnectionWatch **tail = &client->connectionWatches;
    while (*tail) {
        tail = &(*tail)->next;
        ++index;
    }
    for (BrowserInternalConnection *c = client->internalConnections; c; c = c->next) {
        XPointer *values = realloc(c->watchData, (index + 1) * sizeof(*values));
        if (!values) return False;
        c->watchData = values;
        c->watchData[index] = NULL;
    }
    BrowserConnectionWatch *watch = malloc(sizeof(*watch));
    if (!watch) return False;
    *watch = (BrowserConnectionWatch){notify, data, NULL};
    *tail = watch;
    for (BrowserInternalConnection *c = client->internalConnections; c; c = c->next)
        notify(display, data, c->fd, True, &c->watchData[index]);
    return True;
}

void XRemoveConnectionWatch(Display *display, XConnectionWatchProc notify, XPointer data)
{
    BrowserClient *client = BrowserClientForDisplay(display);
    if (!client) return;
    size_t index = 0;
    for (BrowserConnectionWatch **link = &client->connectionWatches; *link;
            link = &(*link)->next, ++index) {
        BrowserConnectionWatch *watch = *link;
        if (watch->notify != notify || watch->data != data) continue;
        size_t following = 0;
        for (BrowserConnectionWatch *w = watch->next; w; w = w->next) ++following;
        for (BrowserInternalConnection *c = client->internalConnections; c; c = c->next)
            memmove(&c->watchData[index], &c->watchData[index + 1],
                    following * sizeof(*c->watchData));
        *link = watch->next;
        free(watch);
        return;
    }
}

Status _XRegisterInternalConnection(Display *display, int fd, _XInternalConnectionProc read, XPointer data)
{
    BrowserClient *client = BrowserClientForDisplay(display);
    if (!client || !read) return False;
    BrowserInternalConnection **tail = &client->internalConnections;
    while (*tail) {
        if ((*tail)->fd == fd) return False;
        tail = &(*tail)->next;
    }
    size_t count = 0;
    for (BrowserConnectionWatch *w = client->connectionWatches; w; w = w->next) ++count;
    BrowserInternalConnection *c = calloc(1, sizeof(*c));
    if (!c) return False;
    c->watchData = count ? calloc(count, sizeof(*c->watchData)) : NULL;
    if (count && !c->watchData) {
        free(c);
        return False;
    }
    c->fd = fd;
    c->read = read;
    c->data = data;
    *tail = c;
    size_t i = 0;
    for (BrowserConnectionWatch *w = client->connectionWatches; w; w = w->next, ++i)
        w->notify(display, w->data, fd, True, &c->watchData[i]);
    return True;
}

void _XUnregisterInternalConnection(Display *display, int fd)
{
    BrowserClient *client = BrowserClientForDisplay(display);
    if (!client) return;
    for (BrowserInternalConnection **link = &client->internalConnections; *link;
            link = &(*link)->next) {
        BrowserInternalConnection *c = *link;
        if (c->fd != fd) continue;
        *link = c->next;
        size_t i = 0;
        for (BrowserConnectionWatch *w = client->connectionWatches; w; w = w->next, ++i)
            w->notify(display, w->data, fd, False, &c->watchData[i]);
        free(c->watchData);
        free(c);
        return;
    }
}

Status XInternalConnectionNumbers(Display *display, int **fds, int *count)
{
    BrowserClient *client = BrowserClientForDisplay(display);
    if (!client) return False;
    int n = 0;
    for (BrowserInternalConnection *c = client->internalConnections; c; c = c->next) ++n;
    *fds = n ? malloc(n * sizeof(**fds)) : NULL;
    if (n && !*fds) return False;
    *count = n;
    n = 0;
    for (BrowserInternalConnection *c = client->internalConnections; c; c = c->next)
        (*fds)[n++] = c->fd;
    return True;
}

void XProcessInternalConnection(Display *display, int fd)
{
    BrowserClient *client = BrowserClientForDisplay(display);
    if (!client) return;
    for (BrowserInternalConnection *c = client->internalConnections; c; c = c->next)
        if (c->fd == fd) {
            c->read(display, fd, c->data);
            return;
        }
}

void BrowserFreeConnectionWatches(BrowserClient *client)
{
    while (client->internalConnections)
        _XUnregisterInternalConnection(client->display, client->internalConnections->fd);
    while (client->connectionWatches) {
        BrowserConnectionWatch *w = client->connectionWatches;
        client->connectionWatches = w->next;
        free(w);
    }
}
