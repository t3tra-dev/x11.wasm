#include "XlibInt.h"

int *
XListDepths(
    Display *display,
    int screenNumber,
    int *countReturn)
{
    Screen *screenPtr;
    int *depthList;
    int count;
    int i;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if ((screenNumber < 0) || (screenNumber >= ScreenCount(display))) {
	return NULL;
    }
    screenPtr = ScreenOfDisplay(display, screenNumber);
    if ((screenPtr == NULL) || (screenPtr->ndepths <= 0)
	    || (screenPtr->depths == NULL)) {
	return NULL;
    }

    count = screenPtr->ndepths;
    depthList = (int *)ckalloc(sizeof(int) * (size_t)count);
    if (depthList == NULL) {
	return NULL;
    }
    for (i = 0; i < count; i++) {
	depthList[i] = screenPtr->depths[i].depth;
    }
    if (countReturn != NULL) {
	*countReturn = count;
    }
    return depthList;
}
