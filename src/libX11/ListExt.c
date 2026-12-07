#include "XlibInt.h"

EMSCRIPTEN_KEEPALIVE char **
XListExtensions(
    Display *display,
    int *nextensionsReturn)
{
    BrowserFlushPixmapRequests(display);
    char **list;
    size_t count = BrowserExtensionCount();
    size_t i;

    (void)display;
    if (!count) {
        if (nextensionsReturn) *nextensionsReturn = 0;
        return NULL;
    }
    list = (char **)ckalloc(sizeof(char *) * (count + 1U));
    for (i = 0; i < count; i++) {
	list[i] = BrowserDupString(BrowserExtensionAt(i, False)->name);
    }
    list[count] = NULL;
    if (nextensionsReturn != NULL) {
	*nextensionsReturn = (int)count;
    }
    return list;
}

void
XFreeExtensionList(
    char **list)
{
    int i;

    if (list != NULL) {
	for (i = 0; list[i] != NULL; i++) {
	    ckfree(list[i]);
	}
	ckfree(list);
    }
}
