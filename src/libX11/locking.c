#include "XlibInt.h"

Status
XInitThreads(void)
{
    BrowserInitDisplay();
    x11wasm_browserDisplay.threadsInitialized = 1;
    return True;
}

Status
XFreeThreads(void)
{
    BrowserInitDisplay();
    x11wasm_browserDisplay.threadsInitialized = 0;
    for (BrowserClient *c = &x11wasm_primaryClient; c; c = c->next) c->lockDepth = 0;
    return True;
}
