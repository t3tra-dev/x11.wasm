#include "XlibInt.h"
#include <X11/Xresource.h>

typedef struct BrowserXrmEntry {
    char *binding;
    XrmBinding *bindings;
    XrmQuark *quarks;
    int quarkCount;
    char *value;
    char *type;
    unsigned int valueSize;
    struct BrowserXrmEntry *nextPtr;
    struct BrowserXrmEntry *nextLeafPtr;
} BrowserXrmEntry;

/* Siblings share a database level. A loose leaf can also match when
 * its parent matches before the end of the search prefix. */
typedef struct BrowserXrmLevel BrowserXrmLevel;
typedef struct BrowserXrmSearchTable {
    BrowserXrmLevel *level;
    unsigned int bindingMask;
} BrowserXrmSearchTable;

struct BrowserXrmLevel {
    BrowserXrmEntry *leaves[2];
    BrowserXrmSearchTable tables[3]; /* tight, loose, or both */
    BrowserXrmLevel *nextPtr;
};

struct _XrmHashBucketRec {
    BrowserXrmEntry *firstEntryPtr;
    BrowserXrmEntry *lastEntryPtr;
    BrowserXrmLevel *levels;
    char *localeName;
};

typedef struct BrowserXrmBindingPart {
    const char *start;
    const char *end;
    char separator;
    XrmQuark quark;
} BrowserXrmBindingPart;

typedef Bool (*BrowserXrmEnumerator)(
    XrmDatabase *database,
    XrmBindingList bindings,
    XrmQuarkList quarks,
    XrmRepresentation *type,
    XrmValue *value,
    XPointer closure);

#define BROWSER_XRM_INCLUDE_DEPTH_LIMIT 32

static const char *
BrowserSkipDefaultSpaces(
    const char *text,
    const char *end)
{
    while ((text < end) && isspace(UCHAR(*text))) {
	text++;
    }
    return text;
}

static const char *
BrowserTrimDefaultSpaces(
    const char *start,
    const char *end)
{
    while ((end > start) && isspace(UCHAR(end[-1]))) {
	end--;
    }
    return end;
}

static char *
BrowserDupRange(
    const char *start,
    const char *end)
{
    size_t length = (size_t)(end - start);
    char *copy = (char *)ckalloc(length + 1U);

    if (length > 0U) {
	memcpy(copy, start, length);
    }
    copy[length] = '\0';
    return copy;
}

static char *
BrowserXrmQuarkListToBindingString(
    XrmBindingList bindings,
    XrmQuarkList quarks)
{
    size_t length = 0U;
    int count = 0;
    int index;
    char *string;
    char *p;

    if ((quarks == NULL) || (quarks[0] == NULLQUARK)) {
	return NULL;
    }
    for (index = 0; quarks[index] != NULLQUARK; index++) {
	const char *component = XrmQuarkToString(quarks[index]);

	if (component == NULL) {
	    return NULL;
	}
	if ((index > 0) || ((bindings != NULL)
		&& (bindings[index] == XrmBindLoosely))) {
	    length++;
	}
	length += strlen(component);
	count++;
    }
    string = (char *)ckalloc(length + 1U);
    p = string;
    for (index = 0; index < count; index++) {
	const char *component = XrmQuarkToString(quarks[index]);
	size_t componentLength = strlen(component);

	if ((index > 0) || ((bindings != NULL)
		&& (bindings[index] == XrmBindLoosely))) {
	    *p++ = ((bindings != NULL)
		    && (bindings[index] == XrmBindLoosely)) ? '*' : '.';
	}
	if (componentLength > 0U) {
	    memcpy(p, component, componentLength);
	    p += componentLength;
	}
    }
    *p = '\0';
    return string;
}

static char *
BrowserXrmReadFileString(
    const char *filename)
{
    FILE *file;
    long size;
    size_t length;
    char *buffer;

    if (filename == NULL) {
	return NULL;
    }
    file = fopen(filename, "rb");
    if (file == NULL) {
	return NULL;
    }
    if ((fseek(file, 0L, SEEK_END) != 0)
	    || ((size = ftell(file)) < 0)
	    || (fseek(file, 0L, SEEK_SET) != 0)) {
	(void)fclose(file);
	return NULL;
    }
    buffer = (char *)ckalloc((size_t)size + 1U);
    length = fread(buffer, 1U, (size_t)size, file);
    if ((ferror(file) != 0) || (length != (size_t)size)) {
	(void)fclose(file);
	ckfree(buffer);
	return NULL;
    }
    if (fclose(file) != 0) {
	ckfree(buffer);
	return NULL;
    }
    buffer[length] = '\0';
    return buffer;
}

static int
BrowserXrmPathIsAbsolute(
    const char *path)
{
    if ((path == NULL) || (path[0] == '\0')) {
	return 0;
    }
    if ((path[0] == '/') || (path[0] == '\\')) {
	return 1;
    }
    return isalpha(UCHAR(path[0])) && (path[1] == ':')
	    && ((path[2] == '/') || (path[2] == '\\'));
}

static char *
BrowserXrmDirectoryName(
    const char *filename)
{
    const char *slash;
    const char *backslash;
    const char *separator;

    if (filename == NULL) {
	return BrowserDupString("");
    }
    slash = strrchr(filename, '/');
    backslash = strrchr(filename, '\\');
    separator = slash;
    if ((backslash != NULL) && ((separator == NULL)
	    || (backslash > separator))) {
	separator = backslash;
    }
    if (separator == NULL) {
	return BrowserDupString("");
    }
    if (separator == filename) {
	return BrowserDupRange(filename, filename + 1);
    }
    return BrowserDupRange(filename, separator);
}

static char *
BrowserXrmJoinPath(
    const char *baseDirectory,
    const char *filename)
{
    size_t baseLength;
    size_t filenameLength;
    int needsSeparator;
    char *path;

    if ((filename == NULL) || (filename[0] == '\0')
	    || BrowserXrmPathIsAbsolute(filename)
	    || (baseDirectory == NULL) || (baseDirectory[0] == '\0')) {
	return BrowserDupString((filename != NULL) ? filename : "");
    }
    baseLength = strlen(baseDirectory);
    filenameLength = strlen(filename);
    needsSeparator = (baseDirectory[baseLength - 1U] != '/')
	    && (baseDirectory[baseLength - 1U] != '\\');
    path = (char *)ckalloc(baseLength + (needsSeparator ? 1U : 0U)
	    + filenameLength + 1U);
    memcpy(path, baseDirectory, baseLength);
    if (needsSeparator) {
	path[baseLength++] = '/';
    }
    memcpy(path + baseLength, filename, filenameLength);
    path[baseLength + filenameLength] = '\0';
    return path;
}

static char *
BrowserXrmDupResourceValue(
    const char *start,
    const char *end)
{
    char *copy = (char *)ckalloc((size_t)(end - start) + 1U);
    char *out = copy;
    const char *p;

    for (p = start; p < end; p++) {
	if (*p != '\\') {
	    *out++ = *p;
	    continue;
	}
	p++;
	if (p >= end) {
	    *out++ = '\\';
	    break;
	}
	if (*p == 'n') {
	    *out++ = '\n';
	} else if (*p == '\\') {
	    *out++ = '\\';
	} else if ((*p == ' ') || (*p == '\t')) {
	    *out++ = *p;
	} else if ((*p >= '0') && (*p <= '7')) {
	    unsigned int value = 0U;

	    if ((p + 2 < end)
		    && (p[1] >= '0') && (p[1] <= '7')
		    && (p[2] >= '0') && (p[2] <= '7')) {
		value = ((unsigned int)(p[0] - '0') * 64U)
			+ ((unsigned int)(p[1] - '0') * 8U)
			+ (unsigned int)(p[2] - '0');
		*out++ = (char)value;
		p += 2;
	    } else {
		*out++ = *p;
	    }
	} else {
	    *out++ = *p;
	}
    }
    *out = '\0';
    return copy;
}

