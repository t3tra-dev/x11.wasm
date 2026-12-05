#ifndef X11WASM_XTS_FONT_METRICS_H
#define X11WASM_XTS_FONT_METRICS_H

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

#endif
