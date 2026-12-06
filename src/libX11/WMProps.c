#include "XlibInt.h"
#include <unistd.h>

void
XSetWMProperties(
    Display *display,
    Window window,
    XTextProperty *windowName,
    XTextProperty *iconName,
    char **argv,
    int argc,
    XSizeHints *normalHints,
    XWMHints *wmHints,
    XClassHint *classHints)
{
    if (windowName != NULL) {
	XSetWMName(display, window, windowName);
    }
    if (iconName != NULL) {
	XSetWMIconName(display, window, iconName);
    }
    if (argv != NULL) {
	(void)XSetCommand(display, window, argv, argc);
    }
    char hostname[256] = {0};
    if (gethostname(hostname, sizeof(hostname) - 1) != 0) hostname[0] = '\0';
    XTextProperty machine = {
        (unsigned char *)hostname, XA_STRING, 8, (unsigned long)strlen(hostname)
    };
    XSetWMClientMachine(display, window, &machine);
    if (normalHints != NULL) {
	XSetWMNormalHints(display, window, normalHints);
    }
    if (wmHints != NULL) {
	(void)XSetWMHints(display, window, wmHints);
    }
    if (classHints != NULL) {
        XClassHint hints = *classHints;
        if (!hints.res_name) {
            hints.res_name = getenv("RESOURCE_NAME");
            if (!hints.res_name && argv && argv[0]) {
                char *slash = strrchr(argv[0], '/');
                hints.res_name = slash ? slash + 1 : argv[0];
            }
        }
        XSetClassHint(display, window, &hints);
    }
    const char *locale = setlocale(LC_CTYPE, NULL);
    if (locale) {
        XChangeProperty(display, window, XInternAtom(display, "WM_LOCALE_NAME", False),
                XA_STRING, 8, PropModeReplace, (const unsigned char *)locale, strlen(locale));
    }
}
