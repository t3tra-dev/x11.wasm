#include <sys/types.h>
#include <X11/Xresource.h>

/* XTS writes its temporary databases into this module's private MEMFS. */
static inline const char *outfile(const char *filename)
{
    return filename;
}

#if defined(T_XrmGetFileDatabase) || defined(T_XrmGetStringDatabase) \
    || defined(T_XrmSetDatabase) || defined(T_XrmLocaleOfDatabase)
#include <locale.h>

/* Exercise both supported LC_CTYPE settings in Emscripten's musl libc. */
static char *const xrm_locales[] = {"C", "C.UTF-8"};
static size_t xrm_locale_index;

void resetlocale(void)
{
    xrm_locale_index = 0;
}

int nlocales(void)
{
    return sizeof(xrm_locales) / sizeof(xrm_locales[0]);
}

int nextlocale(char **name)
{
    if (xrm_locale_index == (size_t)nlocales()) {
        return 0;
    }
    *name = xrm_locales[xrm_locale_index++];
    return 1;
}

Bool locale_set(char *name)
{
    return setlocale(LC_CTYPE, name) != NULL;
}
#endif

#ifdef T_XrmLocaleOfDatabase
void localestartup(void) { rmstartup(); }
void localecleanup(void) { cleanup(); }
#endif

#ifdef T_XScreenResourceString
/* This TP requires a screen with a SCREEN_RESOURCES property. */
static void xrm_screen_startup(void)
{
    static const char resources[] = "Xts.screen: browser";
    rmstartup();
    if (Dsp != NULL) {
        XChangeProperty(Dsp, DefaultRootWindow(Dsp),
                XInternAtom(Dsp, "SCREEN_RESOURCES", False), XA_STRING, 8,
                PropModeReplace, (const unsigned char *)resources, sizeof(resources) - 1);
    }
}
#define rmstartup xrm_screen_startup
#endif
