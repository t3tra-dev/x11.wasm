#ifndef X11_WASM_XTS_DISPLAY_H
#define X11_WASM_XTS_DISPLAY_H

#include <unistd.h>
#include <X11/cursorfont.h>

int xtest_putenv(char *);

#if defined(T_XOpenDisplay) || defined(T_XDisplayString) || defined(T_XGetDefault)
static void environmentStartup(void)
{
    startup();
    if (!Dsp) return;
    /* These TPs require only the environment and a private filesystem. */
    if (setenv("DISPLAY", config.display, 1) < 0) {
        delete("Cannot set DISPLAY for the child program");
        return;
    }
#ifdef T_XGetDefault
    config.posix_system = tet_thistest >= 3;
    if (tet_thistest == 5) {
        char name[256] = ".Xdefaults-";
        size_t prefix = strlen(name);
        if (gethostname(name + prefix, sizeof(name) - prefix) != 0 ||
                rename("/HstXdefaults", name) != 0)
            delete("Cannot stage the hostname-specific X defaults file");
    }
#elif defined(T_XDisplayString)
    config.posix_system = tet_thistest == 2;
#else
    config.posix_system = tet_thistest == 5;
    static const unsigned char defaults[] = "xts.foreground: red\n";
    XChangeProperty(Dsp, DefaultRootWindow(Dsp), XA_RESOURCE_MANAGER, XA_STRING,
                    8, PropModeReplace, defaults, sizeof(defaults) - 1);
#endif
}
#define startup environmentStartup
#endif

#ifdef T_XCloseDisplay
_Noreturn void xts_child_exit(int status);
#define exit xts_child_exit
#endif

#ifdef T_XSetCloseDownMode
#include "fonts.h"
Colormap makecolmap(Display *, Visual *, int);
Pixmap maketile(Display *, Drawable);
Window crechild(Display *, Window, struct area *);
Window creunmapchild(Display *, Window, struct area *);
static Cursor makecur(Display *display)
{
    return XCreateFontCursor(display, config.fontcursor_good);
}
#endif

#if defined(T_XCloseDisplay) || defined(T_XSetCloseDownMode)
void regdisable(void);
void regenable(void);
#endif

#ifdef T_XCloseDisplay
#include "fonts.h"
#include "windows.h"
#define BT_UNMAP 1
void settimeout(int);
unsigned long cleartimeout(void);

static Window savedFocus;
static int savedRevert;
static void fontfocusstartup(void)
{
    fontstartup();
    if (!Dsp) return;
    XGetInputFocus(Dsp, &savedFocus, &savedRevert);
    XSetInputFocus(Dsp, PointerRoot, RevertToPointerRoot, CurrentTime);
    XSync(Dsp, True);
}
static void fontfocuscleanup(void)
{
    if (Dsp) XSetInputFocus(Dsp, savedFocus, savedRevert, CurrentTime);
    fontcleanup();
}
#endif
#endif
