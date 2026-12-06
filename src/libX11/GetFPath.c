#include "browser/CoreFont.h"

char **
XGetFontPath(
    Display *display,
    int *npathsReturn)
{
    BrowserFlushPixmapRequests(display);
    char **path;
    int count;

    (void)display;
    if (x11wasm_browserDisplay.fontPathSet) {
	count = x11wasm_browserDisplay.fontPathCount;
	path = BrowserCopyStringList((const char *const *)x11wasm_browserDisplay.fontPath,
		count);
    } else {
	count = (int)(sizeof(BrowserDefaultFontPath)
		/ sizeof(BrowserDefaultFontPath[0]));
	path = BrowserCopyStringList(BrowserDefaultFontPath, count);
    }
    if (npathsReturn != NULL) {
	*npathsReturn = count;
    }
    return path;
}

int
XFreeFontPath(
    char **list)
{
    return XFreeFontNames(list);
}
