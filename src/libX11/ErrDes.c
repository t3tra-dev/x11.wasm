#include "XlibInt.h"

EMSCRIPTEN_KEEPALIVE int
XGetErrorText(
    Display *display,
    int code,
    char *buffer,
    int length)
{
    (void)display;
    BrowserCopyString(buffer, length, BrowserErrorText(code));
    return Success;
}

EMSCRIPTEN_KEEPALIVE int
XGetErrorDatabaseText(
    Display *display,
    const char *name,
    const char *message,
    const char *defaultString,
    char *buffer,
    int length)
{
    int code;

    (void)display;
    if ((name != NULL) && (strcmp(name, "XProtoError") == 0)
	    && BrowserErrorCodeForName(message, &code)) {
	BrowserCopyString(buffer, length, BrowserErrorText(code));
    } else {
	BrowserCopyString(buffer, length, defaultString);
    }
    return Success;
}
