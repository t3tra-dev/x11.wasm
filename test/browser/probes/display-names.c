#include "XlibInt.h"

EMSCRIPTEN_KEEPALIVE int
X11WasmTestOpenDisplayNames(void)
{
    const char *names[] = { NULL, "", "browser", ":0", ":0.0", "browser:0", "browser:0.0" };
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        Display *display = XOpenDisplay(names[i]);
        if (!display) return 0;
        int sameRoot = DefaultRootWindow(display) == x11wasm_browserDisplay.rootWindow;
        XCloseDisplay(display);
        if (!sameRoot) return 0;
    }
    if ((XOpenDisplay("definitely-invalid") != NULL)
	    || (XOpenDisplay(":1") != NULL)
	    || (XOpenDisplay("browser:0.1") != NULL)) {
	return 0;
    }
    return 1;
}
