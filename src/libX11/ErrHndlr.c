#include "XlibInt.h"

XErrorHandler
XSetErrorHandler(
    XErrorHandler handler)
{
    XErrorHandler oldHandler = (x11wasm_errorHandler != NULL) ? x11wasm_errorHandler
	    : BrowserDefaultErrorHandler;
    x11wasm_errorHandler = (handler != NULL) ? handler : BrowserDefaultErrorHandler;
    return oldHandler;
}

XIOErrorHandler
XSetIOErrorHandler(
    XIOErrorHandler handler)
{
    XIOErrorHandler oldHandler = (x11wasm_ioErrorHandler != NULL) ? x11wasm_ioErrorHandler
	    : BrowserDefaultIOErrorHandler;
    x11wasm_ioErrorHandler = (handler != NULL) ? handler : BrowserDefaultIOErrorHandler;
    return oldHandler;
}
