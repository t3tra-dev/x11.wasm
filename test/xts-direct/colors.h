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

static int maxsize(XVisualInfo *vi)
{
    if (vi->class != DirectColor && vi->class != TrueColor)
        return vi->colormap_size;
    int red = __builtin_popcountl(vi->red_mask);
    int green = __builtin_popcountl(vi->green_mask);
    int blue = __builtin_popcountl(vi->blue_mask);
    int bits = red < green ? red : green;
    return 1 << (bits < blue ? bits : blue);
}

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
