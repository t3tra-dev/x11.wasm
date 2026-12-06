#include "XlibInt.h"
#include "browser/BestSize.h"

Status
XQueryBestSize(
    Display *display,
    int shape,
    Drawable drawable,
    unsigned int width,
    unsigned int height,
    unsigned int *widthReturn,
    unsigned int *heightReturn)
{
    return BrowserQueryBestSize(display, shape, drawable, width, height,
	    widthReturn, heightReturn);
}
