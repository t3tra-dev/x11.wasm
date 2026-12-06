#include "XlibInt.h"

EMSCRIPTEN_KEEPALIVE int
X11WasmResizeScreen(int screen, unsigned int width, unsigned int height)
{
    BrowserInitDisplay();
    return BrowserResizeScreen(screen, width, height, 1);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmResizeRoot(
    unsigned int width,
    unsigned int height)
{
    BrowserInitDisplay();
    return BrowserResizeRoot(width, height, 1);
}

int
X11WasmServiceEvents(void)
{
    BrowserInitDisplay();
    return x11wasm_browserDisplay.display.qlen;
}

int
BrowserDisplayScreenNumber(const char *name)
{
    if (!name || !*name || !strcmp(name, "browser") || !strcmp(name, ":0") ||
            !strcmp(name, "browser:0"))
        return 0;
    const char *suffix = !strncmp(name, "browser:0.", 10) ? name + 10 :
                         !strncmp(name, ":0.", 3) ? name + 3 : NULL;
    if (!suffix || !*suffix) return -1;
    int index = 0;
    for (; *suffix; suffix++) {
        if (*suffix < '0' || *suffix > '9') return -1;
        index = 10 * index + (*suffix - '0');
        if (index >= 255) return -1;
    }
    BrowserInitDisplay();
    return index < x11wasm_browserDisplay.display.nscreens ? index : -1;
}

/* Preserve each display spelling for the lifetime of connections using it. */
char *
BrowserDisplayName(const char *name)
{
    if (!name || !*name || !strcmp(name, "browser")) return "browser";
    if (!strcmp(name, ":0")) return ":0";
    if (!strcmp(name, "browser:0")) return "browser:0";
    int screen = BrowserDisplayScreenNumber(name);
    if (screen < 0) return NULL;
    static char names[2][255][16];
    char *canonical = names[*name != ':'][screen];
    snprintf(canonical, 16, "%s:0.%d", *name == ':' ? "" : "browser", screen);
    return canonical;
}

Display *
X11WasmGetDisplay(
    const char *displayName)
{
    if (!BrowserDisplayName(displayName)) {
	return NULL;
    }
    BrowserInitDisplay();
    return &x11wasm_browserDisplay.display;
}