static int
BrowserXrmWriteEscapedValue(
    FILE *file,
    const char *value,
    unsigned int valueSize,
    int stringValue)
{
    unsigned int index;
    unsigned int limit = valueSize;

    if (stringValue && (limit > 0U)) {
	limit--;
    }
    if ((limit > 0U) && ((value[0] == ' ') || (value[0] == '\t'))
	    && (fputc('\\', file) == EOF)) {
	return 0;
    }
    for (index = 0U; index < limit; index++) {
	unsigned char ch = UCHAR(value[index]);

	if (ch == '\n') {
	    if (fputs("\\n", file) == EOF) {
		return 0;
	    }
	} else if (ch == '\\') {
	    if (fputs("\\\\", file) == EOF) {
		return 0;
	    }
	} else if (((ch < ' ') && (ch != '\t'))
		|| ((ch >= 0x7fU) && (ch < 0xa0U))) {
	    if (fprintf(file, "\\%03o", (unsigned int)ch) < 0) {
		return 0;
	    }
	} else if (fputc((int)ch, file) == EOF) {
	    return 0;
	}
    }
    return 1;
}

static int
BrowserXrmWriteFileEntry(
    FILE *file,
    const BrowserXrmEntry *entryPtr)
{
    int stringValue = (entryPtr->type != NULL)
	    && (strcmp(entryPtr->type, "String") == 0);

    if (!stringValue && (fputc('!', file) == EOF)) {
	return 0;
    }
    if (fputs(entryPtr->binding, file) == EOF) {
	return 0;
    }
    if (stringValue) {
	if (fputs(":\t", file) == EOF) {
	    return 0;
	}
    } else if (fprintf(file, "=%s:\t",
	    (entryPtr->type != NULL) ? entryPtr->type : "") < 0) {
	return 0;
    }
    return BrowserXrmWriteEscapedValue(file,
	    (entryPtr->value != NULL) ? entryPtr->value : "",
	    entryPtr->valueSize, stringValue)
	    && (fputc('\n', file) != EOF);
}

static XrmDatabase
BrowserXrmNewDatabase(void)
{
    XrmDatabase database = (XrmDatabase)ckalloc(sizeof(*database));
    const char *localeName = setlocale(LC_CTYPE, NULL);

    database->firstEntryPtr = NULL;
    database->lastEntryPtr = NULL;
    database->levels = NULL;
    database->localeName = BrowserDupString(
	    (localeName != NULL) ? localeName : "C");
    return database;
}

static void
BrowserXrmDestroyLevels(XrmDatabase database)
{
    BrowserXrmLevel *level = database->levels;

    while (level != NULL) {
	BrowserXrmLevel *next = level->nextPtr;
	ckfree(level);
	level = next;
    }
}

static char *
BrowserDupValue(
    const XrmValue *valuePtr,
    unsigned int *sizePtr)
{
    unsigned int size = 0U;
    char *copy;

    if (valuePtr != NULL) {
	size = valuePtr->size;
    }
    copy = (char *)ckalloc((size_t)size + 1U);
    if ((size > 0U) && (valuePtr != NULL) && (valuePtr->addr != NULL)) {
	memcpy(copy, valuePtr->addr, (size_t)size);
    } else if (size > 0U) {
	memset(copy, 0, (size_t)size);
    }
    copy[size] = '\0';
    if (sizePtr != NULL) {
	*sizePtr = size;
    }
    return copy;
}

static int
BrowserXrmComponentCount(
    const char *text)
{
    int count = 0;
    int emitted = 0;
    int endedWithSeparator = 0;
    const char *p;
    const char *segmentStart;

    if (text == NULL) {
	return 0;
    }
    segmentStart = text;
    for (p = text; *p != '\0'; p++) {
	if ((*p == '.') || (*p == '*')) {
	    if (p > segmentStart) {
		count++;
		emitted = 1;
	    }
	    segmentStart = p + 1;
	    endedWithSeparator = 1;
	} else {
	    endedWithSeparator = 0;
	}
    }
    if (p > segmentStart) {
	count++;
    } else if (!emitted || endedWithSeparator) {
	count++;
    }
    return count;
}

static int
BrowserXrmBindingPartCount(
    const char *binding)
{
    int count = 0;
    int emitted = 0;
    int endedWithSeparator = 0;
    const char *p;
    const char *segmentStart;

    if (binding == NULL) {
	return 0;
    }
    segmentStart = binding;
    for (p = binding; *p != '\0'; p++) {
	if ((*p == '.') || (*p == '*')) {
	    if (p > segmentStart) {
		count++;
		emitted = 1;
	    }
	    segmentStart = p + 1;
	    endedWithSeparator = 1;
	} else {
	    endedWithSeparator = 0;
	}
    }
    if (p > segmentStart) {
	count++;
    } else if (!emitted || endedWithSeparator) {
	count++;
    }
    return count;
}

static int
BrowserXrmRangeEquals(
    const char *firstStart,
    const char *firstEnd,
    const char *secondStart,
    const char *secondEnd)
{
    size_t firstLength = (size_t)(firstEnd - firstStart);
    size_t secondLength = (size_t)(secondEnd - secondStart);

    return (firstLength == secondLength)
	    && (strncmp(firstStart, secondStart, firstLength) == 0);
}

static int
BrowserXrmQuarkListLength(
    XrmQuarkList quarks)
{
    int count = 0;

    if (quarks == NULL) {
	return 0;
    }
    while (quarks[count] != NULLQUARK) {
	count++;
    }
    return count;
}

static void
BrowserXrmCopyQuarkList(
    XrmBindingList sourceBindings,
    XrmQuarkList sourceQuarks,
    XrmBinding **bindingsPtr,
    XrmQuark **quarksPtr,
    int *countPtr)
{
    int count = BrowserXrmQuarkListLength(sourceQuarks);
    XrmBinding *bindings = NULL;
    XrmQuark *quarks = NULL;
    int index;

    if (bindingsPtr != NULL) {
	*bindingsPtr = NULL;
    }
    if (quarksPtr != NULL) {
	*quarksPtr = NULL;
    }
    if (countPtr != NULL) {
	*countPtr = 0;
    }
    if (count <= 0) {
	return;
    }
    bindings = (XrmBinding *)ckalloc(sizeof(*bindings) * (size_t)count);
    quarks = (XrmQuark *)ckalloc(sizeof(*quarks) * (size_t)(count + 1));
    for (index = 0; index < count; index++) {
	bindings[index] = ((sourceBindings != NULL)
		&& (sourceBindings[index] == XrmBindLoosely))
		? XrmBindLoosely : XrmBindTightly;
	quarks[index] = sourceQuarks[index];
    }
    quarks[count] = NULLQUARK;
    if (bindingsPtr != NULL) {
	*bindingsPtr = bindings;
    } else {
	ckfree(bindings);
    }
    if (quarksPtr != NULL) {
	*quarksPtr = quarks;
    } else {
	ckfree(quarks);
    }
    if (countPtr != NULL) {
	*countPtr = count;
    }
}

