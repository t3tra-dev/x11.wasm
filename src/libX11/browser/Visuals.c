#include "XlibInt.h"

Visual *
BrowserFindVisual(Screen *screen, VisualID id, int *depthReturn)
{
    for (int i = 0; i < screen->ndepths; i++) {
        Depth *depth = &screen->depths[i];
        for (int j = 0; j < depth->nvisuals; j++) {
            if (depth->visuals[j].visualid == id) {
                if (depthReturn) *depthReturn = depth->depth;
                return &depth->visuals[j];
            }
        }
    }
    return NULL;
}

void
BrowserFillVisualInfo(
    XVisualInfo *infoPtr,
    Visual *visualPtr,
    int screen,
    int depth)
{
    memset(infoPtr, 0, sizeof(*infoPtr));
    infoPtr->visual = visualPtr;
    infoPtr->visualid = (visualPtr != NULL) ? visualPtr->visualid : 0;
    infoPtr->screen = screen;
    infoPtr->depth = depth;
    if (visualPtr != NULL) {
	infoPtr->c_class = visualPtr->c_class;
	infoPtr->red_mask = visualPtr->red_mask;
	infoPtr->green_mask = visualPtr->green_mask;
	infoPtr->blue_mask = visualPtr->blue_mask;
	infoPtr->colormap_size = visualPtr->map_entries;
	infoPtr->bits_per_rgb = visualPtr->bits_per_rgb;
    }
}

int
BrowserVisualInfoMatches(
    const XVisualInfo *infoPtr,
    long mask,
    const XVisualInfo *templatePtr)
{
    if (mask == VisualNoMask) {
	return 1;
    }
    if (templatePtr == NULL) {
	return 0;
    }
    if (((mask & VisualIDMask) && (templatePtr->visualid != infoPtr->visualid))
	    || ((mask & VisualScreenMask)
	    && (templatePtr->screen != infoPtr->screen))
	    || ((mask & VisualDepthMask)
	    && (templatePtr->depth != infoPtr->depth))
	    || ((mask & VisualClassMask)
	    && (templatePtr->c_class != infoPtr->c_class))
	    || ((mask & VisualRedMaskMask)
	    && (templatePtr->red_mask != infoPtr->red_mask))
	    || ((mask & VisualGreenMaskMask)
	    && (templatePtr->green_mask != infoPtr->green_mask))
	    || ((mask & VisualBlueMaskMask)
	    && (templatePtr->blue_mask != infoPtr->blue_mask))
	    || ((mask & VisualColormapSizeMask)
	    && (templatePtr->colormap_size != infoPtr->colormap_size))
	    || ((mask & VisualBitsPerRGBMask)
	    && (templatePtr->bits_per_rgb != infoPtr->bits_per_rgb))) {
	return 0;
    }
    return 1;
}

int
BrowserCollectVisualInfos(
    Display *display,
    long mask,
    const XVisualInfo *templatePtr,
    XVisualInfo *infoList)
{
    XVisualInfo info;
    int count = 0;
    int screenCount = ScreenCount(display);
    int screenIndex;
    int depthIndex;
    int visualIndex;

    for (screenIndex = 0; screenIndex < screenCount; screenIndex++) {
	Screen *screenPtr = ScreenOfDisplay(display, screenIndex);

	if ((screenPtr == NULL) || (screenPtr->depths == NULL)) {
	    continue;
	}
	for (depthIndex = 0; depthIndex < screenPtr->ndepths; depthIndex++) {
	    Depth *depthPtr = &screenPtr->depths[depthIndex];

	    if (depthPtr->visuals == NULL) {
		continue;
	    }
	    for (visualIndex = 0; visualIndex < depthPtr->nvisuals;
		    visualIndex++) {
		BrowserFillVisualInfo(&info, &depthPtr->visuals[visualIndex],
			screenIndex, depthPtr->depth);
		if (BrowserVisualInfoMatches(&info, mask, templatePtr)) {
		    if (infoList != NULL) {
			infoList[count] = info;
		    }
		    count++;
		}
	    }
	}
    }
    return count;
}
