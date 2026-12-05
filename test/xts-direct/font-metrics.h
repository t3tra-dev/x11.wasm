#ifndef X11WASM_XTS_FONT_METRICS_H
#define X11WASM_XTS_FONT_METRICS_H

/* A finite font directory allows the suite to request a known absent name. */
#define XTS_BDF_FONTS_ONLY
#include "drawing.h"
#include "windows.h"

/* ABI of the upstream checkfont.c reference fonts and comparison helpers. */
struct fontinfo {
    const char *name;
    XFontStruct *fontstruct;
    const char **string;
    short flag;
};
Font badfont(Display *);
int txtwidth(XFontStruct *, const unsigned char *, int);
int txtwidth16(XFontStruct *, const XChar2b *, int);
int checkfsp(XFontStruct *, XFontStruct *, const char *);
void txtextents(XFontStruct *, const unsigned char *, int, int *, int *, int *, XCharStruct *);
void txtextents16(XFontStruct *, const XChar2b *, int, int *, int *, int *, XCharStruct *);

#ifdef T_XSetFontPath
static char *fontPathVariable(const char *name)
{
    static char good[] = "/xts/fonts,/browser/fonts";
    static char bad[] = "/xts/missing-font-directory";
    if (!strcmp(name, "XT_FONTPATH_GOOD")) return good;
    if (!strcmp(name, "XT_FONTPATH_BAD")) return bad;
    return NULL;
}
#define tet_getvar fontPathVariable
#endif

#endif
