#include "XlibInt.h"

void
XSetWMClientMachine(
    Display *display,
    Window window,
    XTextProperty *textProp)
{
    if ((textProp == NULL) || (textProp->value == NULL)) {
	(void)XDeleteProperty(display, window, XA_WM_CLIENT_MACHINE);
	return;
    }
    (void)XChangeProperty(display, window, XA_WM_CLIENT_MACHINE,
	    textProp->encoding, textProp->format, PropModeReplace,
	    textProp->value, (int)textProp->nitems);
}

void
XSetTextProperty(
    Display *display,
    Window window,
    XTextProperty *textProp,
    Atom property)
{
    if ((textProp == NULL) || (textProp->value == NULL)) {
	(void)XDeleteProperty(display, window, property);
	return;
    }
    (void)XChangeProperty(display, window, property, textProp->encoding,
	    textProp->format, PropModeReplace, textProp->value,
	    (int)textProp->nitems);
}

void
XSetWMName(
    Display *display,
    Window window,
    XTextProperty *textProp)
{
    XSetTextProperty(display, window, textProp, XA_WM_NAME);
}

void
XSetWMIconName(
    Display *display,
    Window window,
    XTextProperty *textProp)
{
    XSetTextProperty(display, window, textProp, XA_WM_ICON_NAME);
}
