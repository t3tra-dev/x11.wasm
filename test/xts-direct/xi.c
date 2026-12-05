/* The upstream XI fixture discovers and opens devices on its own display.
 * Establish the same prerequisites through Xlib on each test connection.
 * Each client retains its own open state throughout the actual test. */
#include <stdlib.h>
#include <X11/Xlib.h>
#include <X11/extensions/XInput.h>
#include <xtest.h>
#include "xtestlib.h"

static void open_devices(Display *display)
{
    int count = 0;
    XDeviceInfo *devices = XListInputDevices(display, &count);
    for (int i = 0; i < count; ++i) {
        if (devices[i].use == IsXKeyboard || devices[i].use == IsXPointer)
            continue;
        XDevice *device = XOpenDevice(display, devices[i].id);
        if (device)
            XFree(device);
        else
            delete("XI fixture could not open input device %lu", devices[i].id);
    }
    if (devices) XFreeDeviceList(devices);
}

void xts_xi_startup(Display *display)
{
    setenv("DISPLAY", config.display, 1);
    config.extensions = True;
    config.displaymotionbuffersize = XDisplayMotionBufferSize(display);
    /* The upstream FollowKeyboard case expects the core focus to start at
     * PointerRoot before it unmaps the extension focus window. */
    XSetInputFocus(display, PointerRoot, RevertToPointerRoot, CurrentTime);
    if (init_xinput(display)) open_devices(display);
}

Display *xts_xi_open_display(const char *name)
{
    Display *display = XOpenDisplay(name);
    if (display) open_devices(display);
    return display;
}

Display *xts_xi_opendisplay(void)
{
    return xts_xi_open_display(NULL);
}