static void
BrowserXrmBindingToQuarkList(
    const char *binding,
    XrmBinding **bindingsPtr,
    XrmQuark **quarksPtr,
    int *countPtr)
{
    int count = BrowserXrmBindingPartCount(binding);
    XrmBinding *bindings = NULL;
    XrmQuark *quarks = NULL;

    if (bindingsPtr != NULL) {
	*bindingsPtr = NULL;
    }
    if (quarksPtr != NULL) {
	*quarksPtr = NULL;
    }
    if (countPtr != NULL) {
	*countPtr = 0;
    }
    if (count <= 0) {
	return;
    }
    bindings = (XrmBinding *)ckalloc(sizeof(*bindings) * (size_t)count);
    quarks = (XrmQuark *)ckalloc(sizeof(*quarks) * (size_t)(count + 1));
    XrmStringToBindingQuarkList(binding, bindings, quarks);
    if (bindingsPtr != NULL) {
	*bindingsPtr = bindings;
    } else {
	ckfree(bindings);
    }
    if (quarksPtr != NULL) {
	*quarksPtr = quarks;
    } else {
	ckfree(quarks);
    }
    if (countPtr != NULL) {
	*countPtr = count;
    }
}

static void
BrowserXrmStringToQuarkArray(
    const char *string,
    XrmQuark **quarksPtr,
    int *countPtr)
{
    int count = BrowserXrmComponentCount(string);
    XrmQuark *quarks = NULL;

    if (quarksPtr != NULL) {
	*quarksPtr = NULL;
    }
    if (countPtr != NULL) {
	*countPtr = 0;
    }
    if (count <= 0) {
	return;
    }
    quarks = (XrmQuark *)ckalloc(sizeof(*quarks) * (size_t)(count + 1));
    XrmStringToQuarkList(string, quarks);
    if (quarksPtr != NULL) {
	*quarksPtr = quarks;
    } else {
	ckfree(quarks);
    }
    if (countPtr != NULL) {
	*countPtr = count;
    }
}

static BrowserXrmBindingPart *
BrowserXrmEntryParts(
    const BrowserXrmEntry *entryPtr,
    int *countPtr,
    int *dotCountPtr,
    int *starCountPtr)
{
    BrowserXrmBindingPart *parts;
    int index;

    if (countPtr != NULL) {
	*countPtr = 0;
    }
    if (dotCountPtr != NULL) {
	*dotCountPtr = 0;
    }
    if (starCountPtr != NULL) {
	*starCountPtr = 0;
    }
    if ((entryPtr == NULL) || (entryPtr->quarks == NULL)
	    || (entryPtr->quarkCount <= 0)) {
	return NULL;
    }
    parts = (BrowserXrmBindingPart *)ckalloc(sizeof(*parts)
	    * (size_t)entryPtr->quarkCount);
    for (index = 0; index < entryPtr->quarkCount; index++) {
	const char *string = XrmQuarkToString(entryPtr->quarks[index]);

	if (string == NULL) {
	    string = "";
	}
	parts[index].start = string;
	parts[index].end = string + strlen(string);
	parts[index].separator = ((entryPtr->bindings != NULL)
		&& (entryPtr->bindings[index] == XrmBindLoosely)) ? '*' : '\0';
	parts[index].quark = entryPtr->quarks[index];
	if (index > 0 && parts[index].separator != '*') {
	    parts[index].separator = '.';
	}
	if (parts[index].separator == '*') {
	    if (starCountPtr != NULL) {
		(*starCountPtr)++;
	    }
	} else if (index > 0) {
	    if (dotCountPtr != NULL) {
		(*dotCountPtr)++;
	    }
	}
    }
    if (countPtr != NULL) {
	*countPtr = entryPtr->quarkCount;
    }
    return parts;
}

static int
BrowserXrmPartIsQuestion(
    const BrowserXrmBindingPart *partPtr)
{
    return (partPtr != NULL) && ((partPtr->end - partPtr->start) == 1)
	    && (*partPtr->start == '?');
}

static int
BrowserXrmPartMatchesQuark(
    const BrowserXrmBindingPart *partPtr,
    XrmQuark quark)
{
    const char *string;

    if ((partPtr == NULL) || (quark == NULLQUARK)) {
	return 0;
    }
    if (partPtr->quark != NULLQUARK) {
	return partPtr->quark == quark;
    }
    string = XrmQuarkToString(quark);
    return (string != NULL)
	    && BrowserXrmRangeEquals(partPtr->start, partPtr->end,
		    string, string + strlen(string));
}

static int
BrowserXrmPartMatchesQuarkPair(
    const BrowserXrmBindingPart *partPtr,
    XrmNameList names,
    int nameCount,
    XrmClassList classes,
    int classCount,
    int index,
    int allowQuestionWildcard)
{
    return ((index < nameCount)
		    && BrowserXrmPartMatchesQuark(partPtr, names[index]))
	    || ((index < classCount)
		    && BrowserXrmPartMatchesQuark(partPtr, classes[index]))
	    || (allowQuestionWildcard && BrowserXrmPartIsQuestion(partPtr));
}

static int
BrowserXrmEnumerationTailMatches(
    int remainingParts,
    int mode)
{
    if (mode == XrmEnumOneLevel) {
	return remainingParts == 1;
    }
    return remainingParts >= 1;
}

static int
BrowserXrmEntryMatchesEnumerationPrefixAt(
    const BrowserXrmBindingPart *parts,
    int partCount,
    int partIndex,
    XrmNameList names,
    int nameCount,
    XrmClassList classes,
    int classCount,
    int prefixIndex,
    int prefixCount,
    int mode)
{
    if (prefixIndex >= prefixCount) {
	return BrowserXrmEnumerationTailMatches(partCount - partIndex, mode);
    }
    if (partIndex >= partCount) {
	return 0;
    }
    if (BrowserXrmPartMatchesQuarkPair(&parts[partIndex], names,
	    nameCount, classes, classCount, prefixIndex,
	    (partIndex + 1) < partCount)
	    && BrowserXrmEntryMatchesEnumerationPrefixAt(parts, partCount,
		    partIndex + 1, names, nameCount, classes, classCount,
		    prefixIndex + 1, prefixCount, mode)) {
	return 1;
    }
    if ((parts[partIndex].separator == '*')
	    && BrowserXrmEntryMatchesEnumerationPrefixAt(parts, partCount,
		    partIndex, names, nameCount, classes, classCount,
		    prefixIndex + 1, prefixCount, mode)) {
	return 1;
    }
    return 0;
}

static int
BrowserXrmEntryMatchesEnumerationPrefix(
    const BrowserXrmBindingPart *parts,
    int partCount,
    XrmNameList names,
    int nameCount,
    XrmClassList classes,
    int classCount,
    int mode)
{
    int prefixCount = (nameCount > classCount) ? nameCount : classCount;

    if (prefixCount == 0) {
	return BrowserXrmEnumerationTailMatches(partCount, mode);
    }
    return BrowserXrmEntryMatchesEnumerationPrefixAt(parts, partCount, 0,
	    names, nameCount, classes, classCount, 0, prefixCount, mode);
}

static Bool
BrowserXrmEnumerateEntry(
    XrmDatabase database,
    BrowserXrmEntry *entryPtr,
    const BrowserXrmBindingPart *parts,
    int partCount,
    BrowserXrmEnumerator proc,
    XPointer closure)
{
    XrmBinding *bindings;
    XrmQuark *quarks;
    XrmRepresentation type;
    XrmValue value;
    Bool result;
    int index;

    if ((parts == NULL) || (partCount <= 0)) {
	return False;
    }
    bindings = (XrmBinding *)ckalloc(sizeof(*bindings)
	    * (size_t)(partCount + 1));
    quarks = (XrmQuark *)ckalloc(sizeof(*quarks)
	    * (size_t)(partCount + 1));
    for (index = 0; index < partCount; index++) {
	char *part = BrowserDupRange(parts[index].start, parts[index].end);

	bindings[index] = (parts[index].separator == '*')
		? XrmBindLoosely : XrmBindTightly;
	quarks[index] = XrmStringToQuark(part);
	ckfree(part);
    }
    bindings[partCount] = XrmBindTightly;
    quarks[partCount] = NULLQUARK;
    type = (entryPtr->type != NULL)
	    ? XrmStringToRepresentation(entryPtr->type) : NULLQUARK;
    value.size = entryPtr->valueSize;
    value.addr = entryPtr->value;
    result = proc(&database, bindings, quarks, &type, &value, closure);
    ckfree(quarks);
    ckfree(bindings);
    return result;
}

