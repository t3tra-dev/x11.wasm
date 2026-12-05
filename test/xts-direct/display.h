#ifndef X11_WASM_XTS_DISPLAY_H
#define X11_WASM_XTS_DISPLAY_H

#include <unistd.h>
#include <X11/cursorfont.h>

int xtest_putenv(char *);

#ifdef T_XOpenDisplay
static void resourceStartup(void)
{
    static const unsigned char defaults[] = "xts.foreground: red\n";
    startup();
    if (Dsp) XChangeProperty(Dsp, DefaultRootWindow(Dsp), XA_RESOURCE_MANAGER, XA_STRING,
                             8, PropModeReplace, defaults, sizeof(defaults) - 1);
}
#define startup resourceStartup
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
static void setxtfontpath(void)
{
    char *path = "/xts/fonts";
    XSetFontPath(Dsp, &path, 1);
    XSync(Dsp, True);
}
#endif
#endif
