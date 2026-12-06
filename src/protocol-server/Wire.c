#include "WireInt.h"
#ifdef __EMSCRIPTEN__
#include <emscripten/eventloop.h>
#else
#include <time.h>
#endif

#define WIRE_ID_MASK 0x000fffffu
#define WIRE_FIRST_BASE 0x10000000u
#define WIRE_LAST_BASE 0x1ff00000u

static X11WasmWire *connections;
static int servicing;

uint16_t WireU16(const X11WasmWire *w, const unsigned char *p)
{
    return w->msb ? ((unsigned)p[0] << 8) | p[1] : ((unsigned)p[1] << 8) | p[0];
}

uint32_t WireU32(const X11WasmWire *w, const unsigned char *p)
{
    unsigned hi = WireU16(w, p + (w->msb ? 0 : 2));
    return (uint32_t)hi << 16 | WireU16(w, p + (w->msb ? 2 : 0));
}

void WirePut16(const X11WasmWire *w, unsigned char *p, uint16_t n)
{
    p[w->msb ? 0 : 1] = n >> 8;
    p[w->msb ? 1 : 0] = n;
}

void WirePut32(const X11WasmWire *w, unsigned char *p, uint32_t n)
{
    WirePut16(w, p + (w->msb ? 0 : 2), n >> 16);
    WirePut16(w, p + (w->msb ? 2 : 0), n);
}

static unsigned char *Reserve(WireBuffer *b, size_t n)
{
    size_t used = b->end - b->start;
    if (n > SIZE_MAX - used)
        return NULL;
    if (n > b->capacity - b->end) {
        if (b->start) {
            memmove(b->data, b->data + b->start, used);
            b->start = 0;
            b->end = used;
        }
        if (used + n > b->capacity) {
            size_t cap = b->capacity ? b->capacity : 256;
            while (cap < used + n && cap <= SIZE_MAX / 2)
                cap *= 2;
            if (cap < used + n)
                cap = used + n;
            unsigned char *data = realloc(b->data, cap);
            if (!data)
                return NULL;
            b->data = data;
            b->capacity = cap;
        }
    }
    unsigned char *p = b->data + b->end;
    b->end += n;
    return p;
}

int WireAppend(WireBuffer *b, const void *data, size_t n)
{
    if (!n)
        return 1;
    unsigned char *p = Reserve(b, n);
    if (!p)
        return 0;
    memcpy(p, data, n);
    return 1;
}

unsigned char *WirePacket(X11WasmWire *w, size_t n)
{
    unsigned char *p = Reserve(&w->output, n);
    if (!p)
        w->failed = 1;
    else
        memset(p, 0, n);
    X11WasmJsNotifyEvent(w->clientId, 0);
    return p;
}

unsigned char *WireReplyBeforeEvents(X11WasmWire *w, size_t extra)
{
    if (w->requestError || w->failed || extra > SIZE_MAX - 35)
        return NULL;
    extra = (extra + 3) & ~(size_t)3;
    unsigned char *p = WirePacket(w, 32 + extra);
    if (p) {
        p[0] = X_Reply;
        WirePut16(w, p + 2, w->sequence);
        WirePut32(w, p + 4, extra / 4);
    }
    return p;
}

unsigned char *WireReply(X11WasmWire *w, size_t extra)
{
    WireDrainEvents(w);
    return WireReplyBeforeEvents(w, extra);
}

void WireError(X11WasmWire *w, int code, uint32_t value)
{
    if (w->requestError || w->failed)
        return;
    w->requestError = 1;
    WireDrainEvents(w);
    unsigned char *p = WirePacket(w, 32);
    if (p) {
        p[1] = code;
        WirePut16(w, p + 2, w->sequence);
        WirePut32(w, p + 4, value);
        WirePut16(w, p + 8, w->minor);
        p[10] = w->opcode;
    }
}

static int BaseInUse(uint32_t base)
{
    for (BrowserClient *c = &x11wasm_primaryClient; c; c = c->next) {
        if (c->wire && c->wire->base == base)
            return 1;
    }
    for (X11WasmResource *r = x11wasm_browserDisplay.resourceList; r; r = r->nextPtr) {
        if ((r->id & ~WIRE_ID_MASK) == base)
            return 1;
    }
    for (X11WasmTrackedGC *gc = x11wasm_gcList; gc; gc = gc->nextPtr) {
        if ((gc->gcontext & ~WIRE_ID_MASK) == base)
            return 1;
    }
    return 0;
}