static int
BrowserXrmPartMatchQuarkType(
    const BrowserXrmBindingPart *partPtr,
    XrmNameList names,
    int nameCount,
    XrmClassList classes,
    int classCount,
    int componentIndex,
    int allowQuestionWildcard)
{
    if ((partPtr == NULL) || (componentIndex < 0)
	    || (componentIndex >= nameCount)) {
	return 0;
    }
    if (BrowserXrmPartMatchesQuark(partPtr, names[componentIndex])) {
	return 3;
    }
    if ((componentIndex < classCount) && BrowserXrmPartMatchesQuark(partPtr,
	    classes[componentIndex])) {
	return 2;
    }
    if (allowQuestionWildcard && BrowserXrmPartIsQuestion(partPtr)) {
	return 1;
    }
    return 0;
}

static unsigned char
BrowserXrmLevelScore(
    const BrowserXrmBindingPart *partPtr,
    int matchType)
{
    int bindingScore;

    if (matchType <= 0) {
	return 0U;
    }
    bindingScore = ((partPtr != NULL) && (partPtr->separator == '*')) ? 0 : 1;
    return (unsigned char)((matchType * 2) + bindingScore);
}

static int
BrowserXrmMatchVectorCompare(
    const unsigned char *firstLevels,
    const unsigned char *secondLevels,
    int levelCount)
{
    int index;

    for (index = 0; index < levelCount; index++) {
	if (firstLevels[index] > secondLevels[index]) {
	    return 1;
	}
	if (firstLevels[index] < secondLevels[index]) {
	    return -1;
	}
    }
    return 0;
}

static void
BrowserXrmSaveBestMatch(
    const unsigned char *candidateLevels,
    unsigned char *bestLevels,
    int levelCount,
    int *hasBestPtr)
{
    if ((*hasBestPtr == 0)
	    || (BrowserXrmMatchVectorCompare(candidateLevels, bestLevels,
		    levelCount) > 0)) {
	memcpy(bestLevels, candidateLevels, (size_t)levelCount);
	*hasBestPtr = 1;
    }
}

static void
BrowserXrmBindingBestMatchAt(
    const BrowserXrmBindingPart *parts,
    int partCount,
    int partIndex,
    XrmNameList names,
    int nameCount,
    XrmClassList classes,
    int classCount,
    int componentIndex,
    unsigned char *candidateLevels,
    unsigned char *bestLevels,
    int *hasBestPtr)
{
    if (partIndex >= partCount) {
	if (componentIndex == nameCount) {
	    BrowserXrmSaveBestMatch(candidateLevels, bestLevels, nameCount,
		    hasBestPtr);
	}
	return;
    }
    if (parts[partIndex].separator == '*') {
	int index;

	for (index = componentIndex; index < nameCount; index++) {
	    int matchType = BrowserXrmPartMatchQuarkType(&parts[partIndex],
		    names, nameCount, classes, classCount, index,
		    (partIndex + 1) < partCount);

	    if (matchType > 0) {
		unsigned char oldScore = candidateLevels[index];

		candidateLevels[index] = BrowserXrmLevelScore(
			&parts[partIndex], matchType);
		BrowserXrmBindingBestMatchAt(parts, partCount, partIndex + 1,
			names, nameCount, classes, classCount, index + 1,
			candidateLevels, bestLevels, hasBestPtr);
		candidateLevels[index] = oldScore;
	    }
	}
	return;
    }
    if (componentIndex < nameCount) {
	int matchType = BrowserXrmPartMatchQuarkType(&parts[partIndex], names,
		nameCount, classes, classCount, componentIndex,
		(partIndex + 1) < partCount);

	if (matchType > 0) {
	    unsigned char oldScore = candidateLevels[componentIndex];

	    candidateLevels[componentIndex] = BrowserXrmLevelScore(
		    &parts[partIndex], matchType);
	    BrowserXrmBindingBestMatchAt(parts, partCount, partIndex + 1,
		    names, nameCount, classes, classCount,
		    componentIndex + 1, candidateLevels, bestLevels,
		    hasBestPtr);
	    candidateLevels[componentIndex] = oldScore;
	}
    }
}

static int
BrowserXrmEntryMatch(
    BrowserXrmEntry *entryPtr,
    XrmNameList names,
    int nameCount,
    XrmClassList classes,
    int classCount,
    unsigned char *bestLevels)
{
    BrowserXrmBindingPart *parts;
    unsigned char *candidateLevels;
    int partCount = 0;
    int hasBest = 0;

    if ((entryPtr == NULL) || (nameCount <= 0) || (bestLevels == NULL)) {
	return 0;
    }
    parts = BrowserXrmEntryParts(entryPtr, &partCount, NULL, NULL);
    if (parts == NULL) {
	return 0;
    }
    candidateLevels = (unsigned char *)ckalloc((size_t)nameCount);
    memset(candidateLevels, 0, (size_t)nameCount);
    memset(bestLevels, 0, (size_t)nameCount);
    BrowserXrmBindingBestMatchAt(parts, partCount, 0, names, nameCount,
	    classes, classCount, 0, candidateLevels, bestLevels, &hasBest);
    ckfree(candidateLevels);
    ckfree(parts);
    return hasBest;
}

static void
BrowserXrmFreeEntryFields(
    BrowserXrmEntry *entryPtr)
{
    if (entryPtr->binding != NULL) {
	ckfree(entryPtr->binding);
    }
    if (entryPtr->bindings != NULL) {
	ckfree(entryPtr->bindings);
    }
    if (entryPtr->quarks != NULL) {
	ckfree(entryPtr->quarks);
    }
    if (entryPtr->value != NULL) {
	ckfree(entryPtr->value);
    }
    if (entryPtr->type != NULL) {
	ckfree(entryPtr->type);
    }
}

static void
BrowserXrmDestroyEntry(
    BrowserXrmEntry *entryPtr)
{
    if (entryPtr == NULL) {
	return;
    }
    BrowserXrmFreeEntryFields(entryPtr);
    ckfree(entryPtr);
}

static BrowserXrmEntry *
BrowserXrmFindExactQuarkEntry(
    XrmDatabase database,
    XrmBindingList bindings,
    XrmQuarkList quarks)
{
    BrowserXrmEntry *entryPtr;
    int quarkCount = BrowserXrmQuarkListLength(quarks);

    if ((database == NULL) || (quarkCount <= 0)) {
	return NULL;
    }
    for (entryPtr = database->firstEntryPtr; entryPtr != NULL;
	    entryPtr = entryPtr->nextPtr) {
	int index;

	if (entryPtr->quarkCount != quarkCount) {
	    continue;
	}
	for (index = 0; index < quarkCount; index++) {
	    XrmBinding binding = ((bindings != NULL)
		    && (bindings[index] == XrmBindLoosely))
		    ? XrmBindLoosely : XrmBindTightly;

	    if ((entryPtr->quarks[index] != quarks[index])
		    || (entryPtr->bindings[index] != binding)) {
		break;
	    }
	}
	if (index == quarkCount) {
	    return entryPtr;
	}
    }
    return NULL;
}

