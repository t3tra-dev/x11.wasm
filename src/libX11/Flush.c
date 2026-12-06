#include "XlibInt.h"

int XFlush(Display *display)
{
    return BrowserCompleteRequest(display, 1);
}
