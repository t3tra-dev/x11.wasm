#ifndef XTS_DIRECT_WMTEXT_H
#define XTS_DIRECT_WMTEXT_H

#include "visual.h"
#include "fonts.h"
#include <locale.h>
#include <X11/Xresource.h>

#ifdef T_XUnsetICFocus
#include <emscripten.h>

/* The browser input method publishes its focused window on the DOM input element.
 * XNFocusWindow itself stays attached to the IC across the notification. */
static Window browser_im_focus_window(void)
{
    return EM_ASM_INT({
        const input = document.querySelector('[data-x11-wasm-ic-focused="1"]');
        return input ? Number(input.getAttribute('data-x11-wasm-ic-window')) : 0;
    });
}

static void observe_unset_ic_focus(XIC ic)
{
    Window window = None;
    if (XGetICValues(ic, XNFocusWindow, &window, NULL) || window == None ||
            browser_im_focus_window() != window) {
        tet_infoline("The input method did not receive focus for the fixture window");
        tet_result(TET_FAIL);
    }
    XUnsetICFocus(ic);
    if (browser_im_focus_window() != None) {
        tet_infoline("The input method still has focus after XUnsetICFocus");
        tet_result(TET_FAIL);
    }
}
#define XUnsetICFocus observe_unset_ic_focus
#endif

#ifndef XT_X_RELEASE
#define XT_X_RELEASE 6
#endif

/* XT_LOCALE, XT_LOCALE_MODIFIERS and XT_FONTSET from xts5/tetexec.cfg.in. */
static char *const fontsets[] = {
    "-vsw-*-*-r-normal--*-120-75-75-*-*-*-*",
    "-vsw-*-*-r-normal--*-180-75-75-*-*-*-*",
};
static int localeIndex, fontsetIndex, modifierIndex;
static char *previousCtype;

void localestartup(void)
{
    fontstartup();
    previousCtype = strdup(setlocale(LC_CTYPE, NULL));
}

void localecleanup(void)
{
    if (previousCtype) {
        setlocale(LC_CTYPE, previousCtype);
        free(previousCtype);
    }
    fontcleanup();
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
int nfontset(void) { return (int)(sizeof(fontsets) / sizeof(fontsets[0])); }
int nextfontset(char **name)
{
    if (fontsetIndex >= nfontset())
        return 0;
    *name = fontsets[fontsetIndex++];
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

#if defined(T_XmbDrawString) || defined(T_XwcDrawString) || \
    defined(T_XmbDrawImageString) || defined(T_XwcDrawImageString) || \
    defined(T_XmbDrawText) || defined(T_XwcDrawText)
#include "drawing.h"
#include <unistd.h>
extern const char *TestName;

int linklocale(char *locale)
{
    char source[128], link[128];
    snprintf(source, sizeof(source), "/xts/%s/a%d.%s.dat", TestName, tet_thistest, locale);
    snprintf(link, sizeof(link), "/xts/%s/a%d.dat", TestName, tet_thistest);
    return access(source, R_OK) == 0 && symlink(source, link) == 0;
}

void unlinklocales(void)
{
    char link[128];
    snprintf(link, sizeof(link), "/xts/%s/a%d.dat", TestName, tet_thistest);
    unlink(link);
}
#endif

#ifdef T_XSetWMProperties
/* The WM_CLASS child checkers set or remove RESOURCE_NAME. */
int xtest_putenv(char *);
#endif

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
