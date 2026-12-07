#include "XlibInt.h"

/* One registry per server Wasm instance. It survives display resets so an
 * existing application always sees the same request, error and event IDs. */
typedef struct {
    const X11WasmExtensionInfo *info;
    X11WasmExtensionDispatch dispatch;
    const void *hooks;
} RegisteredExtension;

static RegisteredExtension installed[128];
static const RegisteredExtension *byOpcode[128];
static size_t count;
static Bool frozen;

int
X11WasmRegisterExtensionV1(const X11WasmExtensionInfo *info,
        X11WasmExtensionDispatch dispatch, const void *hooks)
{
    if (frozen || !info || !info->name || !info->name[0] || strlen(info->name) > 255
            || info->majorOpcode < 128 || byOpcode[info->majorOpcode - 128])
        return 0;
    for (size_t i = 0; i < count; i++) {
        if (!strcmp(installed[i].info->name, info->name)) return 0;
    }
    RegisteredExtension *extension = &installed[count++];
    extension->info = info;
    extension->dispatch = dispatch;
    extension->hooks = hooks;
    byOpcode[info->majorOpcode - 128] = extension;
    return 1;
}

void
BrowserStartExtensions(void)
{
    if (frozen) return;
#ifndef X11WASM_NO_DEFAULT_EXTENSIONS
    /* Preserve the enumeration order of the compatibility archive. The
     * selectable build has no references to these installer functions. */
    X11WasmInstallBrowserMarker();
    X11WasmInstallBigRequests();
    X11WasmInstallXTest();
    X11WasmInstallScreenSaver();
    X11WasmInstallShape();
    X11WasmInstallXInput();
#endif
    frozen = True;
}

size_t
BrowserExtensionCount(void)
{
    BrowserStartExtensions();
    return count;
}

const X11WasmExtensionInfo *
BrowserExtensionAt(size_t index, Bool wire)
{
    if (index >= BrowserExtensionCount()) return NULL;
    const RegisteredExtension *extension = &installed[index];
    return !wire || extension->dispatch ? extension->info : NULL;
}

const X11WasmExtensionInfo *
BrowserFindExtension(const char *name, size_t length, Bool wire)
{
    if (!name) return NULL;
    size_t n = BrowserExtensionCount();
    for (size_t i = 0; i < n; i++) {
        const X11WasmExtensionInfo *info = BrowserExtensionAt(i, wire);
        if (info && strlen(info->name) == length && !memcmp(info->name, name, length))
            return info;
    }
    return NULL;
}

static const RegisteredExtension *
LookupOpcode(unsigned int opcode)
{
    BrowserStartExtensions();
    return opcode >= 128 && opcode <= 255 ? byOpcode[opcode - 128] : NULL;
}

Bool
BrowserExtensionEnabled(unsigned int opcode)
{
    return LookupOpcode(opcode) != NULL;
}

const void *
X11WasmExtensionHooks(unsigned int opcode)
{
    const RegisteredExtension *extension = LookupOpcode(opcode);
    return extension ? extension->hooks : NULL;
}

X11WasmExtensionDispatch
BrowserExtensionRequest(unsigned int opcode)
{
    const RegisteredExtension *extension = LookupOpcode(opcode);
    return extension ? extension->dispatch : NULL;
}
