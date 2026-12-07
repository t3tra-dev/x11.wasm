#include "browser/CoreFont.h"

XFontSet
XCreateFontSet(
    Display *display,
    _Xconst char *baseFontNameList,
    char ***missingCharsetListReturn,
    int *missingCharsetCountReturn,
    char **defStringReturn)
{
    XFontSet fontSet;
    char *firstFontName;
    const char *fontCursor;
    const char *localeName;
    int maxWidth = 0;
    int maxAscent = 0;
    int maxDescent = 0;
    int fontCount;
    int i;

    if (display == NULL) {
	return NULL;
    }
    if (missingCharsetListReturn != NULL) {
	*missingCharsetListReturn = NULL;
    }
    if (missingCharsetCountReturn != NULL) {
	*missingCharsetCountReturn = 0;
    }
    if (defStringReturn != NULL) {
	*defStringReturn = (char *)"";
    }
    fontSet = (XFontSet)ckalloc(sizeof(*fontSet));
    memset(fontSet, 0, sizeof(*fontSet));
    fontSet->display = display;
    fontSet->baseFontNameList = BrowserDupString(
	    (baseFontNameList != NULL) ? baseFontNameList : "");
    localeName = setlocale(LC_CTYPE, NULL);
    fontSet->localeName = BrowserDupString(
	    (localeName != NULL) ? localeName : "C");
    firstFontName = BrowserFirstFontName(baseFontNameList);
    fontCount = BrowserFontNameListCount(baseFontNameList);
    if (fontCount <= 0) {
	fontCount = 1;
    }
    fontSet->fontStructList = (XFontStruct **)ckalloc(sizeof(XFontStruct *)
	    * (size_t)(fontCount + 1));
    fontSet->fontNameList = (char **)ckalloc(sizeof(char *)
	    * (size_t)(fontCount + 1));
    memset(fontSet->fontStructList, 0, sizeof(XFontStruct *)
	    * (size_t)(fontCount + 1));
    memset(fontSet->fontNameList, 0, sizeof(char *) * (size_t)(fontCount + 1));
    fontCursor = baseFontNameList;
    for (i = 0; i < fontCount; i++) {
	char *fontName = BrowserNextFontName(&fontCursor);

	if (fontName == NULL) {
	    fontName = BrowserDupString(firstFontName);
	}
	XFontStruct *fontStruct = XLoadQueryFont(display, fontName);
	if (fontStruct != NULL) {
	    int index = fontSet->fontCount++;
	    fontSet->fontStructList[index] = fontStruct;
	    fontSet->fontNameList[index] = BrowserFontXLFD(fontName, 0);
	    if (fontStruct->max_bounds.width > maxWidth) {
		maxWidth = fontStruct->max_bounds.width;
	    }
	    if (fontStruct->ascent > maxAscent) {
		maxAscent = fontStruct->ascent;
	    }
	    if (fontStruct->descent > maxDescent) {
		maxDescent = fontStruct->descent;
	    }
	}
	ckfree(fontName);
    }
    ckfree(firstFontName);
    if (fontSet->fontCount == 0) {
	/* The browser core font backend uses the Latin-1 core charset. */
	const char *missing[] = {"ISO8859-1"};
	if (missingCharsetListReturn != NULL) {
	    *missingCharsetListReturn = BrowserCopyStringList(missing, 1);
	}
	if (missingCharsetCountReturn != NULL) {
	    *missingCharsetCountReturn = 1;
	}
	XFreeFontSet(display, fontSet);
	return NULL;
    }
    fontSet->fontStruct = fontSet->fontStructList[0];
    fontSet->fontName = fontSet->fontNameList[0];
    BrowserSetFontSetExtents(&fontSet->extents, maxWidth, maxAscent,
	    maxDescent);
    return fontSet;
}

void
XFreeFontSet(
    Display *display,
    XFontSet fontSet)
{
    (void)display;
    if (fontSet != NULL) {
	int i;

	for (i = 0; i < fontSet->fontCount; i++) {
	    if ((fontSet->fontStructList != NULL)
		    && (fontSet->fontStructList[i] != NULL)) {
		XFreeFont(display, fontSet->fontStructList[i]);
	    }
	    if ((fontSet->fontNameList != NULL)
		    && (fontSet->fontNameList[i] != NULL)) {
		ckfree(fontSet->fontNameList[i]);
	    }
	}
	if (fontSet->fontStructList != NULL) {
	    ckfree(fontSet->fontStructList);
	}
	if (fontSet->fontNameList != NULL) {
	    ckfree(fontSet->fontNameList);
	}
	if (fontSet->localeName != NULL) {
	    ckfree(fontSet->localeName);
	}
	if (fontSet->baseFontNameList != NULL) {
	    ckfree(fontSet->baseFontNameList);
	}
	ckfree(fontSet);
    }
}

XFontSetExtents *
XExtentsOfFontSet(
    XFontSet fontSet)
{
    return (fontSet != NULL) ? &fontSet->extents : NULL;
}

char *
XBaseFontNameListOfFontSet(
    XFontSet fontSet)
{
    return (fontSet != NULL) ? fontSet->baseFontNameList : NULL;
}

char *
XLocaleOfFontSet(
    XFontSet fontSet)
{
    return (fontSet != NULL) ? fontSet->localeName : NULL;
}

Bool
XContextDependentDrawing(
    XFontSet fontSet)
{
    (void)fontSet;
    return False;
}

Bool
XDirectionalDependentDrawing(
    XFontSet fontSet)
{
    (void)fontSet;
    return False;
}

Bool
XContextualDrawing(
    XFontSet fontSet)
{
    (void)fontSet;
    return False;
}

int
XFontsOfFontSet(
    XFontSet fontSet,
    XFontStruct ***fontStructListReturn,
    char ***fontNameListReturn)
{
    if (fontStructListReturn != NULL) {
	*fontStructListReturn = NULL;
    }
    if (fontNameListReturn != NULL) {
	*fontNameListReturn = NULL;
    }
    if ((fontSet == NULL) || (fontSet->fontCount <= 0)
	    || (fontSet->fontStructList == NULL)
	    || (fontSet->fontNameList == NULL)) {
	return 0;
    }
    if (fontStructListReturn != NULL) {
	*fontStructListReturn = fontSet->fontStructList;
    }
    if (fontNameListReturn != NULL) {
	*fontNameListReturn = fontSet->fontNameList;
    }
    return fontSet->fontCount;
}
