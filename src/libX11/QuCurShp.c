#include "XlibInt.h"
#include "browser/BestSize.h"

Status
XQueryBestCursor(
    Display *display,
    Drawable drawable,
    unsigned int width,
    unsigned int height,
    unsigned int *widthReturn,
    unsigned int *heightReturn)
{
    return BrowserQueryBestSize(display, CursorShape, drawable, width, height,
	    widthReturn, heightReturn);
}