static void
BrowserXrmNormalizeBinding(
    char *binding)
{
    char *readPtr;
    char *writePtr;

    if (binding == NULL) {
	return;
    }
    readPtr = binding;
    writePtr = binding;
    while (*readPtr != '\0') {
	if ((*readPtr == '.') || (*readPtr == '*')) {
	    int hasStar = 0;

	    do {
		if (*readPtr == '*') {
		    hasStar = 1;
		}
		readPtr++;
	    } while ((*readPtr == '.') || (*readPtr == '*'));
	    *writePtr++ = hasStar ? '*' : '.';
	    continue;
	}
	*writePtr++ = *readPtr++;
    }
    *writePtr = '\0';
}

static void
BrowserXrmAppendEntryObject(
    XrmDatabase database,
    BrowserXrmEntry *entryPtr)
{
    BrowserXrmLevel *level;
    int prefixCount = entryPtr->quarkCount - 1;
    int binding;

    if (prefixCount >= 0) {
	binding = entryPtr->bindings[prefixCount];
	for (level = database->levels; level != NULL; level = level->nextPtr) {
	    const BrowserXrmEntry *sibling = level->leaves[0] != NULL
		    ? level->leaves[0] : level->leaves[1];
	    if (sibling->quarkCount == entryPtr->quarkCount
		    && memcmp(sibling->quarks, entryPtr->quarks,
			    prefixCount * sizeof(*entryPtr->quarks)) == 0
		    && memcmp(sibling->bindings, entryPtr->bindings,
			    prefixCount * sizeof(*entryPtr->bindings)) == 0) {
		break;
	    }
	}
	if (level == NULL) {
	    unsigned int mask;
	    level = (BrowserXrmLevel *)ckalloc(sizeof(*level));
	    memset(level, 0, sizeof(*level));
	    for (mask = 1; mask <= 3; mask++) {
		level->tables[mask - 1].level = level;
		level->tables[mask - 1].bindingMask = mask;
	    }
	    level->nextPtr = database->levels;
	    database->levels = level;
	}
	entryPtr->nextLeafPtr = level->leaves[binding];
	level->leaves[binding] = entryPtr;
    }
    entryPtr->nextPtr = NULL;
    if (database->lastEntryPtr != NULL) {
	database->lastEntryPtr->nextPtr = entryPtr;
    } else {
	database->firstEntryPtr = entryPtr;
    }
    database->lastEntryPtr = entryPtr;
}

static void
BrowserXrmStoreEntry(
    XrmDatabase database,
    char *binding,
    XrmBinding *bindings,
    XrmQuark *quarks,
    int quarkCount,
    char *type,
    char *value,
    unsigned int valueSize)
{
    BrowserXrmEntry *entryPtr;
    int hasExplicitQuarks = (quarks != NULL) && (quarkCount > 0);

    if (!hasExplicitQuarks) {
	BrowserXrmNormalizeBinding(binding);
	BrowserXrmBindingToQuarkList(binding, &bindings, &quarks, &quarkCount);
    }
    entryPtr = BrowserXrmFindExactQuarkEntry(database, bindings, quarks);
    if (entryPtr != NULL) {
	ckfree(entryPtr->binding);
	if (entryPtr->bindings != NULL) {
	    ckfree(entryPtr->bindings);
	}
	if (entryPtr->quarks != NULL) {
	    ckfree(entryPtr->quarks);
	}
	if (entryPtr->type != NULL) {
	    ckfree(entryPtr->type);
	}
	if (entryPtr->value != NULL) {
	    ckfree(entryPtr->value);
	}
	entryPtr->binding = binding;
	entryPtr->bindings = bindings;
	entryPtr->quarks = quarks;
	entryPtr->quarkCount = quarkCount;
	entryPtr->type = type;
	entryPtr->value = value;
	entryPtr->valueSize = valueSize;
	return;
    }
    entryPtr = (BrowserXrmEntry *)ckalloc(sizeof(*entryPtr));
    entryPtr->binding = binding;
    entryPtr->bindings = bindings;
    entryPtr->quarks = quarks;
    entryPtr->quarkCount = quarkCount;
    entryPtr->value = value;
    entryPtr->type = type;
    entryPtr->valueSize = valueSize;
    BrowserXrmAppendEntryObject(database, entryPtr);
}

static void
BrowserXrmStoreStringEntry(
    XrmDatabase database,
    char *binding,
    char *value)
{
    BrowserXrmStoreEntry(database, binding, NULL, NULL, 0,
	    BrowserDupString("String"), value, (unsigned int)strlen(value) + 1U);
}

static int
BrowserXrmParseLineIntoDatabase(
    XrmDatabase database,
    const char *lineStart,
    const char *lineEnd)
{
    const char *colon;
    const char *bindingStart;
    const char *bindingEnd;
    const char *valueStart;
    const char *valueEnd;

    bindingStart = BrowserSkipDefaultSpaces(lineStart, lineEnd);
    if ((bindingStart == lineEnd) || (*bindingStart == '!')
	    || (*bindingStart == '#')) {
	return 0;
    }
    colon = memchr(bindingStart, ':', (size_t)(lineEnd - bindingStart));
    if (colon == NULL) {
	return 0;
    }
    bindingEnd = BrowserTrimDefaultSpaces(bindingStart, colon);
    if (bindingEnd == bindingStart) {
	return 0;
    }
    valueStart = BrowserSkipDefaultSpaces(colon + 1, lineEnd);
    valueEnd = lineEnd;
    BrowserXrmStoreStringEntry(database,
	    BrowserDupRange(bindingStart, bindingEnd),
	    BrowserXrmDupResourceValue(valueStart, valueEnd));
    return 1;
}

static void
BrowserXrmParseStringIntoDatabase(
    XrmDatabase database,
    const char *data,
    const char *baseDirectory,
    int includeDepth);

static int
BrowserXrmParseFileIntoDatabase(
    XrmDatabase database,
    const char *filename,
    int includeDepth)
{
    char *data;
    char *baseDirectory;

    data = BrowserXrmReadFileString(filename);
    if (data == NULL) {
	return 0;
    }
    baseDirectory = BrowserXrmDirectoryName(filename);
    BrowserXrmParseStringIntoDatabase(database, data, baseDirectory,
	    includeDepth);
    ckfree(baseDirectory);
    ckfree(data);
    return 1;
}

static char *
BrowserXrmDupIncludeFilename(
    const char *lineStart,
    const char *lineEnd)
{
    static const char includeKeyword[] = "include";
    const char *cursor = BrowserSkipDefaultSpaces(lineStart, lineEnd);
    const char *filenameStart;
    const char *filenameEnd;

    if ((cursor == lineEnd) || (*cursor != '#')) {
	return NULL;
    }
    cursor++;
    if ((cursor == lineEnd) || !isspace(UCHAR(*cursor))) {
	return NULL;
    }
    cursor = BrowserSkipDefaultSpaces(cursor, lineEnd);
    if ((size_t)(lineEnd - cursor) < sizeof(includeKeyword) - 1U
	    || memcmp(cursor, includeKeyword,
		    sizeof(includeKeyword) - 1U) != 0) {
	return NULL;
    }
    cursor += sizeof(includeKeyword) - 1U;
    if ((cursor == lineEnd) || !isspace(UCHAR(*cursor))) {
	return NULL;
    }
    filenameStart = BrowserSkipDefaultSpaces(cursor, lineEnd);
    filenameEnd = BrowserTrimDefaultSpaces(filenameStart, lineEnd);
    if (filenameStart == filenameEnd) {
	return NULL;
    }
    return BrowserDupRange(filenameStart, filenameEnd);
}

