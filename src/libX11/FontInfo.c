#include "browser/CoreFont.h"

char **
XListFontsWithInfo(
    Display *display,
    _Xconst char *pattern,
    int maxnames,
    int *actualCountReturn,
    XFontStruct **infoReturn)
{
    char **names;
    XFontStruct *fontInfo;
    int count = 0;
    int i;

    if (actualCountReturn != NULL) {
	*actualCountReturn = 0;
    }
    if (infoReturn != NULL) {
	*infoReturn = NULL;
    }

    names = XListFonts(display, pattern, maxnames, &count);
    if (actualCountReturn != NULL) {
	*actualCountReturn = count;
    }
    if ((names == NULL) || (count <= 0) || (infoReturn == NULL)) {
	return names;
    }

    fontInfo = (XFontStruct *)ckalloc(sizeof(XFontStruct) * (size_t)count);
    memset(fontInfo, 0, sizeof(XFontStruct) * (size_t)count);
    for (i = 0; i < count; i++) {
        XFontStruct *metrics = NULL;
        if (!BrowserFindBdfFonts(display, names[i], NULL, 1, &metrics)) {
            char *family = BrowserFontFamilyFromName(names[i]);
            int pixels = BrowserFontPixelSize(names[i]);
            metrics = BrowserAllocFontStruct(display, None, names[i], family,
                    pixels, BrowserFontPointSize(names[i], pixels));
            ckfree(family);
        }
        fontInfo[i] = *metrics;
        ckfree(metrics->per_char);
        fontInfo[i].per_char = NULL;
        ckfree(metrics);
    }
    *infoReturn = fontInfo;
    return names;
}

int
XFreeFontInfo(
    char **names,
    XFontStruct *freeInfo,
    int actualCount)
{
    int i;

    if (names != NULL) {
	XFreeFontNames(names);
    }
    if (freeInfo != NULL) {
	if (actualCount > 0) {
	    for (i = 0; i < actualCount; i++) {
                XExtData *ext = freeInfo[i].ext_data;
                while (ext) {
                    XExtData *next = ext->next;
                    if (ext->free_private) ext->free_private(ext);
                    else ckfree(ext->private_data);
                    ckfree(ext);
                    ext = next;
                }
		if (freeInfo[i].properties != NULL) {
		    ckfree(freeInfo[i].properties);
		}
		if (freeInfo[i].per_char != NULL) {
		    ckfree(freeInfo[i].per_char);
		}
	    }
	}
	ckfree(freeInfo);
    }
    return Success;
}
