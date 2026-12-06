#ifndef X11WASM_BROWSER_COREFONT_H
#define X11WASM_BROWSER_COREFONT_H

#include "XlibInt.h"

#pragma GCC visibility push(hidden)

/* Store the Canvas style with the client font information so its metrics
 * remain usable after a GC changes fonts or the original font XID is closed. */
typedef struct {
    XExtData extension;
    int pixels;
    char family[];
} BrowserCanvasFont;

char *
BrowserFontXLFDForFamily(
    const char *family,
    int pixelSize);
const BrowserCanvasFont *
BrowserCanvasFontInfo(const XFontStruct *font);
XFontStruct *
BrowserAllocFontStruct(
    Display *display,
    Font fid,
    const char *fontName,
    const char *familyName,
    int pixelSize,
    int pointSize);
void
BrowserFreeFontStruct(
    XFontStruct *fontPtr);
char **
BrowserCopyStringList(
    const char *const *source,
    int count);
int
BrowserIsSystemFontDirectory(const char *path);
int
BrowserHasSystemFontPath(void);
X11WasmResource *
BrowserOpenFont(Display *display, const char *name);
extern const char *const BrowserDefaultFontPath[1];

int
BrowserMeasureCoreText(const XFontStruct *font, const char *bytes, const XChar2b *wide,
        int count, int *direction, int *ascent, int *descent, XCharStruct *overall);
void
BrowserSetTextExtents(
    int width,
    int ascent,
    int descent,
    int *directionReturn,
    int *fontAscentReturn,
    int *fontDescentReturn,
    XCharStruct *overallReturn);
Status
BrowserQueryTextMetrics(Display *display, XID fontId, const char *bytes, const XChar2b *wide,
        int count, int *direction, int *ascent, int *descent, XCharStruct *overall);

int
BrowserDrawCoreString(Display *display, Drawable drawable, GC gc, int x, int y,
        const void *text, int count, int twoByte, int image, int *advance);
int
BrowserDrawTextItems(Display *display, Drawable drawable, GC gc, int x, int y,
        const XTextItem *items, const XTextItem16 *items16, int count);

#pragma GCC visibility pop

#endif
