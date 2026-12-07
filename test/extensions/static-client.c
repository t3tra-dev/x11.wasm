#include <X11/Xlib.h>
#include <X11/extensions/scrnsaver.h>
#include <X11Wasm/Extensions.h>
#include <emscripten.h>
#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "%s failed\n", #expr); return __LINE__; } } while (0)

EMSCRIPTEN_KEEPALIVE int
CheckStaticExtensions(int selected)
{
    if (selected) {
        CHECK(X11WasmInstallBigRequests());
        CHECK(X11WasmInstallScreenSaver());
    }

    /* Closing the last connection resets the X server's resources. Its
     * configured extension set must remain available on the next display. */
    for (int i = 0; i < 2; ++i) {
        Display *dpy = XOpenDisplay(NULL);
        CHECK(dpy != NULL);
        CHECK(!X11WasmInstallBigRequests());
        CHECK(!X11WasmInstallScreenSaver());
        int count = -1;
        char **names = XListExtensions(dpy, &count);
        CHECK(count == (selected ? 2 : 0));
        if (selected) {
            CHECK(names && !strcmp(names[0], "BIG-REQUESTS") && !strcmp(names[1], ScreenSaverName));
        }
        XFreeExtensionList(names);
        int opcode, event, error;
        CHECK(!XQueryExtension(dpy, "X11-WASM", &opcode, &event, &error));
        CHECK(!XQueryExtension(dpy, "SHAPE", &opcode, &event, &error));
        CHECK(XQueryExtension(dpy, "BIG-REQUESTS", &opcode, &event, &error) == selected);
        CHECK(!selected || opcode == 130);
        CHECK(selected ? XExtendedMaxRequestSize(dpy) > XMaxRequestSize(dpy)
                       : XExtendedMaxRequestSize(dpy) == 0);
        CHECK(XScreenSaverQueryExtension(dpy, &event, &error) == selected);
        int major, minor;
        CHECK(XScreenSaverQueryVersion(dpy, &major, &minor) == selected);
        if (selected) CHECK(major == ScreenSaverMajorVersion && minor == ScreenSaverMinorVersion);
        CHECK(XCloseDisplay(dpy) == 0);
    }
    return 0;
}
