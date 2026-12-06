/* Visuals, colormaps and color allocation. */

#ifndef X11WASM_LIBX11_BROWSER_COLOR_H
#define X11WASM_LIBX11_BROWSER_COLOR_H

#include <X11Wasm/Browser.h>

typedef struct X11WasmNamedColor {
    const char *name;
    unsigned short red;
    unsigned short green;
    unsigned short blue;
} X11WasmNamedColor;

extern const X11WasmNamedColor x11wasm_browserNamedColors[];
extern const size_t x11wasm_browserNamedColorCount;

/* Visuals and colormap resources. */
int BrowserColormapScreen(Colormap colormap);
Colormap *BrowserScreenInstalledColormap(int screen);
int BrowserCollectVisualInfos(
    Display *display,
    long mask,
    const XVisualInfo *templatePtr,
    XVisualInfo *infoList);
int BrowserColormapOrError(
    Display **displayPtr,
    Colormap colormap,
    unsigned char requestCode,
    int allowNone);
X11WasmResource *BrowserColormapResource(
    Colormap colormap);
void BrowserInitColormapCells(X11WasmResource *map, unsigned long client);
void BrowserMoveColormapColors(X11WasmResource *from, X11WasmResource *to, unsigned long client);
void BrowserFillVisualInfo(
    XVisualInfo *infoPtr,
    Visual *visualPtr,
    int screen,
    int depth);
void BrowserReleaseColormap(Colormap colormap);
void BrowserRefreshColormap(Colormap map);
int BrowserResolveWindowColormap(
    Display **displayPtr,
    X11WasmResource *parentPtr,
    Visual *visual,
    Colormap requested,
    Colormap *resolved,
    unsigned char requestCode);
int BrowserVisualInfoMatches(
    const XVisualInfo *infoPtr,
    long mask,
    const XVisualInfo *templatePtr);
Visual *BrowserFindVisual(Screen *screen, VisualID id, int *depthReturn);

/* Parsing, allocating and sharing colors. */
void BrowserInitDefaultColorCells(X11WasmResource *map, const Screen *screen);
int BrowserColorSlotFree(X11WasmResource *map, int bank, unsigned long key);
void BrowserCreateWritableCell(X11WasmResource *map, int bank, unsigned long key, unsigned long owner);
void BrowserShareColorComponent(X11WasmResource *map, unsigned long pixel, unsigned long source, int channel);
void BrowserCloseColorAllocations(unsigned long client, int mode, Bool temporaryOnly);
void BrowserFreeColorList(
    X11WasmResource *resourcePtr);
int BrowserLookupColorEntry(
    Colormap colormap,
    unsigned long pixel,
    XColor *colorPtr);
int BrowserParseColor(
    const char *name,
    XColor *colorPtr);
int BrowserParseHexComponent(
    const char *string,
    size_t digits,
    unsigned int *valuePtr);
int BrowserParseRgbHexSpec(
    const char *string,
    unsigned int *redPtr,
    unsigned int *greenPtr,
    unsigned int *bluePtr);
int BrowserParseRgbiComponent(
    const char **cursorPtr,
    unsigned int *valuePtr);
int BrowserParseRgbiSpec(
    const char *string,
    unsigned int *redPtr,
    unsigned int *greenPtr,
    unsigned int *bluePtr);

#endif /* X11WASM_LIBX11_BROWSER_COLOR_H */
