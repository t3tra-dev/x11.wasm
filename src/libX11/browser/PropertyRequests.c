#include "XlibInt.h"

/* Direct clients can flush asynchronous changes while another client owns
 * the server. Copy payloads at submission, and validate server state in order
 * at dispatch (a preceding request may have created or removed a property). */
typedef struct BrowserDeferredProperty {
    struct BrowserDeferredProperty *next;
    Window window;
    Atom property, type;
    int opcode, format, mode, count;
    Bool hasData;
    unsigned char data[];
} BrowserDeferredProperty;

static BrowserClient *
DeferredClient(Display *display)
{
    BrowserClient *client = BrowserClientForDisplay(display);
    return client && (client->firstProperty || BrowserServerGrabBlocks(client->display))
        ? client : NULL;
}

static void
QueueProperty(BrowserClient *client, BrowserDeferredProperty header,
        const void *data, size_t bytes)
{
    BrowserDeferredProperty *request = ckalloc(sizeof(*request) + bytes);
    *request = header;
    request->hasData = data != NULL;
    if (bytes) memcpy(request->data, data, bytes);
    if (client->lastProperty) client->lastProperty->next = request;
    else client->firstProperty = request;
    client->lastProperty = request;
}

Bool
BrowserDeferChangeProperty(Display *display, Window window, Atom property, Atom type,
        int format, int mode, const unsigned char *data, int nelements)
{
    BrowserClient *client = DeferredClient(display);
    if (!client) return False;
    int bytes = BrowserPropertyByteLength(format, nelements);
    QueueProperty(client, (BrowserDeferredProperty){.opcode = X11_WASM_XREQ_CHANGE_PROPERTY,
            .window = window, .property = property, .type = type, .format = format,
            .mode = mode, .count = nelements}, data, data && bytes > 0 ? (size_t)bytes : 0);
    return True;
}

Bool
BrowserDeferDeleteProperty(Display *display, Window window, Atom property)
{
    BrowserClient *client = DeferredClient(display);
    if (!client) return False;
    QueueProperty(client, (BrowserDeferredProperty){.opcode = X11_WASM_XREQ_DELETE_PROPERTY,
            .window = window, .property = property}, NULL, 0);
    return True;
}

Bool
BrowserDeferRotateProperties(Display *display, Window window, Atom *properties, int count, int positions)
{
    BrowserClient *client = DeferredClient(display);
    if (!client) return False;
    if (count > 0 && (size_t)count > (SIZE_MAX - sizeof(BrowserDeferredProperty)) / sizeof(Atom)) {
        BrowserReportXError(display, BadLength, window, X11_WASM_XREQ_ROTATE_PROPERTIES, 0);
        return True;
    }
    QueueProperty(client, (BrowserDeferredProperty){.opcode = X11_WASM_XREQ_ROTATE_PROPERTIES,
            .window = window, .mode = positions, .count = count}, properties,
            properties && count > 0 ? (size_t)count * sizeof(Atom) : 0);
    return True;
}

void
BrowserProcessDeferredProperty(BrowserClient *client)
{
    BrowserDeferredProperty *request = client->firstProperty;
    client->firstProperty = request->next;
    if (!request->next) client->lastProperty = NULL;
    unsigned char *data = request->hasData ? request->data : NULL;
    switch (request->opcode) {
    case X11_WASM_XREQ_CHANGE_PROPERTY:
        BrowserChangeProperty(client->display, request->window, request->property, request->type,
                request->format, request->mode, data, request->count);
        break;
    case X11_WASM_XREQ_DELETE_PROPERTY:
        BrowserDeleteWindowProperty(client->display, request->window, request->property);
        break;
    case X11_WASM_XREQ_ROTATE_PROPERTIES:
        BrowserRotateWindowProperties(client->display, request->window, (Atom *)data,
                request->count, request->mode);
        break;
    }
    ckfree(request);
}

void
BrowserDiscardDeferredProperties(BrowserClient *client)
{
    while (client->firstProperty) {
        BrowserDeferredProperty *request = client->firstProperty;
        client->firstProperty = request->next;
        ckfree(request);
    }
    client->lastProperty = NULL;
}