int WireNewID(X11WasmWire *w, uint32_t id)
{
    if ((id & ~WIRE_ID_MASK) != w->base || BrowserFindServerResource(id) ||
        BrowserTrackedGCForGContext(id)) {
        WireError(w, BadIDChoice, id);
        return 0;
    }
    BrowserClientForDisplay(w->display)->requestedId = id;
    return 1;
}

EMSCRIPTEN_KEEPALIVE X11WasmWire *X11WasmWireOpen(void)
{
    X11WasmWire *w = calloc(1, sizeof(*w));
    if (!w)
        return NULL;
    BrowserInitDisplay();
    uint32_t base = WIRE_FIRST_BASE;
    while (base <= WIRE_LAST_BASE && BaseInUse(base))
        base += WIRE_ID_MASK + 1;
    if (base <= WIRE_LAST_BASE)
        w->display = BrowserOpenAdditionalConnection();
    if (!w->display) {
        free(w);
        return NULL;
    }
    w->base = base;
    BrowserClient *client = BrowserClientForDisplay(w->display);
    client->wire = w;
    w->clientId = client->id;
    w->next = connections;
    connections = w;
    return w;
}

static void Setup(X11WasmWire *w, const unsigned char *request)
{
    if (WireU16(w, request + 2) != 11 || WireU16(w, request + 6) || WireU16(w, request + 8)) {
        const char reason[] = "Expected X11 with local authentication";
        size_t len = sizeof(reason) - 1, units = (len + 3) / 4;
        unsigned char *p = WirePacket(w, 8 + units * 4);
        if (p) {
            p[1] = len;
            WirePut16(w, p + 2, 11);
            WirePut16(w, p + 6, units);
            memcpy(p + 8, reason, len);
        }
        w->failed = 1;
        return;
    }
    Display *d = w->display;
    size_t size = 48 + 8 * d->nformats;
    for (int i = 0; i < ScreenCount(d); i++) {
        Screen *screen = ScreenOfDisplay(d, i);
        size += 40;
        for (int j = 0; j < screen->ndepths; j++)
            size += 8 + 24 * screen->depths[j].nvisuals;
    }
    unsigned char *p = WirePacket(w, size);
    if (!p) return;
    p[0] = 1;
    WirePut16(w, p + 2, 11);
    WirePut16(w, p + 6, (size - 8) / 4);
    WirePut32(w, p + 8, VendorRelease(d));
    WirePut32(w, p + 12, w->base);
    WirePut32(w, p + 16, WIRE_ID_MASK);
    WirePut32(w, p + 20, d->motion_buffer);
    WirePut16(w, p + 24, 8);
    WirePut16(w, p + 26, 65535);
    p[28] = ScreenCount(d);
    p[29] = d->nformats;
    p[30] = d->byte_order;
    p[31] = d->bitmap_bit_order;
    p[32] = d->bitmap_unit;
    p[33] = d->bitmap_pad;
    p[34] = d->min_keycode;
    p[35] = d->max_keycode;
    memcpy(p + 40, "x11.wasm", 8);
    p += 48;
    for (int i = 0; i < d->nformats; i++, p += 8) {
        p[0] = d->pixmap_format[i].depth;
        p[1] = d->pixmap_format[i].bits_per_pixel;
        p[2] = d->pixmap_format[i].scanline_pad;
    }
    for (int i = 0; i < ScreenCount(d); i++) {
        Screen *screen = ScreenOfDisplay(d, i);
        X11WasmResource *root = BrowserFindServerResource(screen->root);
        WirePut32(w, p, screen->root);
        WirePut32(w, p + 4, screen->cmap);
        WirePut32(w, p + 8, screen->white_pixel);
        WirePut32(w, p + 12, screen->black_pixel);
        WirePut32(w, p + 16, root->atts.event_mask);
        WirePut16(w, p + 20, screen->width);
        WirePut16(w, p + 22, screen->height);
        WirePut16(w, p + 24, screen->mwidth);
        WirePut16(w, p + 26, screen->mheight);
        WirePut16(w, p + 28, screen->min_maps);
        WirePut16(w, p + 30, screen->max_maps);
        WirePut32(w, p + 32, screen->root_visual->visualid);
        p[36] = screen->backing_store;
        p[37] = screen->save_unders;
        p[38] = screen->root_depth;
        p[39] = screen->ndepths;
        p += 40;
        for (int j = 0; j < screen->ndepths; j++) {
            Depth *depth = &screen->depths[j];
            p[0] = depth->depth;
            WirePut16(w, p + 2, depth->nvisuals);
            p += 8;
            for (int k = 0; k < depth->nvisuals; k++, p += 24) {
                Visual *visual = &depth->visuals[k];
                WirePut32(w, p, visual->visualid);
                p[4] = visual->c_class;
                p[5] = visual->bits_per_rgb;
                WirePut16(w, p + 6, visual->map_entries);
                WirePut32(w, p + 8, visual->red_mask);
                WirePut32(w, p + 12, visual->green_mask);
                WirePut32(w, p + 16, visual->blue_mask);
            }
        }
    }
    w->ready = 1;
}

