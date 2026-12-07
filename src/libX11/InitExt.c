#include "XlibInt.h"

/* Xlib clients such as Xmu use these local records to clean up per-display
 * data. Their numbers are private to the connection, independent of opcodes. */
typedef struct BrowserXlibExtension {
    XExtCodes codes;
    X11WasmCloseDisplayProc close;
    struct BrowserXlibExtension *next;
} BrowserXlibExtension;

XExtCodes *
XAddExtension(Display *display)
{
    BrowserClient *client = BrowserClientForDisplay(display);
    if (!client || (client->extensions && client->extensions->codes.extension == INT_MAX))
        return NULL;
    BrowserXlibExtension *extension = calloc(1, sizeof(*extension));
    if (!extension) return NULL;
    extension->next = client->extensions;
    extension->codes.extension = extension->next ? extension->next->codes.extension + 1 : 0;
    client->extensions = extension;
    return &extension->codes;
}

X11WasmCloseDisplayProc
XESetCloseDisplay(Display *display, int number, X11WasmCloseDisplayProc handler)
{
    BrowserClient *client = BrowserClientForDisplay(display);
    for (BrowserXlibExtension *e = client ? client->extensions : NULL; e; e = e->next) {
        if (e->codes.extension == number) {
            X11WasmCloseDisplayProc previous = e->close;
            e->close = handler;
            return previous;
        }
    }
    return NULL;
}

void
BrowserCloseXlibExtensions(BrowserClient *client)
{
    for (BrowserXlibExtension *e = client->extensions; e; e = e->next) {
        if (e->close) e->close(client->display, &e->codes);
    }
    while (client->extensions) {
        BrowserXlibExtension *e = client->extensions;
        client->extensions = e->next;
        free(e);
    }
}
