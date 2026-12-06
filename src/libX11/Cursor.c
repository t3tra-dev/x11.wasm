#include "XlibInt.h"

Cursor
XCreateFontCursor(
    Display *display,
    unsigned int shape)
{
    XColor foreground;
    XColor background;
    Font cursorFont;
    Cursor cursor;

    memset(&foreground, 0, sizeof(foreground));
    memset(&background, 0, sizeof(background));
    background.red = 0xffff;
    background.green = 0xffff;
    background.blue = 0xffff;
    cursorFont = XLoadFont(display, "cursor");
    if (cursorFont == None) {
	return None;
    }
    cursor = XCreateGlyphCursor(display, cursorFont, cursorFont, shape,
	    shape + 1U, &foreground, &background);
    (void)XUnloadFont(display, cursorFont);
    return cursor;
}