static size_t FrameSize(X11WasmWire *w)
{
    unsigned char *p = w->input.data + w->input.start;
    size_t n = w->input.end - w->input.start;
    if (!w->ready) {
        if (n < 12)
            return 12;
        if (p[0] != 'l' && p[0] != 'B') {
            w->failed = 1;
            return 0;
        }
        w->msb = p[0] == 'B';
        return 12 + ((WireU16(w, p + 6) + 3u) & ~3u) + ((WireU16(w, p + 8) + 3u) & ~3u);
    }
    if (n < 4)
        return 4;
    uint16_t words = WireU16(w, p + 2);
    if (words) return (size_t)words * 4;
    if (!w->bigRequests) return 4;
    if (n < 8) return 8;
    uint32_t extended = WireU32(w, p + 4);
    if (extended < 2 || extended > X11_WASM_EXTENDED_MAX_REQUEST_SIZE) return 8;
    return (size_t)extended * 4;
}

static double WireNow(void)
{
#ifdef __EMSCRIPTEN__
    return emscripten_get_now();
#else
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return now.tv_sec * 1000.0 + now.tv_nsec / 1000000.0;
#endif
}

#ifdef __EMSCRIPTEN__
static void WakeDelayedConnection(void *arg)
{
    X11WasmWire *w = arg;
    w->delayTimer = 0;
    WireServiceConnections();
}
#endif

/* Keep the frame at the head of this connection until its deadline. Other
 * connections remain serviceable, including while Chromium has the Wasm stack. */
int WireDelayRequest(X11WasmWire *w, uint32_t delay)
{
    if (!delay) return 0;
    double now = WireNow();
    if (!w->resumeTime) w->resumeTime = now + delay;
    double remaining = w->resumeTime - now;
    if (remaining <= 0) {
        w->resumeTime = 0;
        return 0;
    }
#ifdef __EMSCRIPTEN__
    w->delayTimer = emscripten_set_timeout(WakeDelayedConnection,
            remaining > INT_MAX ? INT_MAX : remaining, w);
#endif
    return 1;
}

/* A grab suspends other clients' requests. Keep incomplete and deferred
 * frames on their original connection until the grab is released. */
static int ServiceClient(X11WasmWire *w)
{
    int processed = 0;
    while (w->display && !w->failed && w->input.start < w->input.end) {
        if (w->delayTimer || BrowserServerGrabBlocks(w->display))
            break;
        if (w->discardBytes) {
            size_t available = w->input.end - w->input.start;
            size_t drop = w->discardBytes < available ? (size_t)w->discardBytes : available;
            w->input.start += drop;
            w->discardBytes -= drop;
            processed = 1;
            continue;
        }
        size_t frame = FrameSize(w);
        if (!frame || frame > w->input.end - w->input.start)
            break;
        unsigned char *request = w->input.data + w->input.start;
        if (!w->ready) {
            Setup(w, request);
        } else {
            WireDrainEvents(w);
            w->sequence++;
            w->opcode = request[0];
            w->minor = w->opcode >= 128 ? request[1] : 0;
            w->requestError = 0;
            if (WireU16(w, request + 2)) {
                WireDispatch(w, request, frame);
            } else if (!w->bigRequests) {
                WireError(w, BadLength, 0);
            } else {
                uint32_t words = WireU32(w, request + 4);
                if (words < 2 || words > X11_WASM_EXTENDED_MAX_REQUEST_SIZE) {
                    if (words > 2) w->discardBytes = (uint64_t)words * 4 - 8;
                    WireError(w, BadLength, 0);
                } else {
                    /* All requests use their ordinary field offsets after the
                     * extended length word is removed. Handlers use frame size
                     * for validation and can accept more than 65535 words. */
                    memcpy(request + 4, request, 2);
                    WirePut16(w, request + 6, words - 1 <= UINT16_MAX ? words - 1 : 0);
                    WireDispatch(w, request + 4, frame - 4);
                    /* A delayed request is parsed again when the client wakes. */
                    WirePut32(w, request + 4, words);
                }
            }
            if (w->resumeTime && !w->requestError) {
                w->sequence--;
                break;
            }
            w->resumeTime = 0;
            if (w->display)
                BrowserClientForDisplay(w->display)->requestedId = 0;
        }
        w->input.start += frame;
        processed = 1;
    }
    if (w->input.start == w->input.end)
        w->input.start = w->input.end = 0;
    return processed;
}

