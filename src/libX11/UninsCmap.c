#include "XlibInt.h"
#include "browser/WindowColormap.h"

int
XUninstallColormap(Display *display, Colormap colormap)
{
    int screen = BrowserColormapScreen(colormap);
    if (BrowserColormapOrError(&display, colormap, X11_WASM_XREQ_UNINSTALL_COLORMAP, 0)
            && screen >= 0 && *BrowserScreenInstalledColormap(screen) == colormap) {
        BrowserInstallScreenColormap(DefaultColormap(display, screen));
    }
    return Success;
}