static int
BrowserXrmParseIncludeLine(
    XrmDatabase database,
    const char *lineStart,
    const char *lineEnd,
    const char *baseDirectory,
    int includeDepth)
{
    char *filename = BrowserXrmDupIncludeFilename(lineStart, lineEnd);
    char *path;

    if (filename == NULL) {
	return 0;
    }
    if (includeDepth < BROWSER_XRM_INCLUDE_DEPTH_LIMIT) {
	path = BrowserXrmJoinPath(baseDirectory, filename);
	(void)BrowserXrmParseFileIntoDatabase(database, path,
		includeDepth + 1);
	ckfree(path);
    }
    ckfree(filename);
    return 1;
}

static void
BrowserXrmParseStringIntoDatabase(
    XrmDatabase database,
    const char *data,
    const char *baseDirectory,
    int includeDepth)
{
    size_t dataLength;
    char *logicalLine;
    char *logicalEnd;
    const char *cursor;

    if ((database == NULL) || (data == NULL)) {
	return;
    }
    dataLength = strlen(data);
    logicalLine = (char *)ckalloc(dataLength + 1U);
    logicalEnd = logicalLine;
    for (cursor = data; ; cursor++) {
	char ch = *cursor;

	if ((ch == '\n') || (ch == '\0')) {
	    char *lineEnd = logicalEnd;

	    if ((lineEnd > logicalLine) && (lineEnd[-1] == '\r')) {
		lineEnd--;
	    }
	    if ((ch == '\n') && (lineEnd > logicalLine)
		    && (lineEnd[-1] == '\\')) {
		logicalEnd = lineEnd - 1;
		continue;
	    }
	    if (!BrowserXrmParseIncludeLine(database, logicalLine, lineEnd,
		    baseDirectory, includeDepth)) {
		(void)BrowserXrmParseLineIntoDatabase(database, logicalLine,
			lineEnd);
	    }
	    logicalEnd = logicalLine;
	    if (ch == '\0') {
		break;
	    }
	    continue;
	}
	*logicalEnd++ = ch;
    }
    ckfree(logicalLine);
}

void
XrmInitialize(void)
{
}

XrmDatabase
XrmGetDatabase(
    Display *display)
{
    if (display == NULL) {
	return NULL;
    }
    return (XrmDatabase)display->db;
}

void
XrmSetDatabase(
    Display *display,
    XrmDatabase database)
{
    if (display != NULL) {
	display->db = (struct _XrmHashBucketRec *)database;
    }
}

void
XrmPutResource(
    XrmDatabase *databasePtr,
    _Xconst char *specifier,
    _Xconst char *type,
    XrmValue *value)
{
    char *valueCopy;
    unsigned int valueSize = 0U;

    if ((databasePtr == NULL) || (specifier == NULL)
	    || (specifier[0] == '\0')) {
	return;
    }
    if (*databasePtr == NULL) {
	*databasePtr = BrowserXrmNewDatabase();
    }
    valueCopy = BrowserDupValue(value, &valueSize);
    BrowserXrmStoreEntry(*databasePtr, BrowserDupString(specifier),
	    NULL, NULL, 0,
	    (type != NULL) ? BrowserDupString(type) : NULL,
	    valueCopy, valueSize);
}

void
XrmQPutResource(
    XrmDatabase *databasePtr,
    XrmBindingList bindings,
    XrmQuarkList quarks,
    XrmRepresentation type,
    XrmValue *value)
{
    char *specifier = BrowserXrmQuarkListToBindingString(bindings, quarks);
    const char *typeString = XrmRepresentationToString(type);
    XrmBinding *bindingCopy = NULL;
    XrmQuark *quarkCopy = NULL;
    int quarkCount = 0;
    char *valueCopy;
    unsigned int valueSize = 0U;

    if (specifier == NULL) {
	return;
    }
    if (databasePtr == NULL) {
	ckfree(specifier);
	return;
    }
    if (*databasePtr == NULL) {
	*databasePtr = BrowserXrmNewDatabase();
    }
    BrowserXrmCopyQuarkList(bindings, quarks, &bindingCopy, &quarkCopy,
	    &quarkCount);
    valueCopy = BrowserDupValue(value, &valueSize);
    BrowserXrmStoreEntry(*databasePtr, specifier, bindingCopy, quarkCopy,
	    quarkCount, (typeString != NULL) ? BrowserDupString(typeString) : NULL,
	    valueCopy, valueSize);
}

void
XrmPutStringResource(
    XrmDatabase *databasePtr,
    _Xconst char *specifier,
    _Xconst char *value)
{
    XrmValue xrmValue;

    if (value == NULL) {
	value = "";
    }
    xrmValue.addr = (XPointer)value;
    xrmValue.size = (unsigned int)strlen(value) + 1U;
    XrmPutResource(databasePtr, specifier, "String", &xrmValue);
}

void
XrmQPutStringResource(
    XrmDatabase *databasePtr,
    XrmBindingList bindings,
    XrmQuarkList quarks,
    _Xconst char *value)
{
    XrmValue xrmValue;

    xrmValue.size = (unsigned int)(((value != NULL) ? strlen(value) : 0U) + 1U);
    xrmValue.addr = (XPointer)((value != NULL) ? value : "");
    XrmQPutResource(databasePtr, bindings, quarks,
	    XrmStringToRepresentation("String"), &xrmValue);
}

void
XrmPutLineResource(
    XrmDatabase *databasePtr,
    _Xconst char *line)
{
    const char *lineEnd;

    if ((databasePtr == NULL) || (line == NULL)) {
	return;
    }
    if (*databasePtr == NULL) {
	*databasePtr = BrowserXrmNewDatabase();
    }
    lineEnd = line;
    while ((*lineEnd != '\0') && (*lineEnd != '\n')) {
	lineEnd++;
    }
    (void)BrowserXrmParseLineIntoDatabase(*databasePtr, line, lineEnd);
}

XrmDatabase
XrmGetStringDatabase(
    _Xconst char *data)
{
    XrmDatabase database;

    if (data == NULL) {
	return NULL;
    }
    database = BrowserXrmNewDatabase();
    BrowserXrmParseStringIntoDatabase(database, data, NULL, 0);
    return database;
}

XrmDatabase
XrmGetFileDatabase(
    _Xconst char *filename)
{
    XrmDatabase database;

    database = BrowserXrmNewDatabase();
    if (!BrowserXrmParseFileIntoDatabase(database, filename, 0)) {
	XrmDestroyDatabase(database);
	return NULL;
    }
    return database;
}

Status
XrmCombineFileDatabase(
    _Xconst char *filename,
    XrmDatabase *targetDatabasePtr,
    Bool override)
{
    XrmDatabase sourceDatabase;

    if (targetDatabasePtr == NULL) {
	return 0;
    }
    sourceDatabase = XrmGetFileDatabase(filename);
    if (sourceDatabase == NULL) {
	return 0;
    }
    XrmCombineDatabase(sourceDatabase, targetDatabasePtr, override);
    return 1;
}

void
XrmPutFileDatabase(
    XrmDatabase database,
    _Xconst char *filename)
{
    BrowserXrmEntry *entryPtr;
    FILE *file;
    int ok = 1;

    if ((database == NULL) || (filename == NULL)) {
	return;
    }
    file = fopen(filename, "wb");
    if (file == NULL) {
	return;
    }
    for (entryPtr = database->firstEntryPtr; entryPtr != NULL;
	    entryPtr = entryPtr->nextPtr) {
	if (!BrowserXrmWriteFileEntry(file, entryPtr)) {
	    ok = 0;
	    break;
	}
    }
    if (fclose(file) != 0) {
	ok = 0;
    }
    if (!ok) {
	(void)remove(filename);
    }
}

const char *
XrmLocaleOfDatabase(
    XrmDatabase database)
{
    return (database != NULL) ? database->localeName : NULL;
}