static void CloseWire(X11WasmWire *w)
{
#ifdef __EMSCRIPTEN__
    if (w->delayTimer) emscripten_clear_timeout(w->delayTimer);
#endif
    if (w->display) XCloseDisplay(w->display);
    free(w->input.data);
    free(w->output.data);
    free(w);
}

void WireServiceConnections(void)
{
    if (servicing)
        return;
    servicing = 1;
    int progressed;
    do {
        progressed = 0;
        for (X11WasmWire **link = &connections; *link;) {
            X11WasmWire *w = *link;
            progressed |= ServiceClient(w);
            /* Drain complete requests sent before EOF, in the same order as
             * the request stream. The grab also suspends processing EOF. */
            if (w->closePending && !BrowserServerGrabBlocks(w->display)) {
                *link = w->next;
                CloseWire(w);
                progressed = 1;
            } else {
                link = &w->next;
            }
        }
        for (BrowserClient *c = &x11wasm_primaryClient; c; c = c->next) {
            if (BrowserServerGrabBlocks(c->display)) continue;
            if (c->firstProperty) {
                BrowserProcessDeferredProperty(c);
                progressed = 1;
                break; /* Dispatch can close or re-grab a connection. */
            }
            if (c->waitingForServer) {
                c->waitingForServer = False;
                X11WasmJsNotifyEvent(c->id, 0);
            }
            if (c->closePending) {
                BrowserCloseClientDisplay(c);
                progressed = 1;
                break; /* Closing unlinks the client. */
            }
        }
    } while (progressed);
    servicing = 0;
}

EMSCRIPTEN_KEEPALIVE int X11WasmWireWrite(X11WasmWire *w, const void *data, size_t length)
{
    if (!w || !w->display || w->failed || w->closePending || (!data && length))
        return 0;
    const unsigned char *bytes = data;
    for (;;) {
        /* Inspect headers and discard rejected frames incrementally, including
         * when the transport supplies their entire payload in one write. */
        size_t chunk = length > 65536 ? 65536 : length;
        if (!WireAppend(&w->input, bytes, chunk)) {
            w->failed = 1;
            return 0;
        }
        WireServiceConnections();
        if (length == chunk || w->failed || !w->display) break;
        bytes += chunk;
        length -= chunk;
    }
    /* A rejected setup is also a successful write: read its failure reply. */
    return 1;
}

EMSCRIPTEN_KEEPALIVE int X11WasmWireClosed(const X11WasmWire *w)
{
    return !w || !w->display || w->failed || w->closePending;
}

EMSCRIPTEN_KEEPALIVE unsigned long X11WasmWireClientId(const X11WasmWire *w) { return w->clientId; }

EMSCRIPTEN_KEEPALIVE size_t X11WasmWirePending(const X11WasmWire *wire)
{
    if (!wire)
        return 0;
#ifndef __EMSCRIPTEN__
    WireServiceConnections();
#endif
    WireDrainEvents((X11WasmWire *)wire);
    return wire->output.end - wire->output.start;
}

EMSCRIPTEN_KEEPALIVE size_t X11WasmWireRead(X11WasmWire *w, void *data, size_t size)
{
    size_t n = X11WasmWirePending(w);
    if (n > size)
        n = size;
    if (!n || !data)
        return 0;
    memcpy(data, w->output.data + w->output.start, n);
    w->output.start += n;
    if (w->output.start == w->output.end)
        w->output.start = w->output.end = 0;
    return n;
}

EMSCRIPTEN_KEEPALIVE void X11WasmWireClose(X11WasmWire *w)
{
    if (w) {
        w->closePending = 1;
        X11WasmJsNotifyEvent(w->clientId, 0);
        WireServiceConnections();
    }
}
