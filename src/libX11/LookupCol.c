#include "browser/Colormap.h"

Status
XLookupColor(Display *display, Colormap id, _Xconst char *name, XColor *exact, XColor *screen)
{
    if (!BrowserColormapOrError(&display, id, X11_WASM_XREQ_LOOKUP_COLOR, 0)) return False;
    XColor color;
    if (!BrowserParseColor(name, &color)) return False;
    if (exact) *exact = color;
    if (screen) {
        unsigned short rgb[3];
        BrowserResolveRGB(BrowserColormapResource(id), &color, rgb);
        *screen = color;
        screen->red = rgb[0]; screen->green = rgb[1]; screen->blue = rgb[2];
    }
    return True;
}
