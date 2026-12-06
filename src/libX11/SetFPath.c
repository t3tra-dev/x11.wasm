#include "browser/CoreFont.h"
#include <sys/stat.h>

int
XSetFontPath(
    Display *display,
    char **directories,
    int ndirs)
{
    char **newPath = NULL;
    int i;

    if (!BrowserValueOrError(&display, ndirs, ndirs >= 0,
	    X11_WASM_XREQ_SET_FONT_PATH)) {
	return Success;
    }
    if ((ndirs > 0) && (directories == NULL)) {
	(void)BrowserValueOrError(&display, 0, 0,
		X11_WASM_XREQ_SET_FONT_PATH);
	return Success;
    }
    for (i = 0; i < ndirs; i++) {
	struct stat info;
        if (!directories[i] || (!BrowserIsSystemFontDirectory(directories[i]) &&
                (stat(directories[i], &info) != 0 || !S_ISDIR(info.st_mode)))) {
	    (void)BrowserValueOrError(&display, i, 0,
		    X11_WASM_XREQ_SET_FONT_PATH);
	    return Success;
	}
    }
    if (ndirs == 0) {
	BrowserClearFontPath();
	return Success;
    }
    newPath = BrowserCopyStringList((const char *const *)directories, ndirs);
    BrowserClearFontPath();
    x11wasm_browserDisplay.fontPathSet = 1;
    x11wasm_browserDisplay.fontPathCount = ndirs;
    x11wasm_browserDisplay.fontPath = newPath;
    return Success;
}
