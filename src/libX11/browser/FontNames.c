#include "XlibInt.h"

int
BrowserFontField(
    const char *name,
    int field,
    const char **startPtr,
    size_t *lengthPtr)
{
    const char *start;
    const char *end;
    int current;

    if ((name == NULL) || (name[0] != '-') || (field <= 0)) {
	return 0;
    }
    start = name + 1;
    current = 1;
    while (current < field) {
	start = strchr(start, '-');
	if (start == NULL) {
	    return 0;
	}
	start++;
	current++;
    }
    end = strchr(start, '-');
    if (end == NULL) {
	end = start + strlen(start);
    }
    if (startPtr != NULL) {
	*startPtr = start;
    }
    if (lengthPtr != NULL) {
	*lengthPtr = (size_t)(end - start);
    }
    return 1;
}

int
BrowserFontFieldInt(
    const char *name,
    int field)
{
    const char *start;
    size_t length;
    char buffer[32];
    char *endPtr;
    long value;

    if (!BrowserFontField(name, field, &start, &length)
	    || (length == 0) || (length >= sizeof(buffer))
	    || (start[0] == '*')) {
	return 0;
    }
    memcpy(buffer, start, length);
    buffer[length] = '\0';
    value = strtol(buffer, &endPtr, 10);
    if ((endPtr == buffer) || (*endPtr != '\0') || (value <= 0)
	    || (value > 512)) {
	return 0;
    }
    return (int)value;
}

char *
BrowserFontFamilyFromName(
    const char *name)
{
    const char *start;
    size_t length;
    char *family;
    size_t i;

    if (BrowserFontField(name, 2, &start, &length) && (length > 0)
	    && (start[0] != '*')) {
	family = (char *)ckalloc(length + 1);
	memcpy(family, start, length);
	family[length] = '\0';
    } else if ((name != NULL) && (name[0] != '\0') && (name[0] != '*')
	    && (strchr(name, '-') == NULL)) {
	family = BrowserDupString(name);
    } else {
	family = BrowserDupString("fixed");
    }
    for (i = 0; family[i] != '\0'; i++) {
	if ((family[i] == '*') || (family[i] == '?')
		|| (family[i] == '-') || isspace((unsigned char)family[i])) {
	    family[i] = '_';
	}
    }
    return family;
}

int
BrowserFontPatternMatches(
    const char *pattern,
    size_t patternLength,
    const char *string)
{
    while (patternLength > 0) {
	if (*pattern == '*') {
	    pattern++;
	    patternLength--;
	    if (patternLength == 0) {
		return 1;
	    }
	    while (*string != '\0') {
		if (BrowserFontPatternMatches(pattern, patternLength, string)) {
		    return 1;
		}
		string++;
	    }
	    return BrowserFontPatternMatches(pattern, patternLength, string);
	}
	if ((*string == '\0') || ((*pattern != '?')
		&& (tolower((unsigned char)*pattern)
		!= tolower((unsigned char)*string)))) {
	    return 0;
	}
	pattern++;
	patternLength--;
	string++;
    }
    return *string == '\0';
}

int
BrowserFontPatternIsWildcard(
    const char *pattern,
    size_t patternLength)
{
    size_t i;

    if (patternLength == 0) {
	return 1;
    }
    for (i = 0; i < patternLength; i++) {
	if (pattern[i] != '*') {
	    return 0;
	}
    }
    return 1;
}

int
BrowserFontPatternHasWildcards(
    const char *pattern,
    size_t patternLength)
{
    size_t i;

    for (i = 0; i < patternLength; i++) {
	if ((pattern[i] == '*') || (pattern[i] == '?')) {
	    return 1;
	}
    }
    return 0;
}

const char *const x11wasm_browserFontFallbackFamilies[] = {
    "fixed",
    "Helvetica",
    "Times",
    "Courier",
    "Arial",
    NULL
};

int
BrowserFontPixelSize(
    const char *name)
{
    int pixelSize = BrowserFontFieldInt(name, 7);
    int pointSize;

    if (pixelSize > 0) {
	return pixelSize;
    }
    pointSize = BrowserFontFieldInt(name, 8);
    if (pointSize > 0) {
	return (pointSize + 5) / 10;
    }
    return 14;
}

int
BrowserFontPointSize(
    const char *name,
    int pixelSize)
{
    int pointSize = BrowserFontFieldInt(name, 8);

    if (pointSize > 0) {
	return pointSize;
    }
    if (pixelSize <= 0) {
	pixelSize = 14;
    }
    return (pixelSize * 720 + 48) / 96;
}

char *
BrowserFontXLFD(
    const char *name,
    int scalable)
{
    char *family = BrowserFontFamilyFromName(name);
    int pixelSize = scalable ? 0 : BrowserFontPixelSize(name);
    char buffer[256];

    snprintf(buffer, sizeof(buffer),
	    "-browser-%.80s-medium-r-normal--%d-0-0-0-p-0-iso8859-1",
	    family, pixelSize);
    ckfree(family);
    return BrowserDupString(buffer);
}

int
BrowserFontCharWidth(
    const XFontStruct *fontPtr)
{
    if ((fontPtr != NULL) && (fontPtr->max_bounds.width > 0)) {
	return fontPtr->max_bounds.width;
    }
    return 8;
}

