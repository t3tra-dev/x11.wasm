#include "XlibInt.h"

/* CreatePixmap occupies 16 bytes on the wire. A full batch is submitted automatically
 * as with a bounded Xlib output buffer. */
typedef struct {
    Pixmap id;
    Drawable drawable;
    unsigned short width, height;
    unsigned char depth;
} BrowserCreatePixmapRequest;

typedef struct BrowserPixmapBuffer {
    struct BrowserPixmapBuffer *next;
    size_t first, count;
    BrowserCreatePixmapRequest requests[256];
} BrowserPixmapBuffer;

static void
CreatePixmapOnServer(Display *display, const BrowserCreatePixmapRequest *request)
{
    X11WasmResource *drawable = BrowserFindServerResource(request->drawable);
    if (!drawable || (drawable->type != X11_WASM_RESOURCE_WINDOW &&
                      drawable->type != X11_WASM_RESOURCE_PIXMAP)) {
        BrowserReportXError(display, BadDrawable, request->drawable, X11_WASM_XREQ_CREATE_PIXMAP, 0);
        return;
    }
    X11WasmResource *resource = BrowserCreateResourceWithId(display, X11_WASM_RESOURCE_PIXMAP, request->id);
    resource->screen = drawable->screen;
    resource->width = request->width;
    resource->height = request->height;
    resource->depth = request->depth;
    resource->atts.colormap = drawable->atts.colormap != None
            ? drawable->atts.colormap : ScreenOfDisplay(display, drawable->screen)->cmap;
    X11WasmJsCreatePixmap(BrowserJsXId(resource->id), BrowserJsXId(drawable->id),
            request->width, request->height, request->depth);
}

void
BrowserFlushPixmapRequests(Display *display)
{
    BrowserClient *client = BrowserClientForDisplay(display);
    if (!client || (!client->pixmapBuffer && !client->submittedPixmaps)) return;
    unsigned long clientId = client->id;
    if (client->pixmapBuffer) {
        BrowserPixmapBuffer **tail = &client->submittedPixmaps;
        while (*tail) tail = &(*tail)->next;
        *tail = client->pixmapBuffer;
        client->pixmapBuffer = NULL;
    }

    /* A backend callback can re-enter Xlib. Its requests follow the whole
     * submitted batch, and XTestDiscard can only remove unsent output. */
    while (client && client->submittedPixmaps) {
        BrowserPixmapBuffer *buffer = client->submittedPixmaps;
        BrowserCreatePixmapRequest request = buffer->requests[buffer->first++];
        if (buffer->first == buffer->count) {
            client->submittedPixmaps = buffer->next;
            ckfree(buffer);
        }
        CreatePixmapOnServer(client->display, &request);
        client = BrowserClientForId(clientId);
    }
}

static Bool
BufferContainsPixmap(BrowserPixmapBuffer *buffer, Pixmap id)
{
    for (; buffer; buffer = buffer->next)
        for (size_t i = buffer->first; i < buffer->count; i++)
            if (buffer->requests[i].id == id) return True;
    return False;
}

Bool
BrowserFlushPixmapById(Pixmap id)
{
    for (BrowserClient *client = &x11wasm_primaryClient; client; client = client->next) {
        if (BufferContainsPixmap(client->submittedPixmaps, id) ||
                BufferContainsPixmap(client->pixmapBuffer, id)) {
            BrowserFlushPixmapRequests(client->display);
            return True;
        }
    }
    return False;
}

Bool
BrowserDiscardPixmapRequests(Display *display)
{
    BrowserClient *client = BrowserClientForDisplay(display);
    if (!client || !client->pixmapBuffer) return False;
    ckfree(client->pixmapBuffer);
    client->pixmapBuffer = NULL;
    return True;
}

Pixmap
XCreatePixmap(
    Display *display,
    Drawable drawable,
    unsigned int width,
    unsigned int height,
    unsigned int depth)
{
    X11WasmResource *drawablePtr = BrowserDrawableResourceOrError(&display, drawable,
            X11_WASM_XREQ_CREATE_PIXMAP);
    if (!drawablePtr || !BrowserValidateCard16(&display, (long)width, 0, X11_WASM_XREQ_CREATE_PIXMAP)
            || !BrowserValidateCard16(&display, (long)height, 0, X11_WASM_XREQ_CREATE_PIXMAP))
        return None;
    Screen *screen = ScreenOfDisplay(display, drawablePtr->screen);
    int supported = False;
    for (int i = 0; i < screen->ndepths; i++)
        if ((unsigned)screen->depths[i].depth == depth) supported = True;
    if (!BrowserValueOrError(&display, depth, supported, X11_WASM_XREQ_CREATE_PIXMAP))
        return None;

    BrowserClient *client = BrowserClientForDisplay(display);
    Pixmap id = X11WasmAllocXId(display);
    if (id == None) return None;
    BrowserCreatePixmapRequest request = { id, drawable, width, height, depth };
    if (client->wire) {
        /* A wire client already submitted its request to the server. */
        CreatePixmapOnServer(display, &request);
        return id;
    }
    BrowserPixmapBuffer *buffer = client->pixmapBuffer;
    if (!buffer) {
        client->pixmapBuffer = buffer = ckalloc(sizeof(*buffer));
        buffer->next = NULL;
        buffer->first = buffer->count = 0;
    }
    buffer->requests[buffer->count++] = request;
    if (buffer->count == sizeof(buffer->requests) / sizeof(buffer->requests[0])) {
        unsigned long clientId = client->id;
        BrowserFlushPixmapRequests(display);
        if (!BrowserClientForId(clientId)) return id;
    }
    BrowserInvokeAfterFunction(display);
    return id;
}