static Bool
BrowserXrmGetResourceByQuarks(
    XrmDatabase database,
    XrmNameList names,
    int nameCount,
    XrmClassList classes,
    int classCount,
    char **resourceTypeReturn,
    XrmValue *valueReturn)
{
    BrowserXrmEntry *entryPtr;
    BrowserXrmEntry *bestEntryPtr = NULL;
    unsigned char *entryLevels = NULL;
    unsigned char *bestLevels = NULL;

    if ((database == NULL) || (names == NULL) || (nameCount <= 0)) {
	return False;
    }
    entryLevels = (unsigned char *)ckalloc((size_t)nameCount);
    bestLevels = (unsigned char *)ckalloc((size_t)nameCount);
    memset(bestLevels, 0, (size_t)nameCount);
    for (entryPtr = database->firstEntryPtr; entryPtr != NULL;
	    entryPtr = entryPtr->nextPtr) {
	if (BrowserXrmEntryMatch(entryPtr, names, nameCount, classes,
		classCount, entryLevels)
		&& ((bestEntryPtr == NULL)
			|| (BrowserXrmMatchVectorCompare(entryLevels, bestLevels,
				nameCount) >= 0))) {
	    memcpy(bestLevels, entryLevels, (size_t)nameCount);
	    bestEntryPtr = entryPtr;
	}
    }
    if (bestEntryPtr != NULL) {
	if (resourceTypeReturn != NULL) {
	    *resourceTypeReturn = bestEntryPtr->type;
	}
	if (valueReturn != NULL) {
	    valueReturn->size = bestEntryPtr->valueSize;
	    valueReturn->addr = bestEntryPtr->value;
	}
    }

cleanup:
    if (entryLevels != NULL) {
	ckfree(entryLevels);
    }
    if (bestLevels != NULL) {
	ckfree(bestLevels);
    }
    return (bestEntryPtr != NULL) ? True : False;
}

Bool
XrmGetResource(
    XrmDatabase database,
    _Xconst char *resourceName,
    _Xconst char *resourceClass,
    char **resourceTypeReturn,
    XrmValue *valueReturn)
{
    XrmQuark *names = NULL;
    XrmQuark *classes = NULL;
    int nameCount = 0;
    int classCount = 0;
    Bool result;

    BrowserXrmStringToQuarkArray(resourceName, &names, &nameCount);
    BrowserXrmStringToQuarkArray(resourceClass, &classes, &classCount);
    result = BrowserXrmGetResourceByQuarks(database, names, nameCount,
	    classes, classCount, resourceTypeReturn, valueReturn);
    if (!result && (valueReturn != NULL)) {
	valueReturn->size = 0U;
	valueReturn->addr = NULL;
    }
    if (names != NULL) {
	ckfree(names);
    }
    if (classes != NULL) {
	ckfree(classes);
    }
    return result;
}

Bool
XrmQGetResource(
    XrmDatabase database,
    XrmNameList quarkName,
    XrmClassList quarkClass,
    XrmRepresentation *quarkTypeReturn,
    XrmValue *valueReturn)
{
    char *resourceType = NULL;
    int nameCount = BrowserXrmQuarkListLength(quarkName);
    int classCount = BrowserXrmQuarkListLength(quarkClass);
    Bool result;

    result = BrowserXrmGetResourceByQuarks(database, quarkName, nameCount,
	    quarkClass, classCount, &resourceType, valueReturn);
    if (quarkTypeReturn != NULL) {
	*quarkTypeReturn = (result && (resourceType != NULL))
		? XrmStringToRepresentation(resourceType) : NULLQUARK;
    }
    if (!result && (valueReturn != NULL)) {
	valueReturn->size = 0U;
	valueReturn->addr = NULL;
    }
    if (!result && (quarkTypeReturn != NULL)) {
	*quarkTypeReturn = NULLQUARK;
    }
    return result;
}

typedef struct BrowserXrmRankedTable {
    BrowserXrmSearchTable *table;
    struct BrowserXrmRankedTable *next;
    unsigned char prefixScore[];
} BrowserXrmRankedTable;

static void
BrowserXrmRankSearchTable(
    BrowserXrmRankedTable **slot,
    BrowserXrmLevel *level,
    XrmBinding binding,
    const unsigned char *score,
    int prefixCount)
{
    unsigned int mask = 1U << binding;
    BrowserXrmRankedTable *rank;

    while ((rank = *slot) != NULL) {
	int cmp = memcmp(score, rank->prefixScore, (size_t)prefixCount);
	if (cmp > 0) {
	    break;
	}
	if (cmp == 0 && rank->table->level == level) {
	    mask |= rank->table->bindingMask;
	    rank->table = &level->tables[mask - 1];
	    return;
	}
	slot = &rank->next;
    }
    rank = (BrowserXrmRankedTable *)ckalloc(sizeof(*rank) + (size_t)prefixCount);
    rank->table = &level->tables[mask - 1];
    memcpy(rank->prefixScore, score, (size_t)prefixCount);
    rank->next = *slot;
    *slot = rank;
}

Bool
XrmQGetSearchList(
    XrmDatabase database,
    XrmNameList names,
    XrmClassList classes,
    XrmSearchList listReturn,
    int listLength)
{
    BrowserXrmRankedTable *ranked = NULL;
    BrowserXrmLevel *level;
    int prefixCount = BrowserXrmQuarkListLength(names);
    int classCount = BrowserXrmQuarkListLength(classes);
    int count = 0;
    XrmQuark *probe;
    unsigned char *score;

    if (listReturn == NULL || listLength <= 0) {
	return False;
    }
    listReturn[0] = NULL;
    if (database == NULL || database->levels == NULL) {
	return True;
    }
    probe = (XrmQuark *)ckalloc(sizeof(*probe) * ((size_t)prefixCount + 1));
    if (prefixCount > 0) {
	memcpy(probe, names, sizeof(*probe) * (size_t)prefixCount);
    }
    score = (unsigned char *)ckalloc((size_t)prefixCount + 1);
    for (level = database->levels; level != NULL; level = level->nextPtr) {
	int binding;

	for (binding = XrmBindTightly; binding <= XrmBindLoosely; binding++) {
	    BrowserXrmEntry *leaf = level->leaves[binding];
	    if (leaf != NULL) {
		/* Probe with a known leaf to rank its parent, keeping wildcard
		 * precedence identical to a fully qualified resource lookup. */
		probe[prefixCount] = leaf->quarks[leaf->quarkCount - 1];
		if (BrowserXrmEntryMatch(leaf, probe, prefixCount + 1,
			classes, classCount, score)) {
		    BrowserXrmRankSearchTable(&ranked, level, binding,
			    score, prefixCount);
		}
	    }
	}
    }
    ckfree(score);
    ckfree(probe);
    while (ranked != NULL) {
	BrowserXrmRankedTable *next = ranked->next;
	if (count < listLength - 1) {
	    listReturn[count] = (XrmHashTable)(void *)ranked->table;
	}
	count++;
	ckfree(ranked);
	ranked = next;
    }
    if (count >= listLength) {
	listReturn[0] = NULL;
	return False;
    }
    listReturn[count] = NULL;
    return True;
}

Bool
XrmQGetSearchResource(
    XrmSearchList list,
    XrmName name,
    XrmClass class,
    XrmRepresentation *typeReturn,
    XrmValue *valueReturn)
{
    XrmQuark keys[] = {name, class};
    int key, binding;

    for (; list != NULL && *list != NULL; list++) {
	BrowserXrmSearchTable *table = (BrowserXrmSearchTable *)(void *)*list;
	for (key = 0; key < 2; key++) {
	    for (binding = XrmBindTightly; binding <= XrmBindLoosely; binding++) {
		BrowserXrmEntry *leaf;
		if (!(table->bindingMask & (1U << binding))) {
		    continue;
		}
		for (leaf = table->level->leaves[binding]; leaf != NULL;
			leaf = leaf->nextLeafPtr) {
		    if (leaf->quarks[leaf->quarkCount - 1] == keys[key]) {
			if (typeReturn != NULL) {
			    *typeReturn = XrmStringToRepresentation(leaf->type);
			}
			if (valueReturn != NULL) {
			    valueReturn->size = leaf->valueSize;
			    valueReturn->addr = leaf->value;
			}
			return True;
		    }
		}
	    }
	}
    }
    if (typeReturn != NULL) {
	*typeReturn = NULLQUARK;
    }
    if (valueReturn != NULL) {
	valueReturn->size = 0;
	valueReturn->addr = NULL;
    }
    return False;
}

