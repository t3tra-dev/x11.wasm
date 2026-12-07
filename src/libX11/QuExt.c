#include "XlibInt.h"

EMSCRIPTEN_KEEPALIVE Bool
XQueryExtension(
    Display *display,
    const char *name,
    int *majorOpcodeReturn,
    int *firstEventReturn,
    int *firstErrorReturn)
{
    BrowserFlushPixmapRequests(display);
    const X11WasmExtensionInfo *extensionPtr = BrowserFindExtension(name, name ? strlen(name) : 0, False);

    (void)display;
    if (majorOpcodeReturn != NULL) {
	*majorOpcodeReturn = (extensionPtr != NULL)
		? extensionPtr->majorOpcode : 0;
    }
    if (firstEventReturn != NULL) {
	*firstEventReturn = (extensionPtr != NULL)
		? extensionPtr->firstEvent : 0;
    }
    if (firstErrorReturn != NULL) {
	*firstErrorReturn = (extensionPtr != NULL)
		? extensionPtr->firstError : 0;
    }
    return (extensionPtr != NULL) ? True : False;
}
