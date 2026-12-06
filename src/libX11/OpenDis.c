#include "XlibInt.h"

Display *
XOpenDisplay(
    _Xconst char *displayName)
{
    return BrowserOpenConnection(displayName);
}
