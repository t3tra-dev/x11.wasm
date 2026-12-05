#include "visual.h"

static unsigned long selectedVisualClasses;
static int selectedVisualCount;

static unsigned long visualsupported(Display *dpy, unsigned long mask)
{
    XVisualInfo screen = { .screen = DefaultScreen(dpy) };
    int count = 0;
    XVisualInfo *visuals = XGetVisualInfo(dpy, VisualScreenMask, &screen, &count);
    unsigned long classes = 0;

    for (int i = 0; i < count; i++)
        classes |= 1UL << visuals[i].class;
    XFree(visuals);
    return mask ? classes & mask : classes;
}

int maxsize(XVisualInfo *vi);

static void resetsupvis(unsigned long mask)
{
    resetvinf(VI_WIN);
    selectedVisualClasses = mask;
    selectedVisualCount = 0;
}

static int nextsupvis(XVisualInfo **vi)
{
    while (nextvinf(vi)) {
        if (selectedVisualClasses & (1UL << (*vi)->class)) {
            selectedVisualCount++;
            return 1;
        }
    }
    return 0;
}

static int nsupvis(void)
{
    return selectedVisualCount;
}

static Colormap makecolmap(Display *dpy, Visual *visual, int alloc)
{
    return XCreateColormap(dpy, DefaultRootWindow(dpy), visual, alloc);
}

static Colormap badcolormap(Display *dpy, Window window)
{
    Colormap map = XCreateColormap(dpy, window, DefaultVisual(dpy, DefaultScreen(dpy)), AllocNone);
    if (!map)
        delete("Could not create a colormap for the BadColor test");
    else
        XFreeColormap(dpy, map);
    return map;
}

static char *color_config_var(const char *name)
{
    if (!strcmp(name, "XT_GOOD_COLORNAME"))
        return config.good_colorname;
    if (!strcmp(name, "XT_BAD_COLORNAME"))
        return config.bad_colorname;
    return NULL;
}
#define tet_getvar color_config_var

#ifdef T_XCreateFontCursor
static char **savedFontPath;
static int savedFontPathCount;

static void fontstartup(void)
{
    char *path = "/browser/fonts"; /* The port's built-in cursor font. */
    startup();
    if (Dsp) {
        savedFontPath = XGetFontPath(Dsp, &savedFontPathCount);
        XSetFontPath(Dsp, &path, 1);
        XSync(Dsp, True);
    }
}

static void fontcleanup(void)
{
    if (Dsp) {
        XSetFontPath(Dsp, savedFontPath, savedFontPathCount);
        XFreeFontPath(savedFontPath);
    }
    cleanup();
}
#endif
