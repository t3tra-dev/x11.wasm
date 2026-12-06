#include "XlibInt.h"

XPixmapFormatValues *
XListPixmapFormats(
    Display *display,
    int *countReturn)
{
    XPixmapFormatValues *formatList;
    int count;
    int i;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (countReturn != NULL) {
	*countReturn = 0;
    }
    count = display->nformats;
    if ((count <= 0) || (display->pixmap_format == NULL)) {
	return NULL;
    }

    formatList = (XPixmapFormatValues *)ckalloc(
	    sizeof(XPixmapFormatValues) * (size_t)count);
    for (i = 0; i < count; i++) {
	formatList[i].depth = display->pixmap_format[i].depth;
	formatList[i].bits_per_pixel = display->pixmap_format[i].bits_per_pixel;
	formatList[i].scanline_pad = display->pixmap_format[i].scanline_pad;
    }
    if (countReturn != NULL) {
	*countReturn = count;
    }
    return formatList;
}
