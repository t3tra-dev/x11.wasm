#include "XlibInt.h"

void
BrowserSetWindowColormapWindows(
    Window window,
    const unsigned char *data,
    unsigned long windowCount)
{
    X11WasmDString colormapWindows;
    Window targetWindow = BrowserWindowMetadataTarget(window);
    unsigned long i;

    X11WasmDStringInit(&colormapWindows);
    for (i = 0; (data != NULL) && (i < windowCount); i++) {
	Window colormapWindow = (Window)BrowserPropertyAtomAt(data, i);
	char buffer[X11_WASM_INTEGER_SPACE];

	snprintf(buffer, sizeof(buffer), "%u",
		(unsigned int)BrowserJsXId(colormapWindow));
	X11WasmDStringAppendElement(&colormapWindows, buffer);
    }
    (void)X11WasmJsSetWindowColormapWindows(BrowserJsXId(targetWindow),
	    X11WasmDStringValue(&colormapWindows),
	    X11WasmDStringLength(&colormapWindows));
    X11WasmDStringFree(&colormapWindows);
}

void
BrowserApplyWindowColormapWindowsProperty(
    Window window,
    X11WasmProperty *propertyPtr)
{
    if ((propertyPtr == NULL) || (propertyPtr->type != XA_WINDOW)
	    || (propertyPtr->format != 32)) {
	BrowserSetWindowColormapWindows(window, NULL, 0);
	return;
    }
    BrowserSetWindowColormapWindows(window, propertyPtr->data,
	    propertyPtr->nitems);
}

unsigned int
BrowserStandardColormapXId(
    XID xid)
{
    if ((xid == None) || (xid == ReleaseByFreeingColormap)) {
	return (unsigned int)xid;
    }
    return BrowserJsXId(xid);
}

void
BrowserSetWindowStandardColormaps(
    Window window,
    Atom property,
    const unsigned char *data,
    int count)
{
    Display *display = X11WasmGetDisplay(NULL);
    Window targetWindow = BrowserWindowMetadataTarget(window);
    X11WasmDString maps;
    char *propertyName;
    int i;

    propertyName = XGetAtomName(display, property);
    if (propertyName == NULL) {
	return;
    }
    if ((data == NULL) || (count <= 0)) {
	(void)X11WasmJsSetWindowStandardColormaps(
		BrowserJsXId(targetWindow), propertyName,
		(int)strlen(propertyName), NULL, 0, 0);
	XFree(propertyName);
	return;
    }

    X11WasmDStringInit(&maps);
    X11WasmDStringAppend(&maps, "[", 1);
    for (i = 0; i < count; i++) {
	XStandardColormap cmap;
	char buffer[512];

	memcpy(&cmap, data + ((size_t)i * sizeof(cmap)), sizeof(cmap));
	snprintf(buffer, sizeof(buffer),
		"%s{\"colormap\":%u,\"redMax\":%lu,\"redMult\":%lu,"
		"\"greenMax\":%lu,\"greenMult\":%lu,\"blueMax\":%lu,"
		"\"blueMult\":%lu,\"basePixel\":%lu,\"visualid\":%lu,"
		"\"killid\":%u}",
		(i > 0) ? "," : "",
		BrowserStandardColormapXId(cmap.colormap),
		cmap.red_max, cmap.red_mult, cmap.green_max, cmap.green_mult,
		cmap.blue_max, cmap.blue_mult, cmap.base_pixel,
		(unsigned long)cmap.visualid,
		BrowserStandardColormapXId(cmap.killid));
	X11WasmDStringAppend(&maps, buffer, -1);
    }
    X11WasmDStringAppend(&maps, "]", 1);
    (void)X11WasmJsSetWindowStandardColormaps(BrowserJsXId(targetWindow),
	    propertyName, (int)strlen(propertyName), X11WasmDStringValue(&maps),
	    X11WasmDStringLength(&maps), count);
    X11WasmDStringFree(&maps);
    XFree(propertyName);
}

void
BrowserApplyWindowStandardColormapProperty(
    Window window,
    Atom property,
    X11WasmProperty *propertyPtr)
{
    if ((propertyPtr == NULL) || (propertyPtr->type != XA_RGB_COLOR_MAP)
	    || (propertyPtr->format != 32)
	    || (propertyPtr->dataLength < (int)sizeof(XStandardColormap))
	    || ((propertyPtr->dataLength % (int)sizeof(XStandardColormap))
		!= 0)) {
	BrowserSetWindowStandardColormaps(window, property, NULL, 0);
	return;
    }
    BrowserSetWindowStandardColormaps(window, property, propertyPtr->data,
	    propertyPtr->dataLength / (int)sizeof(XStandardColormap));
}
