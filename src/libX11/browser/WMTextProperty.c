#include "XlibInt.h"

Status
BrowserFetchTextPropertyString(
    Display *display,
    Window window,
    Atom property,
    char **stringReturn)
{
    XTextProperty textProp;
    char **list = NULL;
    int count = 0;
    Status status = 0;

    if (stringReturn != NULL) {
	*stringReturn = NULL;
    }
    if (stringReturn == NULL) {
	return 0;
    }
    memset(&textProp, 0, sizeof(textProp));
    if (!XGetTextProperty(display, window, &textProp, property)) {
	return 0;
    }
    if (BrowserPropertyIsTextEncoding(textProp.encoding)
	    && BrowserTextPropertyToStringList(&textProp, &list, &count)
	    && (count > 0) && (list != NULL) && (list[0] != NULL)) {
	*stringReturn = BrowserDupString(list[0]);
	status = 1;
    }
    if (list != NULL) {
	XFreeStringList(list);
    }
    if (textProp.value != NULL) {
	XFree(textProp.value);
    }
    return status;
}

void
BrowserSetWMPropertiesFromStrings(
    Display *display,
    Window window,
    const char *windowName,
    const char *iconName,
    char **argv,
    int argc,
    XSizeHints *normalHints,
    XWMHints *wmHints,
    XClassHint *classHints,
    XICCEncodingStyle style)
{
    XTextProperty windowNameProp;
    XTextProperty iconNameProp;
    XTextProperty *windowNamePtr = NULL;
    XTextProperty *iconNamePtr = NULL;
    char *windowNameList[1];
    char *iconNameList[1];

    memset(&windowNameProp, 0, sizeof(windowNameProp));
    memset(&iconNameProp, 0, sizeof(iconNameProp));
    if (windowName != NULL) {
	windowNameList[0] = (char *)windowName;
	if (BrowserTextListToTextProperty(display, windowNameList, 1, style,
		&windowNameProp) == Success) {
	    windowNamePtr = &windowNameProp;
	}
    }
    if (iconName != NULL) {
	iconNameList[0] = (char *)iconName;
	if (BrowserTextListToTextProperty(display, iconNameList, 1, style,
		&iconNameProp) == Success) {
	    iconNamePtr = &iconNameProp;
	}
    }
    XSetWMProperties(display, window, windowNamePtr, iconNamePtr, argv, argc,
	    normalHints, wmHints, classHints);
    if (windowNameProp.value != NULL) {
	XFree(windowNameProp.value);
    }
    if (iconNameProp.value != NULL) {
	XFree(iconNameProp.value);
    }
}
