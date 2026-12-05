#ifndef XTS_DIRECT_VISUAL_H
#define XTS_DIRECT_VISUAL_H

#ifndef VI_WIN
#define VI_WIN 0x1
#define VI_PIX 0x2
#define VI_WIN_PIX (VI_WIN | VI_PIX)
#define VI_ALT_WIN 0x4
#define VI_ALT_PIX 0x8
#define VI_ALT_WIN_PIX (VI_ALT_WIN | VI_ALT_PIX)
#endif

static XVisualInfo *windowVisuals;
static int *pixmapDepths;
static XVisualInfo pixmapVisual;
static int windowVisualCount, pixmapDepthCount, visualIndex;

static int visualScreen(Display *display, int flags)
{
    if ((flags & ~(VI_WIN_PIX | VI_ALT_WIN_PIX)) ||
        ((flags & VI_WIN_PIX) && (flags & VI_ALT_WIN_PIX))) {
        delete("Unsupported visual selection flags 0x%x", flags);
        return -1;
    }
    if (flags & VI_ALT_WIN_PIX) {
        if (config.alt_screen < 0 || config.alt_screen >= ScreenCount(display)) {
            delete("No alternate screen available");
            return -1;
        }
        return config.alt_screen;
    }
    return DefaultScreen(display);
}

void resetvinf(int flags)
{
    XVisualInfo screen = { .screen = visualScreen(Dsp, flags) };

    XFree(windowVisuals);
    XFree(pixmapDepths);
    windowVisuals = NULL;
    pixmapDepths = NULL;
    windowVisualCount = pixmapDepthCount = visualIndex = 0;
    if (!flags)
        flags = VI_WIN_PIX;
    if (screen.screen < 0) return;
    if (flags & (VI_WIN | VI_ALT_WIN)) {
        windowVisuals = XGetVisualInfo(Dsp, VisualScreenMask, &screen, &windowVisualCount);
        if (!windowVisuals || !windowVisualCount)
            delete("No window visuals returned for screen %d", screen.screen);
    }
    if (flags & (VI_PIX | VI_ALT_PIX)) {
        pixmapDepths = XListDepths(Dsp, screen.screen, &pixmapDepthCount);
        pixmapVisual = (XVisualInfo){ .screen = screen.screen };
        if (!pixmapDepths || !pixmapDepthCount)
            delete("No pixmap depths returned for screen %d", screen.screen);
    }
}

int nvinf(void)
{
    return windowVisualCount + pixmapDepthCount;
}

int nextvinf(XVisualInfo **visual)
{
    if (visualIndex >= nvinf())
        return 0;
    if (visualIndex < windowVisualCount) {
        *visual = &windowVisuals[visualIndex];
    } else {
        pixmapVisual.depth = pixmapDepths[visualIndex - windowVisualCount];
        *visual = &pixmapVisual;
    }
    visualIndex++;
    return 1;
}

Drawable defdraw(Display *display, int flags)
{
    int screen = visualScreen(display, flags);
    if (screen < 0) return None;
    XVisualInfo visual = { .screen = screen, .depth = DefaultDepth(display, screen) };
    if (flags == VI_PIX || flags == VI_ALT_PIX)
        return makepixm(display, &visual);
    if (!XMatchVisualInfo(display, screen, visual.depth, DefaultVisual(display, screen)->class, &visual)) {
        delete("Cannot resolve the default visual for screen %d", screen);
        return None;
    }
    return makewin(display, &visual);
}

#endif
