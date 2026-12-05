#ifndef XTS_DIRECT_WMTEXT_H
#define XTS_DIRECT_WMTEXT_H

#include "visual.h"
#include <locale.h>
#include <X11/Xresource.h>

#ifndef XT_X_RELEASE
#define XT_X_RELEASE 6
#endif

/* XT_LOCALE and XT_LOCALE_MODIFIERS match xts5/tetexec.cfg.in. The
 * browser has its own fixed font, so select that for XT_FONTSET. */
static int localeIndex, fontsetIndex, modifierIndex;
static char *previousCtype;

void localestartup(void)
{
    startup();
    previousCtype = strdup(setlocale(LC_CTYPE, NULL));
}

void localecleanup(void)
{
    if (previousCtype) {
        setlocale(LC_CTYPE, previousCtype);
        free(previousCtype);
    }
    cleanup();
}

void resetlocale(void) { localeIndex = 0; }
int nlocales(void) { return 1; }
int nextlocale(char **name)
{
    if (localeIndex >= nlocales())
        return 0;
    localeIndex++;
    *name = "C";
    return 1;
}

Bool locale_set(char *name)
{
    return setlocale(LC_CTYPE, name) && XSupportsLocale() &&
        XSetLocaleModifiers("") != NULL;
}

void resetfontset(void) { fontsetIndex = 0; }
int nfontset(void) { return 1; }
int nextfontset(char **name)
{
    if (fontsetIndex >= nfontset())
        return 0;
    fontsetIndex++;
    *name = "fixed";
    return 1;
}

void resetlclmod(void) { modifierIndex = 0; }
int nlclmod(void) { return 1; }
int nextlclmod(char **modifier)
{
    if (modifierIndex >= nlclmod())
        return 0;
    modifierIndex++;
    *modifier = "@im=none";
    return 1;
}

XrmDatabase rm_db_open(void)
{
    return XrmGetStringDatabase("");
}

XIM im_open(XrmDatabase db)
{
    return XOpenIM(Dsp, db, NULL, NULL);
}

void cleanup_locale(XIMStyles *styles, XFontSet fs, XIM im, XrmDatabase db)
{
    XFree(styles);
    if (fs)
        XFreeFontSet(Dsp, fs);
    if (im)
        XCloseIM(im);
    if (db)
        XrmDestroyDatabase(db);
}

#ifdef T_XIconifyWindow
/* The TP counts the ClientMessage itself. Run with the XTS
 * XT_DEBUG_OVERRIDE_REDIRECT option so the built-in WM does not also
 * unmap the fixture window and generate a second event. */
static void iconify_startup(void)
{
    config.debug_override_redirect = True;
    startup();
}
#define startup iconify_startup
#endif

#endif
