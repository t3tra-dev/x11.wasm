#include "XlibInt.h"

static void
DestroyReferencedResource(X11WasmResource *resource)
{
    if (resource->type == X11_WASM_RESOURCE_PIXMAP)
        (void)X11WasmJsDestroyResource(BrowserJsXId(resource->id));
    X11WasmDeleteResource(resource->id);
}

void
BrowserReplaceGCReference(X11WasmResource **slot, X11WasmResource *resource)
{
    X11WasmResource *previous = *slot;
    if (previous == resource) return;
    if (resource) resource->referenceCount++;
    *slot = resource;
    if (previous && --previous->referenceCount == 0 && previous->clientReleased)
        DestroyReferencedResource(previous);
}

void
BrowserReleaseGCResources(GC gc)
{
    X11WasmGC *state = (X11WasmGC *)gc;
    BrowserReplaceGCReference(&state->tile, NULL);
    BrowserReplaceGCReference(&state->stipple, NULL);
    BrowserReplaceGCReference(&state->clipMask, NULL);
    BrowserReplaceGCReference(&state->font, NULL);
}

void
BrowserFreeReferencedResource(X11WasmResource *resource)
{
    if (!resource->referenceCount) {
        DestroyReferencedResource(resource);
        return;
    }
    /* The client may immediately reuse this XID. Keep the old resource
     * under a server-only name until the last GC releases it. */
    XID privateId = X11WasmAllocXId(NULL);
    if (resource->type == X11_WASM_RESOURCE_PIXMAP)
        (void)X11WasmJsRenamePixmap(BrowserJsXId(resource->id), BrowserJsXId(privateId));
    resource->id = privateId;
    resource->clientReleased = 1;
    resource->clientSerial = 0;
    resource->temporary = resource->retained = 0;
}
