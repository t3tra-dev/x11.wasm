#ifndef X11WASM_XTS_FONTS_H
#define X11WASM_XTS_FONTS_H

static char **savedFontPath;
static int savedFontPathCount;

static void setxtfontpath(void)
{
    char *path[] = {
        "/xts/fonts",
#ifndef XTS_BDF_FONTS_ONLY
        "/browser/fonts", /* The standard cursor font and browser families. */
#endif
    };
    XSetFontPath(Dsp, path, sizeof(path) / sizeof(path[0]));
    XSync(Dsp, True);
}

static void fontstartup(void)
{
    startup();
    if (Dsp) {
        savedFontPath = XGetFontPath(Dsp, &savedFontPathCount);
        setxtfontpath();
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
