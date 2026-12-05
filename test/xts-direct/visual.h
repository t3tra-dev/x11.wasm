#ifndef XTS_DIRECT_VISUAL_H
#define XTS_DIRECT_VISUAL_H

#define VI_WIN 0x1
#define VI_PIX 0x2
#define VI_WIN_PIX (VI_WIN | VI_PIX)

static XVisualInfo *windowVisuals;
static XPixmapFormatValues *pixmapFormats;
static XVisualInfo pixmapVisual;
static int windowVisualCount, pixmapFormatCount, visualIndex;

static void resetvinf(int flags)
{
    XVisualInfo screen = { .screen = DefaultScreen(Dsp) };

    XFree(windowVisuals);
    XFree(pixmapFormats);
    windowVisuals = NULL;
    pixmapFormats = NULL;
    windowVisualCount = pixmapFormatCount = visualIndex = 0;
    if (!flags)
        flags = VI_WIN_PIX;
    if (flags & ~VI_WIN_PIX) {
        delete("Unsupported visual selection flags 0x%x", flags);
        return;
    }
    if (flags & VI_WIN) {
        windowVisuals = XGetVisualInfo(Dsp, VisualScreenMask, &screen, &windowVisualCount);
        if (!windowVisuals || !windowVisualCount)
            delete("No window visuals returned for screen %d", screen.screen);
    }
    if (flags & VI_PIX) {
        pixmapFormats = XListPixmapFormats(Dsp, &pixmapFormatCount);
        if (!pixmapFormats || !pixmapFormatCount)
            delete("No pixmap formats returned");
    }
}

static int nvinf(void)
{
    return windowVisualCount + pixmapFormatCount;
}

static int nextvinf(XVisualInfo **visual)
{
    if (visualIndex >= nvinf())
        return 0;
    if (visualIndex < windowVisualCount) {
        *visual = &windowVisuals[visualIndex];
    } else {
        pixmapVisual = (XVisualInfo){
            .screen = DefaultScreen(Dsp),
            .depth = pixmapFormats[visualIndex - windowVisualCount].depth
        };
        *visual = &pixmapVisual;
    }
    visualIndex++;
    return 1;
}

static Drawable defdraw(Display *display, int flags)
{
    if (!flags || flags == VI_WIN || flags == VI_WIN_PIX)
        return defwin(display);
    if (flags == VI_PIX) {
        int screen = DefaultScreen(display);
        XVisualInfo visual = { .screen = screen, .depth = DefaultDepth(display, screen) };
        return makepixm(display, &visual);
    }
    delete("Unsupported default drawable selection 0x%x", flags);
    return None;
}

#endif