char *
BrowserFirstFontName(
    const char *nameList)
{
    const char *start = nameList;
    const char *end;
    char *name;
    size_t length;

    if (start == NULL) {
	return BrowserDupString("");
    }
    while ((*start != '\0') && (isspace((unsigned char)*start)
	    || (*start == ','))) {
	start++;
    }
    end = start;
    while ((*end != '\0') && (*end != ',')) {
	end++;
    }
    while ((end > start) && isspace((unsigned char)end[-1])) {
	end--;
    }
    length = (size_t)(end - start);
    name = (char *)ckalloc(length + 1);
    memcpy(name, start, length);
    name[length] = '\0';
    return name;
}

int
BrowserFontNameListCount(
    const char *nameList)
{
    const char *cursor = nameList;
    int count = 0;

    if (cursor == NULL) {
	return 0;
    }
    while (*cursor != '\0') {
	while ((*cursor != '\0') && (isspace((unsigned char)*cursor)
		|| (*cursor == ','))) {
	    cursor++;
	}
	if (*cursor == '\0') {
	    break;
	}
	count++;
	while ((*cursor != '\0') && (*cursor != ',')) {
	    cursor++;
	}
    }
    return count;
}

char *
BrowserNextFontName(
    const char **cursorPtr)
{
    const char *start;
    const char *end;
    char *name;
    size_t length;

    if ((cursorPtr == NULL) || (*cursorPtr == NULL)) {
	return NULL;
    }
    start = *cursorPtr;
    while ((*start != '\0') && (isspace((unsigned char)*start)
	    || (*start == ','))) {
	start++;
    }
    if (*start == '\0') {
	*cursorPtr = start;
	return NULL;
    }
    end = start;
    while ((*end != '\0') && (*end != ',')) {
	end++;
    }
    while ((end > start) && isspace((unsigned char)end[-1])) {
	end--;
    }
    length = (size_t)(end - start);
    name = (char *)ckalloc(length + 1);
    memcpy(name, start, length);
    name[length] = '\0';
    *cursorPtr = (*end == ',') ? end + 1 : end;
    return name;
}

void
BrowserFontMetricsForPixelSize(
    int pixelSize,
    int *charWidthPtr,
    int *ascentPtr,
    int *descentPtr)
{
    int charWidth;
    int ascent;
    int descent;

    if (pixelSize <= 0) {
	pixelSize = 14;
    }
    charWidth = (pixelSize * 3 + 2) / 5;
    ascent = (pixelSize * 4 + 2) / 5;
    descent = pixelSize - ascent;
    if (charWidth <= 0) {
	charWidth = 1;
    }
    if (ascent <= 0) {
	ascent = 1;
    }
    if (descent <= 0) {
	descent = 1;
    }
    if (charWidthPtr != NULL) {
	*charWidthPtr = charWidth;
    }
    if (ascentPtr != NULL) {
	*ascentPtr = ascent;
    }
    if (descentPtr != NULL) {
	*descentPtr = descent;
    }
}

void
BrowserFontMetricsFromName(
    const char *name,
    int *pixelSizePtr,
    int *charWidthPtr,
    int *ascentPtr,
    int *descentPtr)
{
    char *fontName = BrowserFontXLFD(name, 0);
    int pixelSize = BrowserFontPixelSize(fontName);

    BrowserFontMetricsForPixelSize(pixelSize, charWidthPtr, ascentPtr,
	    descentPtr);
    if (pixelSizePtr != NULL) {
	*pixelSizePtr = pixelSize;
    }
    ckfree(fontName);
}

int
BrowserFontUnderlinePosition(
    const XFontStruct *fontPtr)
{
    int descent = (fontPtr != NULL) ? fontPtr->descent : 0;
    int position = descent / 2;

    return (position > 0) ? position : 1;
}

int
BrowserFontUnderlineThickness(
    const XFontStruct *fontPtr)
{
    int width = 0;
    int thickness;

    if (fontPtr != NULL) {
	X11WasmResource *resourcePtr = BrowserFindServerResource(fontPtr->fid);

	if ((resourcePtr != NULL)
		&& (resourcePtr->type == X11_WASM_RESOURCE_FONT)
		&& (resourcePtr->fontPixelSize > 0)) {
	    BrowserFontMetricsForPixelSize(resourcePtr->fontPixelSize, &width,
		    NULL, NULL);
	}
    }
    if (width <= 0) {
	width = BrowserFontCharWidth(fontPtr);
    }
    thickness = width / 3;
    return (thickness > 0) ? thickness : 1;
}

void
BrowserSetFontProperty(
    XFontStruct *fontPtr,
    int *indexPtr,
    Atom name,
    unsigned long value)
{
    fontPtr->properties[*indexPtr].name = name;
    fontPtr->properties[*indexPtr].card32 = value;
    (*indexPtr)++;
}

void
BrowserSetFontSetExtents(
    XFontSetExtents *extentsPtr,
    int charWidth,
    int ascent,
    int descent)
{
    unsigned int height = (unsigned int)(ascent + descent);

    memset(extentsPtr, 0, sizeof(*extentsPtr));
    extentsPtr->max_ink_extent.x = 0;
    extentsPtr->max_ink_extent.y = (short)-ascent;
    extentsPtr->max_ink_extent.width = (unsigned short)charWidth;
    extentsPtr->max_ink_extent.height = (unsigned short)height;
    extentsPtr->max_logical_extent.x = 0;
    extentsPtr->max_logical_extent.y = (short)-ascent;
    extentsPtr->max_logical_extent.width = (unsigned short)charWidth;
    extentsPtr->max_logical_extent.height = (unsigned short)height;
}
