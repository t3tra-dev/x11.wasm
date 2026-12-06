#include "XlibInt.h"

XVisualInfo *
XGetVisualInfo(
    Display *display,
    long mask,
    XVisualInfo *templatePtr,
    int *nitemsReturn)
{
    XVisualInfo *infoPtr;
    int count = 0;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    if (nitemsReturn != NULL) {
	*nitemsReturn = 0;
    }

    if ((mask != VisualNoMask) && (templatePtr == NULL)) {
	return NULL;
    }
    count = BrowserCollectVisualInfos(display, mask, templatePtr, NULL);
    if (count == 0) {
	return NULL;
    }
    infoPtr = (XVisualInfo *)ckalloc(sizeof(XVisualInfo) * (size_t)count);
    count = BrowserCollectVisualInfos(display, mask, templatePtr, infoPtr);

    if (nitemsReturn != NULL) {
	*nitemsReturn = count;
    }
    return infoPtr;
}

Status
XMatchVisualInfo(
    Display *display,
    int screen,
    int depth,
    int cClass,
    XVisualInfo *vinfoReturn)
{
    XVisualInfo templateInfo;
    XVisualInfo *infoPtr;
    int count = 0;

    if (vinfoReturn == NULL) {
	return False;
    }
    memset(&templateInfo, 0, sizeof(templateInfo));
    templateInfo.screen = screen;
    templateInfo.depth = depth;
    templateInfo.c_class = cClass;
    infoPtr = XGetVisualInfo(display, VisualScreenMask | VisualDepthMask
	    | VisualClassMask, &templateInfo, &count);
    if ((infoPtr == NULL) || (count <= 0)) {
	return False;
    }
    *vinfoReturn = infoPtr[0];
    XFree(infoPtr);
    return True;
}
