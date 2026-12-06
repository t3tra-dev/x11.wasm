#include "XlibInt.h"
#include "browser/WindowColormap.h"

/* Drawing retains X pixel values. Presentation resolves an 8-bit window's
 * indices through its current colormap, including pixels drawn before a store. */
typedef struct {
    unsigned int colors[256];
    unsigned int fractions[256];
    int grayscale;
} BrowserPalette;

static void
BrowserReadPalette(Colormap map, BrowserPalette *palette)
{
    X11WasmResource *resource = BrowserColormapResource(map);
    palette->grayscale = resource && resource->visual && resource->visual->class == GrayScale;
    for (unsigned i = 0; i < 256; i++) {
        XColor color = {0};
        BrowserLookupColorEntry(map, i, &color);
        if (palette->grayscale) {
            const unsigned rgb[] = {color.red, color.green, color.blue};
            unsigned base = 0, fractions = 0;
            for (int c = 0; c < 3; c++) {
                /* Two neighboring canvas levels are 257 DAC units apart.
                 * Round their mixing ratio to a count out of 256 pixels. */
                base = (base << 8) | (rgb[c] / 257);
                fractions = (fractions << 8) | (((rgb[c] % 257) * 256 + 128) / 257);
            }
            palette->colors[i] = base;
            palette->fractions[i] = fractions;
        } else {
            palette->colors[i] = ((unsigned)(color.red >> 8) << 16) |
                    ((unsigned)(color.green >> 8) << 8) | (color.blue >> 8);
        }
    }
}

void
BrowserSyncWindowColormap(X11WasmResource *window)
{
    if (!window || window->type != X11_WASM_RESOURCE_WINDOW) return;
    BrowserPalette palette;
    if (window->depth == 8) BrowserReadPalette(window->atts.colormap, &palette);
    X11WasmJsSetWindowColormap(BrowserJsXId(window->id), BrowserJsXId(window->atts.colormap),
            window->depth == 8 ? palette.colors : NULL,
            window->depth == 8 && palette.grayscale ? palette.fractions : NULL);
}

void
BrowserRefreshColormap(Colormap map)
{
    BrowserPalette palette;
    int loaded = 0;
    for (X11WasmResource *r = x11wasm_browserDisplay.resourceList; r; r = r->nextPtr) {
        if (r->type != X11_WASM_RESOURCE_WINDOW || r->depth != 8 || r->atts.colormap != map)
            continue;
        if (!loaded) {
            BrowserReadPalette(map, &palette);
            loaded = 1;
        }
        X11WasmJsSetWindowColormap(BrowserJsXId(r->id), BrowserJsXId(map), palette.colors,
                palette.grayscale ? palette.fractions : NULL);
    }
}

static void
BrowserNotifyColormapInstallState(
    Colormap colormap,
    int state)
{
    X11WasmResource *resourcePtr;

    for (resourcePtr = x11wasm_browserDisplay.resourceList; resourcePtr != NULL;
	    resourcePtr = resourcePtr->nextPtr) {
	if ((resourcePtr->type == X11_WASM_RESOURCE_WINDOW)
		&& (resourcePtr->atts.colormap == colormap)) {
	    (void)BrowserQueueColormapNotify(resourcePtr, colormap, False,
		    state);
	}
    }
}

void
BrowserInstallScreenColormap(Colormap colormap)
{
    int screen = BrowserColormapScreen(colormap);
    if (screen < 0) return;
    Colormap *installed = BrowserScreenInstalledColormap(screen);
    Colormap old = *installed;
    X11WasmResource *oldPtr, *newPtr;

    if (old == colormap) {
	return;
    }
    *installed = colormap;
    oldPtr = BrowserColormapResource(old);
    newPtr = BrowserColormapResource(colormap);
    if (oldPtr != NULL) oldPtr->colormapInstalled = 0;
    if (newPtr != NULL) newPtr->colormapInstalled = 1;
    BrowserNotifyColormapInstallState(old, ColormapUninstalled);
    BrowserNotifyColormapInstallState(colormap, ColormapInstalled);
}

void
BrowserReleaseColormap(Colormap colormap)
{
    X11WasmResource *windowPtr;

    for (BrowserClient *client = &x11wasm_primaryClient; client; client = client->next) {
        Display *dpy = client->display;
        if (dpy && dpy->cms.release) dpy->cms.release(dpy, colormap);
    }

    int screen = BrowserColormapScreen(colormap);
    if (screen >= 0 && *BrowserScreenInstalledColormap(screen) == colormap) {
	BrowserInstallScreenColormap(DefaultColormap(&x11wasm_browserDisplay.display, screen));
    }
    for (windowPtr = x11wasm_browserDisplay.resourceList; windowPtr != NULL;
	    windowPtr = windowPtr->nextPtr) {
	if (windowPtr->type == X11_WASM_RESOURCE_WINDOW
		&& windowPtr->atts.colormap == colormap) {
	    windowPtr->atts.colormap = None;
	    BrowserSyncWindowColormap(windowPtr);
	    BrowserNotifyWindowColormap(windowPtr, colormap);
	}
    }
}
