#include "browser/CoreFont.h"

char **
XListFonts(
    Display *display,
    _Xconst char *pattern,
    int maxnames,
    int *actualCountReturn)
{
    BrowserFlushPixmapRequests(display);
    char **names;
    const char *familyPattern = NULL;
    size_t familyPatternLength = 0;
    int familyPatternHasWildcards = 0;
    int familyPatternIsWildcard = 1;
    int fullXLFDPattern = 0;
    int fallbackCount = 0;
    int count = 0;
    int i;

    (void)display;
    if (actualCountReturn != NULL) {
	*actualCountReturn = 0;
    }
    if (maxnames <= 0) {
	return NULL;
    }

    if ((pattern == NULL) || (pattern[0] == '\0')) {
	pattern = "*";
    }
    fullXLFDPattern = (pattern[0] == '-');
    if (!fullXLFDPattern) {
	familyPattern = pattern;
	familyPatternLength = strlen(pattern);
	familyPatternHasWildcards = BrowserFontPatternHasWildcards(
		familyPattern, familyPatternLength);
	familyPatternIsWildcard = BrowserFontPatternIsWildcard(
		familyPattern, familyPatternLength);
    }

    int systemFonts = BrowserHasSystemFontPath();
    while (systemFonts && x11wasm_browserFontFallbackFamilies[fallbackCount] != NULL) {
	fallbackCount++;
    }
    names = (char **)ckalloc(sizeof(char *) * (size_t)(maxnames + 1));

    count = BrowserFindBdfFonts(display, pattern, names, maxnames, NULL);
    if (fullXLFDPattern) {
	size_t patternLength = strlen(pattern);

	for (i = 0; (i < fallbackCount) && (count < maxnames); i++) {
	    char *candidate = BrowserFontXLFD(x11wasm_browserFontFallbackFamilies[i], 1);

	    if (BrowserFontPatternMatches(pattern, patternLength, candidate)) {
		names[count++] = candidate;
	    } else {
		ckfree(candidate);
	    }
	}
    } else if (familyPatternIsWildcard) {
	for (i = 0; (i < fallbackCount) && (count < maxnames); i++) {
	    names[count++] = BrowserFontXLFD(
		    x11wasm_browserFontFallbackFamilies[i], 1);
	}
    } else {
	for (i = 0; (i < fallbackCount) && (count < maxnames); i++) {
	    if (BrowserFontPatternMatches(familyPattern, familyPatternLength,
		    x11wasm_browserFontFallbackFamilies[i])) {
		names[count++] = BrowserFontXLFD(
			x11wasm_browserFontFallbackFamilies[i], 1);
	    }
	}
	if (systemFonts && (count == 0) && !familyPatternHasWildcards) {
	    names[count++] = BrowserFontXLFD(pattern, 1);
	}
    }

    names[count] = NULL;
    if (actualCountReturn != NULL) {
	*actualCountReturn = count;
    }
    if (count == 0) {
	ckfree(names);
	return NULL;
    }
    return names;
}

int
XFreeFontNames(
    char **list)
{
    int i;

    if (list != NULL) {
	for (i = 0; list[i] != NULL; i++) {
	    ckfree(list[i]);
	}
	ckfree(list);
    }
    return Success;
}
