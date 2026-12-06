#include "XlibInt.h"
#include "browser/WindowColormap.h"

int
XInstallColormap(Display *display, Colormap colormap)
{
    if (BrowserColormapOrError(&display, colormap, X11_WASM_XREQ_INSTALL_COLORMAP, 0)) {
	BrowserInstallScreenColormap(colormap);
    }
    return Success;
}
