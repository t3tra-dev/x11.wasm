#include "XlibInt.h"

unsigned int
BrowserIconPropertyCardinal(
    const unsigned char *data,
    int index)
{
    unsigned int value = 0;

    memcpy(&value, data + ((size_t)index * 4U), sizeof(value));
    return value;
}

int
BrowserIconDimensionMatches(
    unsigned int value,
    int minValue,
    int maxValue,
    int increment)
{
    if ((minValue > 0) && (value < (unsigned int)minValue)) {
	return 0;
    }
    if ((maxValue > 0) && (value > (unsigned int)maxValue)) {
	return 0;
    }
    if ((increment > 1) && (minValue > 0)
	    && (((int)value - minValue) % increment != 0)) {
	return 0;
    }
    return 1;
}

int
BrowserIconMatchesSizeHint(
    unsigned int width,
    unsigned int height,
    const XIconSize *hintPtr,
    unsigned long long *penaltyPtr)
{
    unsigned int targetWidth;
    unsigned int targetHeight;
    unsigned long long widthDelta;
    unsigned long long heightDelta;

    if (hintPtr == NULL) {
	return 0;
    }
    if (!BrowserIconDimensionMatches(width, hintPtr->min_width,
	    hintPtr->max_width, hintPtr->width_inc)
	    || !BrowserIconDimensionMatches(height, hintPtr->min_height,
		    hintPtr->max_height, hintPtr->height_inc)) {
	return 0;
    }

    targetWidth = (hintPtr->max_width > 0)
	    ? (unsigned int)hintPtr->max_width : width;
    targetHeight = (hintPtr->max_height > 0)
	    ? (unsigned int)hintPtr->max_height : height;
    widthDelta = (width > targetWidth)
	    ? (unsigned long long)(width - targetWidth)
	    : (unsigned long long)(targetWidth - width);
    heightDelta = (height > targetHeight)
	    ? (unsigned long long)(height - targetHeight)
	    : (unsigned long long)(targetHeight - height);
    if (penaltyPtr != NULL) {
	*penaltyPtr = widthDelta + heightDelta;
    }
    return 1;
}

int
BrowserIconMatchesAnySizeHint(
    unsigned int width,
    unsigned int height,
    const XIconSize *hints,
    int hintCount,
    unsigned long long *penaltyPtr)
{
    unsigned long long bestPenalty = ULLONG_MAX;
    int i;
    int matched = 0;

    for (i = 0; i < hintCount; i++) {
	unsigned long long penalty = 0;

	if (!BrowserIconMatchesSizeHint(width, height, &hints[i], &penalty)) {
	    continue;
	}
	if (!matched || (penalty < bestPenalty)) {
	    bestPenalty = penalty;
	}
	matched = 1;
    }
    if (matched && (penaltyPtr != NULL)) {
	*penaltyPtr = bestPenalty;
    }
    return matched;
}

void
BrowserSetWindowIconPhoto(
    Window window,
    int imageCount,
    const char *sizes,
    int sizesLength,
    const unsigned char *rgba,
    int rgbaLength,
    int width,
    int height)
{
    Window iconWindow = BrowserWindowMetadataTarget(window);

    (void)X11WasmJsSetWindowIconPhoto(BrowserJsXId(iconWindow), imageCount,
	    (sizes != NULL) ? sizes : "", (sizes != NULL) ? sizesLength : 0,
	    rgba, rgbaLength, width, height);
}

void
BrowserApplyWindowIconProperty(
    Window window,
    Atom property,
    Atom type,
    int format,
    _Xconst unsigned char *data,
    int nelements)
{
    Atom iconAtom = BrowserNetWmIconAtom();
    X11WasmDString sizes;
    int imageCount = 0;
    int index = 0;
    int bestIndex = -1;
    int bestWidth = 0;
    int bestHeight = 0;
    unsigned long long bestArea = 0;
    int bestMatchesIconSize = 0;
    unsigned long long bestSizePenalty = ULLONG_MAX;
    unsigned char *rgba = NULL;
    int rgbaLength = 0;
    XIconSize *iconSizes = NULL;
    int iconSizeCount = 0;

    if ((iconAtom == None) || (property != iconAtom)) {
	return;
    }
    if ((type != XA_CARDINAL) || (format != 32) || (nelements <= 0)
	    || (data == NULL)) {
	BrowserSetWindowIconPhoto(window, 0, "", 0, NULL, 0, 0, 0);
	return;
    }

    X11WasmDStringInit(&sizes);
    (void)XGetIconSizes(X11WasmGetDisplay(NULL),
	    x11wasm_browserDisplay.rootWindow, &iconSizes, &iconSizeCount);
    while (index + 2 <= nelements) {
	unsigned int width = BrowserIconPropertyCardinal(data, index++);
	unsigned int height = BrowserIconPropertyCardinal(data, index++);
	unsigned long long pixelCount = (unsigned long long)width * height;
	unsigned long long sizePenalty = ULLONG_MAX;
	int matchesIconSize;
	char sizeBuffer[64];
	int pixelIndex = index;

	if ((width == 0) || (height == 0)
		|| (pixelCount > (unsigned long long)(nelements - index))) {
	    break;
	}
	if (imageCount > 0) {
	    X11WasmDStringAppend(&sizes, " ", 1);
	}
	snprintf(sizeBuffer, sizeof(sizeBuffer), "%ux%u", width, height);
	X11WasmDStringAppend(&sizes, sizeBuffer, -1);
	matchesIconSize = BrowserIconMatchesAnySizeHint(width, height,
		iconSizes, iconSizeCount, &sizePenalty);
	if ((matchesIconSize && (!bestMatchesIconSize
		|| (sizePenalty < bestSizePenalty)
		|| ((sizePenalty == bestSizePenalty)
			&& (pixelCount > bestArea))))
		|| (!matchesIconSize && !bestMatchesIconSize
			&& (pixelCount > bestArea))) {
	    bestIndex = pixelIndex;
	    bestWidth = (int)width;
	    bestHeight = (int)height;
	    bestArea = pixelCount;
	    bestMatchesIconSize = matchesIconSize;
	    bestSizePenalty = sizePenalty;
	}
	index += (int)pixelCount;
	imageCount++;
    }
    if ((bestIndex >= 0) && (bestArea <= (unsigned long long)INT_MAX / 4ULL)) {
	unsigned long long i;

	rgbaLength = (int)(bestArea * 4ULL);
	rgba = (unsigned char *)ckalloc((unsigned int)rgbaLength);
	for (i = 0; i < bestArea; i++) {
	    unsigned int argb = BrowserIconPropertyCardinal(data,
		    bestIndex + (int)i);
	    unsigned char *pixelPtr = rgba + (i * 4ULL);

	    pixelPtr[0] = (unsigned char)((argb >> 16) & 0xffU);
	    pixelPtr[1] = (unsigned char)((argb >> 8) & 0xffU);
	    pixelPtr[2] = (unsigned char)(argb & 0xffU);
	    pixelPtr[3] = (unsigned char)((argb >> 24) & 0xffU);
	}
    }
    BrowserSetWindowIconPhoto(window, imageCount, X11WasmDStringValue(&sizes),
	    X11WasmDStringLength(&sizes), rgba, rgbaLength, bestWidth, bestHeight);
    if (rgba != NULL) {
	ckfree(rgba);
    }
    if (iconSizes != NULL) {
	XFree(iconSizes);
    }
    X11WasmDStringFree(&sizes);
}
