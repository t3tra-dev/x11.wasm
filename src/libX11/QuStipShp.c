#include "XlibInt.h"
#include "browser/BestSize.h"

Status
XQueryBestStipple(
    Display *display,
    Drawable drawable,
    unsigned int width,
    unsigned int height,
    unsigned int *widthReturn,
    unsigned int *heightReturn)
{
    return BrowserQueryBestSize(display, StippleShape, drawable, width, height,
	    widthReturn, heightReturn);
}
