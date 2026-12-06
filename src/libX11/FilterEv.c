#include "XlibInt.h"

Bool
XFilterEvent(
    XEvent *event,
    Window window)
{
    return BrowserFilterEventForIM(event, window) ? True : False;
}
