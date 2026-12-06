#include "XlibInt.h"
#include "browser/BestSize.h"

Status
XQueryBestTile(
    Display *display,
    Drawable drawable,
    unsigned int width,
    unsigned int height,
    unsigned int *widthReturn,
    unsigned int *heightReturn)
{
    return BrowserQueryBestSize(display, TileShape, drawable, width, height,
	    widthReturn, heightReturn);
}