Bool
XrmEnumerateDatabase(
    XrmDatabase database,
    XrmNameList names,
    XrmClassList classes,
    int mode,
    Bool (*proc)(XrmDatabase *, XrmBindingList, XrmQuarkList,
	    XrmRepresentation *, XrmValue *, XPointer),
    XPointer closure)
{
    BrowserXrmEntry *entryPtr;
    int nameCount;
    int classCount;

    if ((database == NULL) || (proc == NULL)) {
	return False;
    }
    nameCount = BrowserXrmQuarkListLength(names);
    classCount = BrowserXrmQuarkListLength(classes);
    for (entryPtr = database->firstEntryPtr; entryPtr != NULL;
	    entryPtr = entryPtr->nextPtr) {
	BrowserXrmBindingPart *parts;
	int partCount = 0;
	int matches;

	parts = BrowserXrmEntryParts(entryPtr, &partCount, NULL, NULL);
	matches = (parts != NULL)
		&& BrowserXrmEntryMatchesEnumerationPrefix(parts, partCount,
			names, nameCount, classes, classCount, mode);
	if (matches) {
	    Bool stop = BrowserXrmEnumerateEntry(database, entryPtr, parts,
		    partCount, (BrowserXrmEnumerator)proc, closure);

	    if (parts != NULL) {
		ckfree(parts);
	    }
	    if (stop) {
		return True;
	    }
	} else if (parts != NULL) {
	    ckfree(parts);
	}
    }
    return False;
}

void
XrmDestroyDatabase(
    XrmDatabase database)
{
    BrowserXrmEntry *entryPtr;

    if (database == NULL) {
	return;
    }
    for (entryPtr = database->firstEntryPtr; entryPtr != NULL; ) {
	BrowserXrmEntry *nextPtr = entryPtr->nextPtr;

	BrowserXrmDestroyEntry(entryPtr);
	entryPtr = nextPtr;
    }
    BrowserXrmDestroyLevels(database);
    if (database->localeName != NULL) {
	ckfree(database->localeName);
    }
    ckfree(database);
}

void
XrmCombineDatabase(
    XrmDatabase sourceDatabase,
    XrmDatabase *targetDatabasePtr,
    Bool override)
{
    BrowserXrmEntry *entryPtr;

    if ((targetDatabasePtr == NULL) || (sourceDatabase == NULL)) {
	return;
    }
    if (*targetDatabasePtr == sourceDatabase) {
	return;
    }
    if (*targetDatabasePtr == NULL) {
	*targetDatabasePtr = sourceDatabase;
	return;
    }
    for (entryPtr = sourceDatabase->firstEntryPtr; entryPtr != NULL; ) {
	BrowserXrmEntry *nextPtr = entryPtr->nextPtr;
	BrowserXrmEntry *targetEntryPtr;

	entryPtr->nextPtr = NULL;
	targetEntryPtr = BrowserXrmFindExactQuarkEntry(*targetDatabasePtr,
		entryPtr->bindings, entryPtr->quarks);
	if (targetEntryPtr == NULL) {
	    BrowserXrmAppendEntryObject(*targetDatabasePtr, entryPtr);
	} else if (override) {
	    BrowserXrmStoreEntry(*targetDatabasePtr, entryPtr->binding,
		    entryPtr->bindings, entryPtr->quarks, entryPtr->quarkCount,
		    entryPtr->type, entryPtr->value, entryPtr->valueSize);
	    ckfree(entryPtr);
	} else {
	    BrowserXrmDestroyEntry(entryPtr);
	}
	entryPtr = nextPtr;
    }
    BrowserXrmDestroyLevels(sourceDatabase);
    if (sourceDatabase->localeName != NULL) {
	ckfree(sourceDatabase->localeName);
    }
    ckfree(sourceDatabase);
}

void
XrmMergeDatabases(
    XrmDatabase sourceDatabase,
    XrmDatabase *targetDatabasePtr)
{
    XrmCombineDatabase(sourceDatabase, targetDatabasePtr, True);
}

static XrmQuark
BrowserQuarkFromRange(
    const char *start,
    const char *end)
{
    size_t length = (size_t)(end - start);
    char *copy = (char *)ckalloc(length + 1U);
    XrmQuark quark;

    if (length > 0U) {
	memcpy(copy, start, length);
    }
    copy[length] = '\0';
    quark = XrmStringToQuark(copy);
    ckfree(copy);
    return quark;
}

void
XrmStringToQuarkList(
    _Xconst char *string,
    XrmQuarkList quarksReturn)
{
    const char *segmentStart;
    const char *p;
    int emitted = 0;
    int endedWithSeparator = 0;

    if (quarksReturn == NULL) {
	return;
    }
    if (string == NULL) {
	*quarksReturn = NULLQUARK;
	return;
    }
    segmentStart = string;
    for (p = string; *p != '\0'; p++) {
	if ((*p == '.') || (*p == '*')) {
	    if (p > segmentStart) {
		*quarksReturn++ = BrowserQuarkFromRange(segmentStart, p);
		emitted = 1;
	    }
	    segmentStart = p + 1;
	    endedWithSeparator = 1;
	} else {
	    endedWithSeparator = 0;
	}
    }
    if (p > segmentStart) {
	*quarksReturn++ = BrowserQuarkFromRange(segmentStart, p);
    } else if (!emitted || endedWithSeparator) {
	*quarksReturn++ = BrowserQuarkFromRange(p, p);
    }
    *quarksReturn = NULLQUARK;
}

void
XrmStringToBindingQuarkList(
    _Xconst char *string,
    XrmBindingList bindingsReturn,
    XrmQuarkList quarksReturn)
{
    const char *segmentStart;
    const char *p;
    XrmBinding binding = XrmBindTightly;
    int emitted = 0;
    int endedWithSeparator = 0;

    if (quarksReturn == NULL) {
	return;
    }
    if (string == NULL) {
	*quarksReturn = NULLQUARK;
	return;
    }
    segmentStart = string;
    for (p = string; *p != '\0'; p++) {
	if ((*p == '.') || (*p == '*')) {
	    if (p > segmentStart) {
		if (bindingsReturn != NULL) {
		    *bindingsReturn++ = binding;
		}
		*quarksReturn++ = BrowserQuarkFromRange(segmentStart, p);
		emitted = 1;
		binding = XrmBindTightly;
	    }
	    segmentStart = p + 1;
	    if (*p == '*') {
		binding = XrmBindLoosely;
	    }
	    endedWithSeparator = 1;
	} else {
	    endedWithSeparator = 0;
	}
    }
    if (p > segmentStart) {
	if (bindingsReturn != NULL) {
	    *bindingsReturn++ = binding;
	}
	*quarksReturn++ = BrowserQuarkFromRange(segmentStart, p);
    } else if (!emitted || endedWithSeparator) {
	if (bindingsReturn != NULL) {
	    *bindingsReturn++ = binding;
	}
	*quarksReturn++ = BrowserQuarkFromRange(p, p);
    }
    *quarksReturn = NULLQUARK;
}
