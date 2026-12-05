#include "XlibInt.h"
#include <X11/extensions/shapeconst.h>
#include "XiInt.h"
#include "XIDevice.h"
#include "XIEvents.h"
#include "XIFeedback.h"
#include <sys/param.h>
#include <unistd.h>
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

Display *
XOpenDisplay(
    _Xconst char *displayName)
{
    return BrowserOpenConnection(displayName);
}

char *
XDisplayName(
    _Xconst char *displayName)
{
    if (displayName && *displayName) return (char *)displayName;
    char *environment = getenv("DISPLAY");
    return environment && *environment ? environment : "browser";
}

char *
BrowserCopyStringProperty(X11WasmResource *resource, Atom atom)
{
    X11WasmProperty *propertyPtr = BrowserFindProperty(resource, atom);
    char *copy;

    if (propertyPtr == NULL || propertyPtr->type != XA_STRING
	    || propertyPtr->format != 8 || propertyPtr->data == NULL) {
	return NULL;
    }
    copy = (char *)ckalloc((size_t)propertyPtr->dataLength + 1U);
    memcpy(copy, propertyPtr->data, (size_t)propertyPtr->dataLength);
    copy[propertyPtr->dataLength] = '\0';
    return copy;
}

static const char *
BrowserDefaultProgramName(
    const char *program)
{
    const char *slash;
    const char *backslash;

    if (program == NULL) {
	return NULL;
    }
    slash = strrchr(program, '/');
    backslash = strrchr(program, '\\');
    if ((backslash != NULL) && ((slash == NULL) || (backslash > slash))) {
	slash = backslash;
    }
    return (slash != NULL) ? slash + 1 : program;
}

static int
BrowserDefaultOptionIsSingleComponent(
    const char *option)
{
    return (option != NULL) && (option[0] != '\0')
	    && (strchr(option, '.') == NULL) && (strchr(option, '*') == NULL);
}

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

static XrmDatabase
BrowserGetDefaultDatabase(
    Display *display)
{
    const char *resources;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    if (display == NULL) {
	return NULL;
    }
    if (display->db != NULL) {
	return (XrmDatabase)display->db;
    }
    XrmDatabase database = NULL;
    const char *home = getenv("HOME");
    char path[PATH_MAX];
    resources = XResourceManagerString(display);
    if (resources != NULL) {
	database = XrmGetStringDatabase(resources);
    } else if (home && *home && snprintf(path, sizeof(path), "%s/.Xdefaults", home) < sizeof(path)) {
	database = XrmGetFileDatabase(path);
    }

    const char *environment = getenv("XENVIRONMENT");
    if (environment) {
	XrmCombineFileDatabase(environment, &database, True);
    } else if (home && *home) {
	char host[256];
	if (gethostname(host, sizeof(host)) == 0 &&
		snprintf(path, sizeof(path), "%s/.Xdefaults-%s", home, host) < sizeof(path))
	    XrmCombineFileDatabase(path, &database, True);
    }
    display->db = database;
    return database;
}

char *
XGetDefault(
    Display *display,
    _Xconst char *program,
    _Xconst char *option)
{
    XrmDatabase database;
    XrmName names[3];
    XrmClass classes[3];
    XrmRepresentation type = NULLQUARK;
    XrmValue value;
    const char *programName = BrowserDefaultProgramName(program);

    value.size = 0U;
    value.addr = NULL;
    if ((programName == NULL) || (programName[0] == '\0')
	    || !BrowserDefaultOptionIsSingleComponent(option)) {
	return NULL;
    }
    database = BrowserGetDefaultDatabase(display);
    if (database == NULL) {
	return NULL;
    }
    names[0] = XrmStringToName(programName);
    names[1] = XrmStringToName(option);
    names[2] = NULLQUARK;
    classes[0] = XrmStringToClass("Program");
    classes[1] = XrmStringToClass("Name");
    classes[2] = NULLQUARK;
    return XrmQGetResource(database, names, classes, &type, &value)
	    ? (char *)value.addr : NULL;
}

char *
XResourceManagerString(
    Display *display)
{
    return display != NULL ? display->xdefaults : NULL;
}

char *
XScreenResourceString(
    Screen *screen)
{
    Display *display;
    X11WasmResource *rootPtr;
    Atom screenResourcesAtom;

    if (screen == NULL) {
	return NULL;
    }
    BrowserInitDisplay();
    display = XDisplayOfScreen(screen);
    screenResourcesAtom = XInternAtom(display, "SCREEN_RESOURCES", False);
    rootPtr = X11WasmFindResource((XID)XRootWindowOfScreen(screen));
    return BrowserCopyStringProperty(rootPtr, screenResourcesAtom);
}

const char *
XDefaultString(void)
{
    return "";
}

static void
BrowserNotifyColormapInstallState(
    Colormap colormap,
    int state)
{
    X11WasmResource *resourcePtr;

    for (resourcePtr = x11wasm_browserDisplay.resourceList; resourcePtr != NULL;
	    resourcePtr = resourcePtr->nextPtr) {
	if ((resourcePtr->type == X11_WASM_RESOURCE_WINDOW)
		&& (resourcePtr->atts.colormap == colormap)) {
	    (void)BrowserQueueColormapNotify(resourcePtr, colormap, False,
		    state);
	}
    }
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

static int
BrowserXrmOptionMatch(
    const XrmOptionDescRec *optionPtr,
    const char *argument,
    const char **stickyValuePtr)
{
    const char *option = optionPtr->option;
    size_t optionLength;
    size_t argumentLength;

    if ((option == NULL) || (argument == NULL)) {
	return 0;
    }
    optionLength = strlen(option);
    argumentLength = strlen(argument);
    if ((optionLength == 0U) || (argumentLength == 0U)
	    || (argumentLength > optionLength
		    && optionPtr->argKind != XrmoptionStickyArg
		    && optionPtr->argKind != XrmoptionIsArg)) {
	return 0;
    }
    if (strncmp(argument, option, argumentLength) == 0) {
	if (argumentLength == optionLength) {
	    if (stickyValuePtr != NULL) {
		*stickyValuePtr = argument + optionLength;
	    }
	    return 1;
	}
	return 2;
    }
    if (((optionPtr->argKind == XrmoptionStickyArg)
	    || (optionPtr->argKind == XrmoptionIsArg))
	    && (argumentLength > optionLength)
	    && (strncmp(argument, option, optionLength) == 0)) {
	if (stickyValuePtr != NULL) {
	    *stickyValuePtr = argument + optionLength;
	}
	return 1;
    }
    return 0;
}

static int
BrowserXrmFindOption(
    XrmOptionDescList options,
    int optionCount,
    const char *argument,
    const char **stickyValuePtr)
{
    int index;
    int matches = 0;
    int foundIndex = -1;

    if ((options == NULL) || (optionCount <= 0) || (argument == NULL)) {
	return -1;
    }
    for (index = 0; index < optionCount; index++) {
	const char *stickyValue = NULL;
	int match = BrowserXrmOptionMatch(&options[index], argument,
		&stickyValue);

	if (match == 1) {
	    if (stickyValuePtr != NULL) {
		*stickyValuePtr = stickyValue;
	    }
	    return index;
	}
	if (match == 2) {
	    matches++;
	    foundIndex = index;
	}
    }
    return (matches == 1) ? foundIndex : -1;
}

static void
BrowserXrmPutCommandResource(
    XrmDatabase *databasePtr,
    const char *name,
    const XrmOptionDescRec *optionPtr,
    const char *value)
{
    XrmBinding bindings[100];
    XrmQuark quarks[100];

    if ((databasePtr == NULL) || (optionPtr == NULL)
	    || (optionPtr->specifier == NULL) || (value == NULL)) {
	return;
    }
    bindings[0] = XrmBindTightly;
    quarks[0] = XrmStringToName((name != NULL) ? name : "");
    XrmStringToBindingQuarkList(optionPtr->specifier, bindings + 1,
	    quarks + 1);
    XrmQPutStringResource(databasePtr, bindings, quarks, value);
}

void
XrmParseCommand(
    XrmDatabase *databasePtr,
    XrmOptionDescList options,
    int optionCount,
    _Xconst char *name,
    int *argcPtr,
    char **argv)
{
    int argc;
    int readIndex;
    int writeIndex = 1;

    if ((argcPtr == NULL) || (argv == NULL) || (*argcPtr <= 1)) {
	return;
    }
    argc = *argcPtr;
    for (readIndex = 1; readIndex < argc; readIndex++) {
	char *argument = argv[readIndex];
	const char *stickyValue = NULL;
	int optionIndex = BrowserXrmFindOption(options, optionCount, argument,
		&stickyValue);
	XrmOptionDescRec *optionPtr;

	if (optionIndex < 0) {
	    argv[writeIndex++] = argv[readIndex];
	    continue;
	}
	optionPtr = &options[optionIndex];
	switch (optionPtr->argKind) {
	case XrmoptionNoArg:
	    BrowserXrmPutCommandResource(databasePtr, name, optionPtr,
		    (const char *)optionPtr->value);
	    break;
	case XrmoptionIsArg:
	    BrowserXrmPutCommandResource(databasePtr, name, optionPtr,
		    argument);
	    break;
	case XrmoptionStickyArg:
	    BrowserXrmPutCommandResource(databasePtr, name, optionPtr,
		    (stickyValue != NULL) ? stickyValue : "");
	    break;
	case XrmoptionSepArg:
	    if (readIndex + 1 < argc) {
		readIndex++;
		BrowserXrmPutCommandResource(databasePtr, name, optionPtr,
			argv[readIndex]);
	    } else {
		argv[writeIndex++] = argv[readIndex];
	    }
	    break;
	case XrmoptionResArg:
	    if (readIndex + 1 < argc) {
		readIndex++;
		XrmPutLineResource(databasePtr, argv[readIndex]);
	    } else {
		argv[writeIndex++] = argv[readIndex];
	    }
	    break;
	case XrmoptionSkipArg:
	    argv[writeIndex++] = argv[readIndex];
	    if (readIndex + 1 < argc) {
		readIndex++;
		argv[writeIndex++] = argv[readIndex];
	    }
	    break;
	case XrmoptionSkipLine:
	    for (; readIndex < argc; readIndex++) {
		argv[writeIndex++] = argv[readIndex];
	    }
	    break;
	case XrmoptionSkipNArgs: {
	    int count = 1 + (int)(intptr_t)optionPtr->value;
	    int copied;

	    for (copied = 0; copied < count && readIndex < argc; copied++,
		    readIndex++) {
		argv[writeIndex++] = argv[readIndex];
	    }
	    readIndex--;
	    break;
	}
	default:
	    argv[writeIndex++] = argv[readIndex];
	    break;
	}
    }
    if (writeIndex < argc) {
	argv[writeIndex] = NULL;
    }
    *argcPtr = writeIndex;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestOpenDisplayNames(void)
{
    const char *names[] = { NULL, "", "browser", ":0", ":0.0", "browser:0", "browser:0.0" };
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        Display *display = XOpenDisplay(names[i]);
        if (!display) return 0;
        int sameRoot = DefaultRootWindow(display) == x11wasm_browserDisplay.rootWindow;
        XCloseDisplay(display);
        if (!sameRoot) return 0;
    }
    if ((XOpenDisplay("definitely-invalid") != NULL)
	    || (XOpenDisplay(":1") != NULL)
	    || (XOpenDisplay("browser:0.1") != NULL)) {
	return 0;
    }
    return 1;
}

int
XCloseDisplay(
    Display *display)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserClient *client = BrowserClientForDisplay(display);
    if (!client || client->closing) return Success;
    if (BrowserServerGrabBlocks(display)) {
        client->closePending = True;
        return Success;
    }
    return BrowserCloseClientDisplay(client);
}

int
BrowserCloseClientDisplay(BrowserClient *client)
{
    if (client->closing) return Success;
    Display *display = client->display;
    client->closePending = False;
    client->closing = 1;
    int status = XSync(display, False);
    BrowserForgetIMInstantiateCallbacks(display);
    if (x11wasm_focusedInputContext && x11wasm_focusedInputContext->inputMethod->display == display) {
        x11wasm_focusedInputContext = NULL;
    }
    int reset = BrowserIsLastConnection(client) && client->closeMode == DestroyAll;
    BrowserCloseConnection(client);
    if (reset) {
        BrowserDeleteRetainedResources(False);
        BrowserResetAtomsAndProperties();
        BrowserXiCorePointer = BROWSER_XI_CORE_POINTER;
        BrowserXiCoreKeyboard = BROWSER_XI_CORE_KEYBOARD;
        BrowserXIDeviceReset();
        BrowserXIResetFeedback();
        x11wasm_browserDisplay.focusWindow = PointerRoot;
        x11wasm_browserDisplay.focusRevertTo = RevertToParent;
        x11wasm_browserDisplay.focusTime = CurrentTime;
        Window focus = BrowserGetFocusWindow();
        X11WasmJsSetInputFocus(focus != None, BrowserJsXId(focus));
        BrowserResetHostAccessControl();
        BrowserClearFontPath();
        x11wasm_browserDisplay.motionHistoryStart = 0;
        x11wasm_browserDisplay.motionHistoryCount = 0;
        x11wasm_browserDisplay.threadsInitialized = 0;
    }
    return status;
}

Window
XCreateWindow(
    Display *display,
    Window parent,
    int x,
    int y,
    unsigned int width,
    unsigned int height,
    unsigned int borderWidth,
    int depth,
    unsigned int clazz,
    Visual *visual,
    unsigned long valueMask,
    XSetWindowAttributes *attributes)
{
    X11WasmResource *parentPtr;
    X11WasmResource *resourcePtr;
    unsigned int windowDepth;
    unsigned int windowClass;
    Colormap colormap = None;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    parentPtr = BrowserWindowResourceOrError(&display, parent,
	    X11_WASM_XREQ_CREATE_WINDOW);
    if (parentPtr == NULL) {
	return None;
    }
    if (!BrowserValidateCard16(&display, (long)width, 0,
	    X11_WASM_XREQ_CREATE_WINDOW)) {
	return None;
    }
    if (!BrowserValidateCard16(&display, (long)height, 0,
	    X11_WASM_XREQ_CREATE_WINDOW)) {
	return None;
    }
    if (!BrowserValidateCard16(&display, (long)borderWidth, 1,
	    X11_WASM_XREQ_CREATE_WINDOW)) {
	return None;
    }
    if (!BrowserWindowClassOrError(&display, clazz, parentPtr->c_class,
	    X11_WASM_XREQ_CREATE_WINDOW, &windowClass)) {
	return None;
    }
    if ((windowClass == InputOnly)
	    && !BrowserValidateInputOnlyCreateWindow(&display, parent, depth,
		    visual, borderWidth, valueMask,
		    X11_WASM_XREQ_CREATE_WINDOW)) {
	return None;
    }
    windowDepth = windowClass == InputOnly ? 0 :
            (depth == CopyFromParent ? parentPtr->depth : (unsigned)depth);
    int visualDepth = 0;
    visual = BrowserFindVisual(ScreenOfDisplay(display, parentPtr->screen),
            visual ? visual->visualid : parentPtr->visual->visualid, &visualDepth);
    if (!visual || (windowClass == InputOutput && (parentPtr->c_class == InputOnly ||
            windowDepth != (unsigned)visualDepth ||
            (windowDepth != parentPtr->depth && !(valueMask & (CWBorderPixel | CWBorderPixmap)))))) {
        (void)BrowserBadMatchOrError(&display, parent, X11_WASM_XREQ_CREATE_WINDOW);
        return None;
    }
    if (!BrowserCheckParentPixmapDepth(&display, parentPtr, windowDepth, valueMask,
            attributes, X11_WASM_XREQ_CREATE_WINDOW)) return None;
    if (!BrowserValidateWindowAttributeValues(&display, windowDepth, parentPtr->screen,
	    valueMask, attributes, X11_WASM_XREQ_CREATE_WINDOW)) {
	return None;
    }
    if (windowClass == InputOutput) {
	Colormap requested = ((valueMask & CWColormap) && attributes)
		? attributes->colormap : CopyFromParent;
	if (!BrowserResolveWindowColormap(&display, parentPtr, visual, requested,
		&colormap, X11_WASM_XREQ_CREATE_WINDOW)) {
	    return None;
	}
    }
    resourcePtr = X11WasmCreateResource(display, X11_WASM_RESOURCE_WINDOW);
    resourcePtr->parent = parent;
    resourcePtr->screen = parentPtr->screen;
    resourcePtr->x = x;
    resourcePtr->y = y;
    resourcePtr->width = width;
    resourcePtr->height = height;
    resourcePtr->borderWidth = borderWidth;
    resourcePtr->depth = windowDepth;
    resourcePtr->visual = visual;
    resourcePtr->c_class = windowClass;
    resourcePtr->atts.colormap = colormap;
    if (valueMask & CWEventMask) {
        BrowserSelectMask(display, resourcePtr, attributes->event_mask);
    }
    BrowserApplyWindowAttributes(resourcePtr, valueMask, attributes);
    BrowserLinkChildAtTop(resourcePtr, parent);
    (void)X11WasmJsCreateWindow(BrowserJsXId(resourcePtr->id),
	    BrowserJsXId(parent), x, y, width, height, resourcePtr->depth,
	    resourcePtr->atts.event_mask, resourcePtr->c_class);
    if (borderWidth != 0) {
	(void)X11WasmJsConfigureWindow(BrowserJsXId(resourcePtr->id), x, y,
		width, height, borderWidth, CWBorderWidth);
    }
    BrowserSyncWindowEventMask(resourcePtr);
    BrowserSyncWindowColormap(resourcePtr);
    BrowserSyncWindowAttributes(resourcePtr);
    BrowserSyncWindowStyle(resourcePtr);
    BrowserSyncWindowShapeTree(resourcePtr);
    Window id = (Window)resourcePtr->id;
    (void)BrowserQueueCreateNotify(resourcePtr);
    resourcePtr->hasDrawableCanvas = X11WasmJsHasDrawableCanvas(BrowserJsXId(id));
    BrowserUpdateWindowBacking(resourcePtr);
    (void)BrowserCompleteRequest(display, 0);
    return id;
}

Window
XCreateSimpleWindow(
    Display *display,
    Window parent,
    int x,
    int y,
    unsigned int width,
    unsigned int height,
    unsigned int borderWidth,
    unsigned long border,
    unsigned long background)
{
    XSetWindowAttributes attributes;

    memset(&attributes, 0, sizeof(attributes));
    attributes.background_pixel = background;
    attributes.border_pixel = border;
    return XCreateWindow(display, parent, x, y, width, height, borderWidth,
	    CopyFromParent, InputOutput, (Visual *)CopyFromParent,
	    CWBackPixel | CWBorderPixel, &attributes);
}

int
XDestroyWindow(
    Display *display,
    Window window)
{
    X11WasmResource *resourcePtr = BrowserWindowResourceOrError(&display,
	    window, X11_WASM_XREQ_DESTROY_WINDOW);

    if (resourcePtr == NULL) {
	return Success;
    }
    (void)BrowserDestroyWindowResource(resourcePtr);
    return Success;
}

int
XDestroySubwindows(
    Display *display,
    Window window)
{
    X11WasmResource *parentPtr = BrowserWindowResourceOrError(&display,
	    window, X11_WASM_XREQ_DESTROY_SUBWINDOWS);

    if (parentPtr == NULL) {
	return Success;
    }
    while (parentPtr->firstChildPtr != NULL) {
	(void)BrowserDestroyWindowResource(parentPtr->firstChildPtr);
    }
    return Success;
}

static void
BrowserDestroyWindowTree(X11WasmResource *resourcePtr)
{
    Window window = (Window)resourcePtr->id;
    while (resourcePtr->firstChildPtr != NULL) {
        BrowserDestroyWindowTree(resourcePtr->firstChildPtr);
    }
    BrowserXIDestroyInputWindow(window);
    BrowserForgetWindowMetadataSource(window);
    (void)BrowserQueueDestroyNotify(resourcePtr);
    (void)X11WasmJsDestroyResource(BrowserJsXId(window));
    X11WasmDeleteResource(window);
}

int
BrowserDestroyWindowResource(X11WasmResource *resourcePtr)
{
    if (resourcePtr != NULL && resourcePtr->type == X11_WASM_RESOURCE_WINDOW
            && !BrowserIsRoot(resourcePtr)) {
        (void)BrowserUnmapWindowResource(resourcePtr, False);
        BrowserDestroyWindowTree(resourcePtr);
    }
    return Success;
}

static int
BrowserWindowSubstructureIsRedirected(
    Display *display,
    X11WasmResource *resourcePtr)
{
    X11WasmResource *parentPtr;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)
	    || resourcePtr->atts.override_redirect) {
	return 0;
    }
    parentPtr = BrowserWindowResource(resourcePtr->parent);
    return BrowserRedirectsRequest(display, parentPtr, SubstructureRedirectMask);
}

static int
BrowserWindowResizeIsRedirected(
    Display *display,
    X11WasmResource *resourcePtr,
    unsigned int valueMask,
    XWindowChanges *changes)
{
    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)
	    || (changes == NULL)
	    || !BrowserRedirectsRequest(display, resourcePtr, ResizeRedirectMask)) {
	return 0;
    }
    return ((valueMask & CWWidth)
	    && (resourcePtr->width != (unsigned int)changes->width))
	    || ((valueMask & CWHeight)
	    && (resourcePtr->height != (unsigned int)changes->height));
}

/* With no background, mapping leaves the existing screen contents in place.
 * Save the parent's visible pixels (including mapped siblings) before this
 * window participates in XGetImage's child composition. */
static void
BrowserPreserveMapUnderlay(Display *display, X11WasmResource *window)
{
    X11WasmResource *parent = window->parentPtr;
    Pixmap pixmap;
    int hasPixel;
    if (window->c_class != InputOutput || window->atts.backing_store == Always
            || parent == NULL || parent->depth != window->depth
            || !BrowserResourceIsVisible(parent))
        return;

    BrowserResolveWindowBackgroundStyle(window, &hasPixel, NULL, &pixmap);
    if (hasPixel || pixmap != None)
        return;

    int x = window->x + (int)window->borderWidth;
    int y = window->y + (int)window->borderWidth;
    int dx = 0, dy = 0;
    unsigned int width = window->width, height = window->height;
    if (!BrowserNormalizeCopyArea(parent, window, &x, &y, &width, &height, &dx, &dy))
        return;
    XImage *image = XGetImage(display, parent->id, x, y, width, height, AllPlanes, ZPixmap);
    if (image) {
        XPutImage(display, window->id, NULL, image, 0, 0, dx, dy, width, height);
        XDestroyImage(image);
    }
}

int
XMapWindow(
    Display *display,
    Window window)
{
    X11WasmResource *resourcePtr = BrowserWindowResourceOrError(&display,
	    window, X11_WASM_XREQ_MAP_WINDOW);
    X11WasmResource *parentPtr;

    if ((resourcePtr == NULL) || resourcePtr->mapped) {
	return Success;
    }
    if (BrowserWindowSubstructureIsRedirected(display, resourcePtr)) {
	(void)BrowserQueueMapRequest(resourcePtr);
	return Success;
    }
    BrowserPreserveMapUnderlay(display, resourcePtr);
    resourcePtr->mapped = 1;
    (void)X11WasmJsMapWindow(BrowserJsXId(window));
    if ((BrowserIsRoot(resourcePtr->parentPtr))
	    && (resourcePtr->c_class == InputOutput)
	    && !resourcePtr->atts.override_redirect && X11WasmJsImplicitWmState()) {
	BrowserSetWindowWmState(window,
		BrowserInitialWmStateForMap(display, window));
    }
    (void)BrowserQueueMapNotify(resourcePtr);
    parentPtr = BrowserWindowParentResource(resourcePtr);
    BrowserRefreshVisibilityTree((parentPtr != NULL) ? parentPtr
	    : resourcePtr);
    BrowserQueueViewableExposeTree(resourcePtr);
    (void)BrowserQueuePointerCrossingEvents(x11wasm_browserDisplay.pointerState,
	    x11wasm_browserDisplay.pointerX, x11wasm_browserDisplay.pointerY, CurrentTime);
    return Success;
}

int
XMapRaised(
    Display *display,
    Window window)
{
    (void)XRaiseWindow(display, window);
    return XMapWindow(display, window);
}

int
XMapSubwindows(
    Display *display,
    Window window)
{
    X11WasmResource *parentPtr = BrowserWindowResourceOrError(&display,
	    window, X11_WASM_XREQ_MAP_SUBWINDOWS);
    X11WasmResource *childPtr;

    if (parentPtr == NULL) {
	return Success;
    }
    for (childPtr = parentPtr->lastChildPtr; childPtr != NULL; ) {
	X11WasmResource *prevPtr = childPtr->prevSiblingPtr;

	if (childPtr->type == X11_WASM_RESOURCE_WINDOW) {
	    (void)XMapWindow(display, (Window)childPtr->id);
	}
	childPtr = prevPtr;
    }
    return Success;
}

int
BrowserUnmapWindowResource(
    X11WasmResource *resourcePtr,
    Bool fromConfigure)
{
    X11WasmResource *parentPtr;
    X11WasmResource *visibilityRootPtr;
    BrowserVisibilitySnapshot visibilitySnapshot;

    if (resourcePtr == NULL) {
	return Success;
    }
    BrowserReleaseInputForUnviewableWindow(resourcePtr);
    if (!resourcePtr->mapped) {
	return Success;
    }
    parentPtr = BrowserWindowParentResource(resourcePtr);
    visibilityRootPtr = (parentPtr != NULL) ? parentPtr : resourcePtr;
    BrowserCaptureVisibilitySnapshot(visibilityRootPtr, &visibilitySnapshot);
    resourcePtr->mapped = 0;
    (void)X11WasmJsUnmapWindow(BrowserJsXId(resourcePtr->id));
    (void)BrowserQueueUnmapNotify(resourcePtr, fromConfigure);
    BrowserRevertInputFocusForUnviewableWindow(resourcePtr);
    BrowserXIUnmapInputWindow(resourcePtr->id);
    BrowserXIDeviceRevertFocus(resourcePtr->id);
    BrowserRefreshVisibilityTree(visibilityRootPtr);
    BrowserQueueNewlyVisibleExposes(visibilityRootPtr, &visibilitySnapshot,
	    (Window)resourcePtr->id);
    BrowserFreeVisibilitySnapshot(&visibilitySnapshot);
    (void)BrowserQueuePointerCrossingEvents(x11wasm_browserDisplay.pointerState,
	    x11wasm_browserDisplay.pointerX, x11wasm_browserDisplay.pointerY, CurrentTime);
    return Success;
}

int
XUnmapWindow(
    Display *display,
    Window window)
{
    X11WasmResource *resourcePtr = BrowserWindowResourceOrError(&display,
	    window, X11_WASM_XREQ_UNMAP_WINDOW);

    return BrowserUnmapWindowResource(resourcePtr, False);
}

int
XUnmapSubwindows(
    Display *display,
    Window window)
{
    X11WasmResource *parentPtr = BrowserWindowResourceOrError(&display,
	    window, X11_WASM_XREQ_UNMAP_SUBWINDOWS);
    X11WasmResource *childPtr;

    if (parentPtr == NULL) {
	return Success;
    }
    for (childPtr = parentPtr->firstChildPtr; childPtr != NULL; ) {
	X11WasmResource *nextPtr = childPtr->nextSiblingPtr;

	if (childPtr->type == X11_WASM_RESOURCE_WINDOW) {
	    (void)BrowserUnmapWindowResource(childPtr, False);
	}
	childPtr = nextPtr;
    }
    return Success;
}

int
XMoveWindow(
    Display *display,
    Window window,
    int x,
    int y)
{
    XWindowChanges changes;
    changes.x = x;
    changes.y = y;
    return XConfigureWindow(display, window, CWX | CWY, &changes);
}

int
XResizeWindow(
    Display *display,
    Window window,
    unsigned int width,
    unsigned int height)
{
    XWindowChanges changes;
    changes.width = (int)width;
    changes.height = (int)height;
    return XConfigureWindow(display, window, CWWidth | CWHeight, &changes);
}

int
XMoveResizeWindow(
    Display *display,
    Window window,
    int x,
    int y,
    unsigned int width,
    unsigned int height)
{
    XWindowChanges changes;
    changes.x = x;
    changes.y = y;
    changes.width = (int)width;
    changes.height = (int)height;
    return XConfigureWindow(display, window, CWX | CWY | CWWidth | CWHeight,
	    &changes);
}

static int
BrowserConfigureWindow(
    Display *display,
    Window window,
    unsigned int valueMask,
    XWindowChanges *changes,
    int *badMatch)
{
    X11WasmResource *resourcePtr = BrowserWindowResourceOrError(&display,
	    window, X11_WASM_XREQ_CONFIGURE_WINDOW);
    X11WasmResource *visibilityRootPtr;
    BrowserVisibilitySnapshot visibilitySnapshot;
    X11WasmResource *oldSiblingPtr;
    int geometryChanged;
    int sizeChanged;
    unsigned int oldWidth;
    unsigned int oldHeight;
    XWindowChanges effectiveChanges;

    if (resourcePtr == NULL) {
	return Success;
    }
    if (!BrowserValidateConfigureWindowValues(&display, resourcePtr,
	    valueMask, changes, X11_WASM_XREQ_CONFIGURE_WINDOW, badMatch)) {
	return Success;
    }
    if (BrowserIsRoot(resourcePtr)) {
	return Success;
    }
    if (changes == NULL) {
	return Success;
    }
    visibilityRootPtr = BrowserWindowParentResource(resourcePtr);
    if (visibilityRootPtr == NULL) {
	visibilityRootPtr = resourcePtr;
    }
    if (BrowserWindowSubstructureIsRedirected(display, resourcePtr)) {
	(void)BrowserQueueConfigureRequest(resourcePtr, valueMask, changes);
	return Success;
    }
    BrowserCaptureVisibilitySnapshot(visibilityRootPtr, &visibilitySnapshot);
    if (BrowserWindowResizeIsRedirected(display, resourcePtr, valueMask, changes)) {
	effectiveChanges = *changes;
	(void)BrowserQueueResizeRequest(resourcePtr, valueMask, changes);
	if (valueMask & CWWidth) {
	    effectiveChanges.width = (int)resourcePtr->width;
	}
	if (valueMask & CWHeight) {
	    effectiveChanges.height = (int)resourcePtr->height;
	}
	changes = &effectiveChanges;
    }
    int oldOriginX = resourcePtr->x + (int)resourcePtr->borderWidth;
    int oldOriginY = resourcePtr->y + (int)resourcePtr->borderWidth;
    oldWidth = resourcePtr->width;
    oldHeight = resourcePtr->height;
    sizeChanged = ((valueMask & CWWidth)
	    && (resourcePtr->width != (unsigned int)changes->width))
	    || ((valueMask & CWHeight)
	    && (resourcePtr->height != (unsigned int)changes->height));
    geometryChanged = sizeChanged
	    || ((valueMask & CWX) && (resourcePtr->x != changes->x))
	    || ((valueMask & CWY) && (resourcePtr->y != changes->y))
	    || ((valueMask & CWBorderWidth)
		    && (resourcePtr->borderWidth != (unsigned int)changes->border_width));
    oldSiblingPtr = resourcePtr->prevSiblingPtr;
    if (valueMask & CWX) resourcePtr->x = changes->x;
    if (valueMask & CWY) resourcePtr->y = changes->y;
    if (valueMask & CWWidth) resourcePtr->width = (unsigned int)changes->width;
    if (valueMask & CWHeight) resourcePtr->height = (unsigned int)changes->height;
    if (valueMask & CWBorderWidth) {
	resourcePtr->borderWidth = (unsigned int)changes->border_width;
    }
    if (valueMask & (CWSibling | CWStackMode)) {
	BrowserRestackWindow(resourcePtr, valueMask, changes);
    }
    int canvasStatus = X11WasmJsConfigureWindow(BrowserJsXId(window), resourcePtr->x,
	    resourcePtr->y, resourcePtr->width, resourcePtr->height,
	    resourcePtr->borderWidth, valueMask);
    if (geometryChanged || (oldSiblingPtr != resourcePtr->prevSiblingPtr)) {
	Window above = resourcePtr->prevSiblingPtr != NULL
		? (Window)resourcePtr->prevSiblingPtr->id : None;
	(void)BrowserQueueConfigureNotify(resourcePtr, above);
    }
    if (sizeChanged) {
        Region saved = resourcePtr->backingValid;
        if (saved) {
            int gravity = resourcePtr->atts.bit_gravity;
            if (gravity == ForgetGravity || canvasStatus < 0) {
                XDestroyRegion(saved);
                resourcePtr->backingValid = NULL;
            } else {
                int dx = gravity == StaticGravity ? oldOriginX - resourcePtr->x - (int)resourcePtr->borderWidth :
                        BrowserWinGravityHorizontalOffset(gravity, (int)resourcePtr->width - (int)oldWidth);
                int dy = gravity == StaticGravity ? oldOriginY - resourcePtr->y - (int)resourcePtr->borderWidth :
                        BrowserWinGravityVerticalOffset(gravity, (int)resourcePtr->height - (int)oldHeight);
                XOffsetRegion(saved, dx, dy);
            }
        }
	BrowserApplyChildWinGravity(resourcePtr, oldWidth, oldHeight,
		resourcePtr->x + (int)resourcePtr->borderWidth - oldOriginX,
		resourcePtr->y + (int)resourcePtr->borderWidth - oldOriginY);
    } else if (geometryChanged) {
        BrowserSyncWindowShapeTree(resourcePtr);
    }
    BrowserRefreshVisibilityTree(visibilityRootPtr);
    BrowserQueueNewlyVisibleExposes(visibilityRootPtr, &visibilitySnapshot,
	    (Window)resourcePtr->id);
    BrowserFreeVisibilitySnapshot(&visibilitySnapshot);
    if (sizeChanged && !resourcePtr->backingValid && resourcePtr->c_class != InputOnly) {
	(void)BrowserQueueExpose(resourcePtr, 0, 0, resourcePtr->width,
		resourcePtr->height);
    }
    (void)BrowserQueuePointerCrossingEvents(x11wasm_browserDisplay.pointerState,
	    x11wasm_browserDisplay.pointerX, x11wasm_browserDisplay.pointerY, CurrentTime);
    return Success;
}

int
XConfigureWindow(
    Display *display,
    Window window,
    unsigned int valueMask,
    XWindowChanges *changes)
{
    return BrowserConfigureWindow(display, window, valueMask, changes, NULL);
}

int
XRestackWindows(
    Display *display,
    Window *windows,
    int nwindows)
{
    XWindowChanges changes;
    int i;

    if ((nwindows < 2) || (windows == NULL)) {
	return Success;
    }
    memset(&changes, 0, sizeof(changes));
    changes.stack_mode = Below;
    for (i = 1; i < nwindows; i++) {
	changes.sibling = windows[i - 1];
	(void)XConfigureWindow(display, windows[i], CWSibling | CWStackMode,
		&changes);
    }
    return Success;
}

int
BrowserScreenOrError(
    Display *display,
    int screen,
    int requestCode)
{
    if ((screen < 0) || (screen >= ScreenCount(display))) {
	(void)BrowserReportXError(display, BadValue, (XID)screen,
		requestCode, 0);
	return 0;
    }
    return 1;
}

Status
XReconfigureWMWindow(
    Display *display,
    Window window,
    int screen,
    unsigned int valueMask,
    XWindowChanges *changes)
{
    int badMatch = 0;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (!BrowserScreenOrError(display, screen,
	    X11_WASM_XREQ_CONFIGURE_WINDOW)) {
	return False;
    }
    (void)BrowserConfigureWindow(display, window, valueMask, changes,
	    (valueMask & CWStackMode) ? &badMatch : NULL);
    if (badMatch) {
	Window root = RootWindow(display, screen);
	XEvent event = {0};
	XConfigureRequestEvent *request = &event.xconfigurerequest;
	request->type = ConfigureRequest;
	request->parent = root;
	request->window = window;
	request->value_mask = valueMask;
	if (valueMask & CWX) request->x = changes->x;
	if (valueMask & CWY) request->y = changes->y;
	if (valueMask & CWWidth) request->width = changes->width;
	if (valueMask & CWHeight) request->height = changes->height;
	if (valueMask & CWBorderWidth) request->border_width = changes->border_width;
	if (valueMask & CWSibling) request->above = changes->sibling;
	request->detail = changes->stack_mode;
	return XSendEvent(display, root, False,
		SubstructureRedirectMask | SubstructureNotifyMask, &event);
    }
    return True;
}

int
XGetWindowAttributes(
    Display *display,
    Window window,
    XWindowAttributes *attributes)
{
    X11WasmResource *resourcePtr;

    if (attributes == NULL) {
	return False;
    }
    memset(attributes, 0, sizeof(XWindowAttributes));
    resourcePtr = BrowserWindowResourceOrError(&display, window,
	    X11_WASM_XREQ_GET_WINDOW_ATTRIBUTES);
    if (resourcePtr == NULL) {
	return False;
    }
    attributes->x = resourcePtr->x;
    attributes->y = resourcePtr->y;
    attributes->width = (int)resourcePtr->width;
    attributes->height = (int)resourcePtr->height;
    attributes->border_width = (int)resourcePtr->borderWidth;
    attributes->depth = (int)resourcePtr->depth;
    attributes->visual = resourcePtr->visual;
    attributes->root = RootWindow(display, resourcePtr->screen);
    attributes->c_class = resourcePtr->c_class;
    attributes->bit_gravity = resourcePtr->atts.bit_gravity;
    attributes->win_gravity = resourcePtr->atts.win_gravity;
    attributes->backing_store = resourcePtr->atts.backing_store;
    attributes->backing_planes = resourcePtr->atts.backing_planes;
    attributes->backing_pixel = resourcePtr->atts.backing_pixel;
    attributes->save_under = resourcePtr->atts.save_under;
    attributes->colormap = (resourcePtr->c_class == InputOnly) ? None
	    : resourcePtr->atts.colormap;
    attributes->map_installed = attributes->colormap == *BrowserScreenInstalledColormap(resourcePtr->screen);
    attributes->map_state = BrowserResourceIsVisible(resourcePtr) ? IsViewable
	    : (resourcePtr->mapped ? IsUnviewable : IsUnmapped);
    attributes->all_event_masks = resourcePtr->atts.event_mask;
    attributes->your_event_mask = BrowserClientMask(resourcePtr, BrowserClientForDisplay(display));
    attributes->do_not_propagate_mask =
	    resourcePtr->atts.do_not_propagate_mask;
    attributes->override_redirect = resourcePtr->atts.override_redirect;
    attributes->screen = ScreenOfDisplay(display, resourcePtr->screen);
    return True;
}

Status
XGetGeometry(
    Display *display,
    Drawable drawable,
    Window *rootReturn,
    int *xReturn,
    int *yReturn,
    unsigned int *widthReturn,
    unsigned int *heightReturn,
    unsigned int *borderWidthReturn,
    unsigned int *depthReturn)
{
    X11WasmResource *resourcePtr;

    if (rootReturn != NULL) {
	*rootReturn = None;
    }
    if (xReturn != NULL) *xReturn = 0;
    if (yReturn != NULL) *yReturn = 0;
    if (widthReturn != NULL) *widthReturn = 0;
    if (heightReturn != NULL) *heightReturn = 0;
    if (borderWidthReturn != NULL) *borderWidthReturn = 0;
    if (depthReturn != NULL) *depthReturn = 0;

    resourcePtr = BrowserDrawableResourceOrError(&display, drawable,
	    X11_WASM_XREQ_GET_GEOMETRY);
    if (resourcePtr == NULL) {
	return False;
    }
    if (rootReturn != NULL) *rootReturn = RootWindow(display, resourcePtr->screen);
    if (xReturn != NULL) *xReturn = resourcePtr->x;
    if (yReturn != NULL) *yReturn = resourcePtr->y;
    if (widthReturn != NULL) *widthReturn = resourcePtr->width;
    if (heightReturn != NULL) *heightReturn = resourcePtr->height;
    if (borderWidthReturn != NULL) *borderWidthReturn = resourcePtr->borderWidth;
    if (depthReturn != NULL) *depthReturn = resourcePtr->depth;
    return True;
}

Bool
XTranslateCoordinates(
    Display *display,
    Window source,
    Window destination,
    int sourceX,
    int sourceY,
    int *destXReturn,
    int *destYReturn,
    Window *childReturn)
{
    X11WasmResource *resourcePtr;
    X11WasmResource *childPtr = NULL;
    int destX = sourceX;
    int destY = sourceY;

    if (destXReturn != NULL) *destXReturn = 0;
    if (destYReturn != NULL) *destYReturn = 0;
    if (childReturn != NULL) *childReturn = None;

    X11WasmResource *sourcePtr = BrowserWindowResourceOrError(&display, source,
            X11_WASM_XREQ_TRANSLATE_COORDINATES);
    if (sourcePtr == NULL) {
	return False;
    }
    resourcePtr = BrowserWindowResourceOrError(&display, destination,
	    X11_WASM_XREQ_TRANSLATE_COORDINATES);
    if (resourcePtr == NULL || resourcePtr->screen != sourcePtr->screen) {
	return False;
    }
    BrowserTranslateWindowCoordinates(source, destination, sourceX, sourceY,
	    &destX, &destY);
    childPtr = BrowserFindTopVisibleChildAt(resourcePtr, destX, destY);
    if (destXReturn != NULL) *destXReturn = destX;
    if (destYReturn != NULL) *destYReturn = destY;
    if (childReturn != NULL) {
	*childReturn = (childPtr != NULL) ? (Window)childPtr->id : None;
    }
    return True;
}

Status
XQueryTree(
    Display *display,
    Window window,
    Window *rootReturn,
    Window *parentReturn,
    Window **childrenReturn,
    unsigned int *nchildrenReturn)
{
    X11WasmResource *resourcePtr;
    X11WasmResource *childPtr;
    Window *children = NULL;
    unsigned int count = 0;
    unsigned int index = 0;

    resourcePtr = BrowserWindowResourceOrError(&display, window,
	    X11_WASM_XREQ_QUERY_TREE);
    if (resourcePtr == NULL) {
	if (childrenReturn != NULL) *childrenReturn = NULL;
	if (nchildrenReturn != NULL) *nchildrenReturn = 0;
	return False;
    }
    for (childPtr = resourcePtr->firstChildPtr; childPtr != NULL;
	    childPtr = childPtr->nextSiblingPtr) {
	if (childPtr->type == X11_WASM_RESOURCE_WINDOW) {
	    count++;
	}
    }
    if (count > 0) {
	children = (Window *)ckalloc(sizeof(Window) * count);
	for (childPtr = resourcePtr->firstChildPtr; childPtr != NULL;
		childPtr = childPtr->nextSiblingPtr) {
	    if (childPtr->type == X11_WASM_RESOURCE_WINDOW) {
		children[index++] = (Window)childPtr->id;
	    }
	}
    }
    if (rootReturn != NULL) *rootReturn = RootWindow(display, resourcePtr->screen);
    if (parentReturn != NULL) {
	*parentReturn = resourcePtr->parent;
    }
    if (childrenReturn != NULL) {
	*childrenReturn = children;
    } else if (children != NULL) {
	ckfree(children);
    }
    if (nchildrenReturn != NULL) *nchildrenReturn = count;
    return True;
}

static Display *
BrowserAccessorDisplay(
    Display *display)
{
    return (display != NULL) ? display : X11WasmGetDisplay(NULL);
}

static Screen *
BrowserAccessorScreen(
    Display *display,
    int screen)
{
    display = BrowserAccessorDisplay(display);
    if ((display == NULL) || (screen < 0) || (screen >= ScreenCount(display))) {
	return NULL;
    }
    return ScreenOfDisplay(display, screen);
}

static Screen *
BrowserAccessorDefaultScreen(
    Display *display)
{
    display = BrowserAccessorDisplay(display);
    if (display == NULL) {
	return NULL;
    }
    return BrowserAccessorScreen(display, DefaultScreen(display));
}

Window
XRootWindow(
    Display *display,
    int screen)
{
    Screen *screenPtr = BrowserAccessorScreen(display, screen);

    return (screenPtr != NULL) ? RootWindowOfScreen(screenPtr) : None;
}

int
XConnectionNumber(
    Display *display)
{
    display = BrowserAccessorDisplay(display);
    return (display != NULL) ? ConnectionNumber(display) : -1;
}

int
XDefaultScreen(
    Display *display)
{
    display = BrowserAccessorDisplay(display);
    return (display != NULL) ? DefaultScreen(display) : 0;
}

Window
XDefaultRootWindow(
    Display *display)
{
    Screen *screenPtr = BrowserAccessorDefaultScreen(display);

    return (screenPtr != NULL) ? RootWindowOfScreen(screenPtr) : None;
}

Visual *
XDefaultVisual(
    Display *display,
    int screen)
{
    Screen *screenPtr = BrowserAccessorScreen(display, screen);

    return (screenPtr != NULL) ? DefaultVisualOfScreen(screenPtr) : NULL;
}

GC
XDefaultGC(
    Display *display,
    int screen)
{
    Screen *screenPtr = BrowserAccessorScreen(display, screen);

    return (screenPtr != NULL) ? DefaultGCOfScreen(screenPtr) : NULL;
}

unsigned long
XBlackPixel(
    Display *display,
    int screen)
{
    Screen *screenPtr = BrowserAccessorScreen(display, screen);

    return (screenPtr != NULL) ? BlackPixelOfScreen(screenPtr) : 0UL;
}

unsigned long
XWhitePixel(
    Display *display,
    int screen)
{
    Screen *screenPtr = BrowserAccessorScreen(display, screen);

    return (screenPtr != NULL) ? WhitePixelOfScreen(screenPtr) : 0UL;
}

int
XQLength(
    Display *display)
{
    display = BrowserAccessorDisplay(display);
    return (display != NULL) ? QLength(display) : 0;
}

int
XDisplayWidth(
    Display *display,
    int screen)
{
    Screen *screenPtr = BrowserAccessorScreen(display, screen);

    return (screenPtr != NULL) ? WidthOfScreen(screenPtr) : 0;
}

int
XDisplayHeight(
    Display *display,
    int screen)
{
    Screen *screenPtr = BrowserAccessorScreen(display, screen);

    return (screenPtr != NULL) ? HeightOfScreen(screenPtr) : 0;
}

int
XDisplayWidthMM(
    Display *display,
    int screen)
{
    Screen *screenPtr = BrowserAccessorScreen(display, screen);

    return (screenPtr != NULL) ? WidthMMOfScreen(screenPtr) : 0;
}

int
XDisplayHeightMM(
    Display *display,
    int screen)
{
    Screen *screenPtr = BrowserAccessorScreen(display, screen);

    return (screenPtr != NULL) ? HeightMMOfScreen(screenPtr) : 0;
}

int
XDisplayPlanes(
    Display *display,
    int screen)
{
    Screen *screenPtr = BrowserAccessorScreen(display, screen);

    return (screenPtr != NULL) ? PlanesOfScreen(screenPtr) : 0;
}

int
XDisplayCells(
    Display *display,
    int screen)
{
    Screen *screenPtr = BrowserAccessorScreen(display, screen);

    return ((screenPtr != NULL) && (DefaultVisualOfScreen(screenPtr) != NULL))
	    ? CellsOfScreen(screenPtr) : 0;
}

int
XScreenCount(
    Display *display)
{
    display = BrowserAccessorDisplay(display);
    return (display != NULL) ? ScreenCount(display) : 0;
}

char *
XServerVendor(
    Display *display)
{
    display = BrowserAccessorDisplay(display);
    return (display != NULL) ? ServerVendor(display) : NULL;
}

int
XProtocolVersion(
    Display *display)
{
    display = BrowserAccessorDisplay(display);
    return (display != NULL) ? ProtocolVersion(display) : 0;
}

int
XProtocolRevision(
    Display *display)
{
    display = BrowserAccessorDisplay(display);
    return (display != NULL) ? ProtocolRevision(display) : 0;
}

int
XVendorRelease(
    Display *display)
{
    display = BrowserAccessorDisplay(display);
    return (display != NULL) ? VendorRelease(display) : 0;
}

char *
XDisplayString(
    Display *display)
{
    display = BrowserAccessorDisplay(display);
    return (display != NULL) ? DisplayString(display) : NULL;
}

int
XDefaultDepth(
    Display *display,
    int screen)
{
    Screen *screenPtr = BrowserAccessorScreen(display, screen);

    return (screenPtr != NULL) ? DefaultDepthOfScreen(screenPtr) : 0;
}

Colormap
XDefaultColormap(
    Display *display,
    int screen)
{
    Screen *screenPtr = BrowserAccessorScreen(display, screen);

    return (screenPtr != NULL) ? DefaultColormapOfScreen(screenPtr) : None;
}

int
XBitmapUnit(
    Display *display)
{
    display = BrowserAccessorDisplay(display);
    return (display != NULL) ? BitmapUnit(display) : 0;
}

int
XBitmapBitOrder(
    Display *display)
{
    display = BrowserAccessorDisplay(display);
    return (display != NULL) ? BitmapBitOrder(display) : 0;
}

int
XBitmapPad(
    Display *display)
{
    display = BrowserAccessorDisplay(display);
    return (display != NULL) ? BitmapPad(display) : 0;
}

int
XImageByteOrder(
    Display *display)
{
    display = BrowserAccessorDisplay(display);
    return (display != NULL) ? ImageByteOrder(display) : 0;
}

long
XMaxRequestSize(
    Display *display)
{
    display = BrowserAccessorDisplay(display);
    return (display != NULL) ? (long)display->max_request_size : 0L;
}

long
XExtendedMaxRequestSize(
    Display *display)
{
    display = BrowserAccessorDisplay(display);
    return (display != NULL) ? X11_WASM_EXTENDED_MAX_REQUEST_SIZE : 0L;
}

unsigned long
XDisplayMotionBufferSize(
    Display *display)
{
    display = BrowserAccessorDisplay(display);
    return (display != NULL) ? display->motion_buffer : 0UL;
}

unsigned long
XAllPlanes(void)
{
    return AllPlanes;
}

unsigned long
XNextRequest(
    Display *display)
{
    display = BrowserAccessorDisplay(display);
    return (display != NULL) ? NextRequest(display) : 0UL;
}

unsigned long
XLastKnownRequestProcessed(
    Display *display)
{
    display = BrowserAccessorDisplay(display);
    return (display != NULL) ? LastKnownRequestProcessed(display) : 0UL;
}

Screen *
XScreenOfDisplay(
    Display *display,
    int screen)
{
    return BrowserAccessorScreen(display, screen);
}

Screen *
XDefaultScreenOfDisplay(
    Display *display)
{
    return BrowserAccessorDefaultScreen(display);
}

Display *
XDisplayOfScreen(
    Screen *screen)
{
    return (screen != NULL) ? DisplayOfScreen(screen) : NULL;
}

Window
XRootWindowOfScreen(
    Screen *screen)
{
    return (screen != NULL) ? RootWindowOfScreen(screen) : None;
}

unsigned long
XBlackPixelOfScreen(
    Screen *screen)
{
    return (screen != NULL) ? BlackPixelOfScreen(screen) : 0UL;
}

unsigned long
XWhitePixelOfScreen(
    Screen *screen)
{
    return (screen != NULL) ? WhitePixelOfScreen(screen) : 0UL;
}

Colormap
XDefaultColormapOfScreen(
    Screen *screen)
{
    return (screen != NULL) ? DefaultColormapOfScreen(screen) : None;
}

int
XDefaultDepthOfScreen(
    Screen *screen)
{
    return (screen != NULL) ? DefaultDepthOfScreen(screen) : 0;
}

GC
XDefaultGCOfScreen(
    Screen *screen)
{
    return (screen != NULL) ? DefaultGCOfScreen(screen) : NULL;
}

Visual *
XDefaultVisualOfScreen(
    Screen *screen)
{
    return (screen != NULL) ? DefaultVisualOfScreen(screen) : NULL;
}

int
XWidthOfScreen(
    Screen *screen)
{
    return (screen != NULL) ? WidthOfScreen(screen) : 0;
}

int
XHeightOfScreen(
    Screen *screen)
{
    return (screen != NULL) ? HeightOfScreen(screen) : 0;
}

int
XWidthMMOfScreen(
    Screen *screen)
{
    return (screen != NULL) ? WidthMMOfScreen(screen) : 0;
}

int
XHeightMMOfScreen(
    Screen *screen)
{
    return (screen != NULL) ? HeightMMOfScreen(screen) : 0;
}

int
XPlanesOfScreen(
    Screen *screen)
{
    return (screen != NULL) ? PlanesOfScreen(screen) : 0;
}

int
XCellsOfScreen(
    Screen *screen)
{
    return ((screen != NULL) && (DefaultVisualOfScreen(screen) != NULL))
	    ? CellsOfScreen(screen) : 0;
}

int
XMinCmapsOfScreen(
    Screen *screen)
{
    return (screen != NULL) ? MinCmapsOfScreen(screen) : 0;
}

int
XMaxCmapsOfScreen(
    Screen *screen)
{
    return (screen != NULL) ? MaxCmapsOfScreen(screen) : 0;
}

Bool
XDoesSaveUnders(
    Screen *screen)
{
    return (screen != NULL) ? DoesSaveUnders(screen) : False;
}

int
XDoesBackingStore(
    Screen *screen)
{
    return (screen != NULL) ? DoesBackingStore(screen) : NotUseful;
}

long
XEventMaskOfScreen(
    Screen *screen)
{
    return (screen != NULL) ? EventMaskOfScreen(screen) : 0L;
}

int
XScreenNumberOfScreen(
    Screen *screen)
{
    Display *display;
    int i;

    if (screen == NULL) {
	return -1;
    }
    display = DisplayOfScreen(screen);
    if (display == NULL) {
	return -1;
    }
    for (i = 0; i < ScreenCount(display); i++) {
	if (ScreenOfDisplay(display, i) == screen) {
	    return i;
	}
    }
    return -1;
}

Status
XInitThreads(void)
{
    BrowserInitDisplay();
    x11wasm_browserDisplay.threadsInitialized = 1;
    return True;
}

Status
XFreeThreads(void)
{
    BrowserInitDisplay();
    x11wasm_browserDisplay.threadsInitialized = 0;
    for (BrowserClient *c = &x11wasm_primaryClient; c; c = c->next) c->lockDepth = 0;
    return True;
}

void
XLockDisplay(
    Display *display)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserClient *client = BrowserClientForDisplay(display);
    if (client) client->lockDepth++;
}

void
XUnlockDisplay(
    Display *display)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserClient *client = BrowserClientForDisplay(display);
    if (client && client->lockDepth > 0) client->lockDepth--;
}

Bool
XSupportsLocale(void)
{
    return True;
}

Pixmap
XCreatePixmap(
    Display *display,
    Drawable drawable,
    unsigned int width,
    unsigned int height,
    unsigned int depth)
{
    X11WasmResource *drawablePtr;
    X11WasmResource *resourcePtr;

    drawablePtr = BrowserDrawableResourceOrError(&display, drawable,
	    X11_WASM_XREQ_CREATE_PIXMAP);
    if (drawablePtr == NULL) {
	return None;
    }
    if (!BrowserValidateCard16(&display, (long)width, 0,
	    X11_WASM_XREQ_CREATE_PIXMAP)) {
	return None;
    }
    if (!BrowserValidateCard16(&display, (long)height, 0,
	    X11_WASM_XREQ_CREATE_PIXMAP)) {
	return None;
    }
    Screen *screen = ScreenOfDisplay(display, drawablePtr->screen);
    int supported = False;
    for (int i = 0; i < screen->ndepths; i++)
        if ((unsigned)screen->depths[i].depth == depth) supported = True;
    if (!BrowserValueOrError(&display, depth, supported, X11_WASM_XREQ_CREATE_PIXMAP))
        return None;
    resourcePtr = X11WasmCreateResource(display, X11_WASM_RESOURCE_PIXMAP);
    resourcePtr->screen = drawablePtr->screen;
    resourcePtr->width = width;
    resourcePtr->height = height;
    resourcePtr->depth = depth;
    resourcePtr->atts.colormap = (drawablePtr->atts.colormap != None)
	    ? drawablePtr->atts.colormap : screen->cmap;
    (void)X11WasmJsCreatePixmap(BrowserJsXId(resourcePtr->id),
	    BrowserJsXId(drawable), width, height, depth);
    return (Pixmap)resourcePtr->id;
}

static void
DestroyReferencedResource(X11WasmResource *resource)
{
    if (resource->type == X11_WASM_RESOURCE_PIXMAP)
        (void)X11WasmJsDestroyResource(BrowserJsXId(resource->id));
    X11WasmDeleteResource(resource->id);
}

void
BrowserReplaceGCReference(X11WasmResource **slot, X11WasmResource *resource)
{
    X11WasmResource *previous = *slot;
    if (previous == resource) return;
    if (resource) resource->referenceCount++;
    *slot = resource;
    if (previous && --previous->referenceCount == 0 && previous->clientReleased)
        DestroyReferencedResource(previous);
}

void
BrowserReleaseGCResources(GC gc)
{
    X11WasmGC *state = (X11WasmGC *)gc;
    BrowserReplaceGCReference(&state->tile, NULL);
    BrowserReplaceGCReference(&state->stipple, NULL);
    BrowserReplaceGCReference(&state->clipMask, NULL);
    BrowserReplaceGCReference(&state->font, NULL);
}

void
BrowserFreeReferencedResource(X11WasmResource *resource)
{
    if (!resource->referenceCount) {
        DestroyReferencedResource(resource);
        return;
    }
    /* The client may immediately reuse this XID. Keep the old resource
     * under a server-only name until the last GC releases it. */
    XID privateId = X11WasmAllocXId(NULL);
    if (resource->type == X11_WASM_RESOURCE_PIXMAP)
        (void)X11WasmJsRenamePixmap(BrowserJsXId(resource->id), BrowserJsXId(privateId));
    resource->id = privateId;
    resource->clientReleased = 1;
    resource->clientSerial = 0;
    resource->temporary = resource->retained = 0;
}

int
XFreePixmap(
    Display *display,
    Pixmap pixmap)
{
    X11WasmResource *resource = BrowserPixmapResourceOrError(&display, pixmap,
            X11_WASM_XREQ_FREE_PIXMAP);
    if (resource) BrowserFreeReferencedResource(resource);
    return Success;
}

Colormap
XCreateColormap(
    Display *display,
    Window window,
    Visual *visual,
    int alloc)
{
    X11WasmResource *parent = BrowserWindowResourceOrError(&display, window,
            X11_WASM_XREQ_CREATE_COLORMAP);
    if (!parent) return None;
    if (alloc != AllocNone && alloc != AllocAll) {
        BrowserReportXError(display, BadValue, alloc, X11_WASM_XREQ_CREATE_COLORMAP, 0);
        return None;
    }
    Screen *screen = ScreenOfDisplay(display, parent->screen);
    int depth;
    visual = visual ? BrowserFindVisual(screen, visual->visualid, &depth) :
            BrowserFindVisual(screen, screen->root_visual->visualid, &depth);
    if (!visual || (alloc == AllocAll && !(visual->class & 1))) {
        BrowserReportXError(display, BadMatch, window, X11_WASM_XREQ_CREATE_COLORMAP, 0);
        return None;
    }
    X11WasmResource *map = X11WasmCreateResource(display, X11_WASM_RESOURCE_COLORMAP);
    map->screen = parent->screen;
    map->visual = visual;
    map->depth = depth;
    if (alloc == AllocAll) BrowserInitColormapCells(map, map->clientSerial);
    return map->id;
}

Colormap
XCopyColormapAndFree(Display *display, Colormap colormap)
{
    if (!BrowserColormapOrError(&display, colormap, X11_WASM_XREQ_COPY_COLORMAP_AND_FREE, 0))
        return None;
    X11WasmResource *source = BrowserColormapResource(colormap);
    Colormap copy = XCreateColormap(display, RootWindow(display, source->screen), source->visual, AllocNone);
    if (copy) {
        BrowserMoveColormapColors(source, BrowserColormapResource(copy), BrowserClientForDisplay(display)->id);
        if (display->cms.copy) display->cms.copy(display, colormap, copy);
    }
    return copy;
}

int
XFreeColormap(
    Display *display,
    Colormap colormap)
{
    if (!BrowserColormapOrError(&display, colormap,
	    X11_WASM_XREQ_FREE_COLORMAP, 0)) {
	return Success;
    }
    int index = BrowserColormapScreen(colormap);
    if (index >= 0 && colormap == DefaultColormap(display, index)) {
	return Success;
    }
    X11WasmDeleteResource(colormap);
    return Success;
}

static void
BrowserInstallScreenColormap(Colormap colormap)
{
    int screen = BrowserColormapScreen(colormap);
    if (screen < 0) return;
    Colormap *installed = BrowserScreenInstalledColormap(screen);
    Colormap old = *installed;
    X11WasmResource *oldPtr, *newPtr;

    if (old == colormap) {
	return;
    }
    *installed = colormap;
    oldPtr = BrowserColormapResource(old);
    newPtr = BrowserColormapResource(colormap);
    if (oldPtr != NULL) oldPtr->colormapInstalled = 0;
    if (newPtr != NULL) newPtr->colormapInstalled = 1;
    BrowserNotifyColormapInstallState(old, ColormapUninstalled);
    BrowserNotifyColormapInstallState(colormap, ColormapInstalled);
}

void
BrowserReleaseColormap(Colormap colormap)
{
    X11WasmResource *windowPtr;

    for (BrowserClient *client = &x11wasm_primaryClient; client; client = client->next) {
        Display *dpy = client->display;
        if (dpy && dpy->cms.release) dpy->cms.release(dpy, colormap);
    }

    int screen = BrowserColormapScreen(colormap);
    if (screen >= 0 && *BrowserScreenInstalledColormap(screen) == colormap) {
	BrowserInstallScreenColormap(DefaultColormap(&x11wasm_browserDisplay.display, screen));
    }
    for (windowPtr = x11wasm_browserDisplay.resourceList; windowPtr != NULL;
	    windowPtr = windowPtr->nextPtr) {
	if (windowPtr->type == X11_WASM_RESOURCE_WINDOW
		&& windowPtr->atts.colormap == colormap) {
	    windowPtr->atts.colormap = None;
	    BrowserSyncWindowColormap(windowPtr);
	    BrowserNotifyWindowColormap(windowPtr, colormap);
	}
    }
}

int
XInstallColormap(Display *display, Colormap colormap)
{
    if (BrowserColormapOrError(&display, colormap, X11_WASM_XREQ_INSTALL_COLORMAP, 0)) {
	BrowserInstallScreenColormap(colormap);
    }
    return Success;
}

int
XUninstallColormap(Display *display, Colormap colormap)
{
    int screen = BrowserColormapScreen(colormap);
    if (BrowserColormapOrError(&display, colormap, X11_WASM_XREQ_UNINSTALL_COLORMAP, 0)
            && screen >= 0 && *BrowserScreenInstalledColormap(screen) == colormap) {
        BrowserInstallScreenColormap(DefaultColormap(display, screen));
    }
    return Success;
}

Colormap *
XListInstalledColormaps(Display *display, Window window, int *countReturn)
{
    Colormap *colormaps;

    X11WasmResource *windowPtr = BrowserWindowResourceOrError(&display, window,
            X11_WASM_XREQ_LIST_INSTALLED_COLORMAPS);
    if (!windowPtr) {
	if (countReturn != NULL) *countReturn = 0;
	return NULL;
    }
    colormaps = (Colormap *)ckalloc(sizeof(Colormap));
    colormaps[0] = *BrowserScreenInstalledColormap(windowPtr->screen);
    if (countReturn != NULL) *countReturn = 1;
    return colormaps;
}

GC
XCreateGC(
    Display *display,
    Drawable drawable,
    unsigned long valueMask,
    XGCValues *values)
{
    X11WasmResource *resourcePtr;
    GC gc;
    GContext gcontext;

    resourcePtr = BrowserDrawableResourceOrError(&display, drawable,
	    X11_WASM_XREQ_CREATE_GC);
    if (resourcePtr == NULL) {
	return NULL;
    }
    if (!BrowserGCValueMaskOrError(&display, valueMask,
	    X11_WASM_XREQ_CREATE_GC)) {
	return NULL;
    }
    if (!BrowserValidateGCValueEnums(&display, valueMask, values,
	    X11_WASM_XREQ_CREATE_GC)) {
	return NULL;
    }
    if (!BrowserValidateGCValueReferences(&display, valueMask, values,
	    resourcePtr->depth, resourcePtr->screen, X11_WASM_XREQ_CREATE_GC)) {
	return NULL;
    }
    X11WasmGC *state = ckalloc(sizeof(*state));
    BrowserInitGC(display, state);
    gc = &state->values;
    BrowserApplyGCValues(gc, valueMask, values);
    gcontext = (GContext)X11WasmAllocXId(display);
    BrowserRegisterGC(display, gc, gcontext, resourcePtr);
    (void)XNoOp(display);
    return gc;
}

int
XFreeGC(
    Display *display,
    GC gc)
{
    gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_FREE_GC);
    if (!gc) return Success;
    if (!BrowserDeleteRegisteredGC(gc)) {
	(void)BrowserReportXError(display, BadGC, (XID)(uintptr_t)gc,
		X11_WASM_XREQ_FREE_GC, 0);
	return Success;
    }
    return XNoOp(display);
}

void
XFlushGC(
    Display *display,
    GC gc)
{
    (void)display;
    (void)gc;
}

int
XChangeGC(
    Display *display,
    GC gc,
    unsigned long mask,
    XGCValues *values)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) == NULL) {
	return Success;
    }
    if (!BrowserGCValueMaskOrError(&display, mask,
	    X11_WASM_XREQ_CHANGE_GC)) {
	return Success;
    }
    if (!BrowserValidateGCValueEnums(&display, mask, values,
	    X11_WASM_XREQ_CHANGE_GC)) {
	return Success;
    }
    if (!BrowserValidateGCValueReferences(&display, mask, values,
	    BrowserGCDepth(gc), BrowserGCScreen(gc), X11_WASM_XREQ_CHANGE_GC)) {
	return Success;
    }
    BrowserApplyGCValues(gc, mask, values);
    return XNoOp(display);
}

int
XCopyGC(
    Display *display,
    GC src,
    unsigned long valuemask,
    GC dest)
{
    if ((src = BrowserGCOrError(&display, src, X11_WASM_XREQ_COPY_GC)) == NULL) {
	return Success;
    }
    if ((dest = BrowserGCOrError(&display, dest, X11_WASM_XREQ_COPY_GC)) == NULL) {
	return Success;
    }
    if (!BrowserGCValueMaskOrError(&display, valuemask,
	    X11_WASM_XREQ_COPY_GC)) {
	return Success;
    }
    if (!BrowserGCDepthsMatchOrError(&display, src, dest,
	    X11_WASM_XREQ_COPY_GC)) {
	return Success;
    }
    BrowserCopyGCComponents(src, dest, valuemask);
    return XNoOp(display);
}

int
XGetGCValues(
    Display *display,
    GC gc,
    unsigned long valuemask,
    XGCValues *valuesReturn)
{
    (void)display;
    if (!BrowserIsKnownGC(gc) || (valuesReturn == NULL)) {
	return False;
    }
    if (!BrowserGCGetValueMaskIsValid(valuemask)) {
	return False;
    }
    BrowserCopyGCValueFields(gc, valuesReturn, valuemask);
    return True;
}

int
XSetForeground(
    Display *display,
    GC gc,
    unsigned long foreground)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) != NULL) {
	gc->foreground = foreground;
	return XNoOp(display);
    }
    return Success;
}

int
XSetBackground(
    Display *display,
    GC gc,
    unsigned long background)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) != NULL) {
	gc->background = background;
	return XNoOp(display);
    }
    return Success;
}

int
XSetPlaneMask(
    Display *display,
    GC gc,
    unsigned long planeMask)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) != NULL) {
	gc->plane_mask = planeMask;
	return XNoOp(display);
    }
    return Success;
}

int
XSetState(
    Display *display,
    GC gc,
    unsigned long foreground,
    unsigned long background,
    int function,
    unsigned long planeMask)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) == NULL) {
	return Success;
    }
    if (BrowserValidateGCFunction(&display, function,
	    X11_WASM_XREQ_CHANGE_GC)) {
	gc->foreground = foreground;
	gc->background = background;
	gc->function = function;
	gc->plane_mask = planeMask;
	return XNoOp(display);
    }
    return Success;
}

int
XSetFont(
    Display *display,
    GC gc,
    Font font)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) == NULL) {
	return Success;
    }
    if (BrowserFontResourceOrError(&display, font,
	    X11_WASM_XREQ_CHANGE_GC) == NULL) {
	return Success;
    }
    BrowserApplyGCValues(gc, GCFont, &(XGCValues){ .font = font });
    return XNoOp(display);
}

int
XSetFunction(
    Display *display,
    GC gc,
    int function)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) == NULL) {
	return Success;
    }
    if (BrowserValidateGCFunction(&display, function,
	    X11_WASM_XREQ_CHANGE_GC)) {
	gc->function = function;
	return XNoOp(display);
    }
    return Success;
}

int
XSetGraphicsExposures(
    Display *display,
    GC gc,
    Bool graphicsExposures)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) == NULL) {
	return Success;
    }
    if (BrowserValidateGCBool(&display, graphicsExposures,
	    X11_WASM_XREQ_CHANGE_GC)) {
	gc->graphics_exposures = graphicsExposures;
	return XNoOp(display);
    }
    return Success;
}

int
XSetSubwindowMode(
    Display *display,
    GC gc,
    int subwindowMode)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) == NULL) {
	return Success;
    }
    if (BrowserValidateGCSubwindowMode(&display, subwindowMode,
	    X11_WASM_XREQ_CHANGE_GC)) {
	gc->subwindow_mode = subwindowMode;
	return XNoOp(display);
    }
    return Success;
}

int
XSetFillStyle(
    Display *display,
    GC gc,
    int fillStyle)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) == NULL) {
	return Success;
    }
    if (BrowserValidateGCFillStyle(&display, fillStyle,
	    X11_WASM_XREQ_CHANGE_GC)) {
	gc->fill_style = fillStyle;
	return XNoOp(display);
    }
    return Success;
}

int
XSetFillRule(
    Display *display,
    GC gc,
    int fillRule)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) == NULL) {
	return Success;
    }
    if (BrowserValidateGCFillRule(&display, fillRule,
	    X11_WASM_XREQ_CHANGE_GC)) {
	gc->fill_rule = fillRule;
	return XNoOp(display);
    }
    return Success;
}

int
XSetArcMode(
    Display *display,
    GC gc,
    int arcMode)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) == NULL) {
	return Success;
    }
    if (BrowserValidateGCArcMode(&display, arcMode,
	    X11_WASM_XREQ_CHANGE_GC)) {
	gc->arc_mode = arcMode;
	return XNoOp(display);
    }
    return Success;
}

int
XSetTile(
    Display *display,
    GC gc,
    Pixmap tile)
{
    XGCValues values = { .tile = tile };
    return XChangeGC(display, gc, GCTile, &values);
}

int
XSetStipple(Display *display, GC gc, Pixmap stipple)
{
    XGCValues values = { .stipple = stipple };
    return XChangeGC(display, gc, GCStipple, &values);
}

int
XSetClipMask(Display *display, GC gc, Pixmap pixmap)
{
    XGCValues values = { .clip_mask = pixmap };
    return XChangeGC(display, gc, GCClipMask, &values);
}

int XSetClipOrigin(Display *display, GC gc, int x, int y)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) != NULL) {
	gc->clip_x_origin = x;
	gc->clip_y_origin = y;
	return XNoOp(display);
    }
    return Success;
}
int XSetTSOrigin(Display *display, GC gc, int x, int y)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) != NULL) {
	gc->ts_x_origin = x;
	gc->ts_y_origin = y;
	return XNoOp(display);
    }
    return Success;
}

int
XSetLineAttributes(
    Display *display,
    GC gc,
    unsigned int lineWidth,
    int lineStyle,
    int capStyle,
    int joinStyle)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) == NULL) {
	return Success;
    }
    if (BrowserValidateCard16(&display, (long)lineWidth, 1,
	    X11_WASM_XREQ_CHANGE_GC)
	    && BrowserValidateGCLineStyle(&display, lineStyle,
		    X11_WASM_XREQ_CHANGE_GC)
	    && BrowserValidateGCCapStyle(&display, capStyle,
		    X11_WASM_XREQ_CHANGE_GC)
	    && BrowserValidateGCJoinStyle(&display, joinStyle,
		    X11_WASM_XREQ_CHANGE_GC)) {
	gc->line_width = (int)lineWidth;
	gc->line_style = lineStyle;
	gc->cap_style = capStyle;
	gc->join_style = joinStyle;
	return XNoOp(display);
    }
    return Success;
}

int
XSetDashes(
    Display *display,
    GC gc,
    int dashOffset,
    _Xconst char *dashList,
    int n)
{
    if (((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_SET_DASHES)) != NULL)
	    && BrowserValidateCard16(&display, (long)dashOffset, 1,
		    X11_WASM_XREQ_SET_DASHES)
	    && BrowserValidateGCDashList(&display, dashList, n,
		    X11_WASM_XREQ_SET_DASHES)) {
	gc->dash_offset = dashOffset;
	gc->dashes = dashList[0];
	BrowserSetGCDashes(gc, dashList, n);
	return XNoOp(display);
    }
    return Success;
}

int
XSetClipRectangles(
    Display *display,
    GC gc,
    int clipXOrigin,
    int clipYOrigin,
    XRectangle rectangles[],
    int n,
    int ordering)
{
    if ((gc = BrowserGCOrError(&display, gc,
	    X11_WASM_XREQ_SET_CLIP_RECTANGLES)) == NULL) {
	return Success;
    }
    if (!BrowserValidateGCClipRectangles(&display, rectangles, n, ordering,
	    X11_WASM_XREQ_SET_CLIP_RECTANGLES)) {
	return Success;
    }
    gc->clip_x_origin = clipXOrigin;
    gc->clip_y_origin = clipYOrigin;
    BrowserReplaceGCReference(&((X11WasmGC *)gc)->clipMask, NULL);
    gc->clip_mask = None;
    BrowserSetGCClipRects(gc, 1, rectangles, n);
    return XNoOp(display);
}

int
XSetRegion(
    Display *display,
    GC gc,
    Region region)
{
    X11WasmRegion *regionPtr = (X11WasmRegion *)region;

    if ((gc = BrowserGCOrError(&display, gc,
	    X11_WASM_XREQ_SET_CLIP_RECTANGLES)) == NULL) {
	return Success;
    }
    gc->clip_x_origin = 0;
    gc->clip_y_origin = 0;
    BrowserReplaceGCReference(&((X11WasmGC *)gc)->clipMask, NULL);
    gc->clip_mask = None;
    if ((regionPtr == NULL) || regionPtr->empty) {
	BrowserSetGCClipRects(gc, 1, NULL, 0);
	return XNoOp(display);
    }
    BrowserSetGCClipRects(gc, 1, regionPtr->rects, regionPtr->rectCount);
    return XNoOp(display);
}

Region
XCreateRegion(void)
{
    X11WasmRegion *regionPtr = (X11WasmRegion *)ckalloc(sizeof(X11WasmRegion));
    memset(regionPtr, 0, sizeof(X11WasmRegion));
    regionPtr->empty = 1;
    return (Region)regionPtr;
}

Region
XPolygonRegion(
    XPoint *points,
    int npoints,
    int fillRule)
{
    Region region = XCreateRegion();
    X11WasmRegion *regionPtr = (X11WasmRegion *)region;
    BrowserPolygonIntersection *intersections;
    XRectangle *rects = NULL;
    int rectCount = 0;
    int minY, maxY;
    int i, y;

    if ((points == NULL) || (npoints < 3)
	    || (fillRule < EvenOddRule) || (fillRule > WindingRule)) {
	return region;
    }
    minY = maxY = points[0].y;
    for (i = 1; i < npoints; i++) {
	if (points[i].y < minY) {
	    minY = points[i].y;
	}
	if (points[i].y > maxY) {
	    maxY = points[i].y;
	}
    }
    if (minY == maxY) {
	return region;
    }
    intersections = (BrowserPolygonIntersection *)ckalloc(
	    sizeof(BrowserPolygonIntersection) * (size_t)npoints);
    for (y = minY; y < maxY; y++) {
	int intersectionCount = 0;

	for (i = 0; i < npoints; i++) {
	    XPoint *aPtr = &points[i];
	    XPoint *bPtr = &points[(i + 1) % npoints];
	    int winding = (bPtr->y > aPtr->y) ? 1 : -1;
	    const XPoint *top = winding > 0 ? aPtr : bPtr;
	    const XPoint *bottom = winding > 0 ? bPtr : aPtr;
	    int height = bottom->y - top->y;
	    long long numerator;

	    if (y < top->y || y >= bottom->y) {
		continue;
	    }
	    /* X11 samples integer coordinates and excludes the right edge.
	     * Round the intersection up exactly, including for negative slopes. */
	    numerator = (long long)(y - top->y) * (bottom->x - top->x);
	    intersections[intersectionCount].x = top->x + (int)(numerator / height)
		    + (numerator % height > 0);
	    intersections[intersectionCount].winding = winding;
	    intersectionCount++;
	}
	if (intersectionCount < 2) {
	    continue;
	}
	BrowserSortPolygonIntersections(intersections, intersectionCount);
	if (fillRule == EvenOddRule) {
	    for (i = 0; i + 1 < intersectionCount; i += 2) {
		BrowserAppendPolygonSpan(&rects, &rectCount,
			intersections[i].x, intersections[i + 1].x, y);
	    }
	} else {
	    int winding = 0;
	    int spanStart = 0;

	    for (i = 0; i < intersectionCount; i++) {
		int oldWinding = winding;

		winding += intersections[i].winding;
		if ((oldWinding == 0) && (winding != 0)) {
		    spanStart = intersections[i].x;
		} else if ((oldWinding != 0) && (winding == 0)) {
		    BrowserAppendPolygonSpan(&rects, &rectCount, spanStart,
			    intersections[i].x, y);
		}
	    }
	}
    }
    ckfree(intersections);
    BrowserRegionSetRectangles(regionPtr, rects, rectCount);
    if (rects != NULL) {
	ckfree(rects);
    }
    return region;
}

int
XDestroyRegion(
    Region region)
{
    if (region != NULL) {
	BrowserRegionClear((X11WasmRegion *)region);
	ckfree(region);
    }
    return Success;
}

Bool
XEmptyRegion(
    Region region)
{
    return (region == NULL) || ((X11WasmRegion *)region)->empty;
}

int
XClipBox(
    Region region,
    XRectangle *rectReturn)
{
    if (rectReturn != NULL) {
	if (region == NULL) {
	    memset(rectReturn, 0, sizeof(XRectangle));
	} else {
	    *rectReturn = ((X11WasmRegion *)region)->extents;
	}
    }
    return Success;
}

int
XRectInRegion(
    Region region,
    int x,
    int y,
    unsigned int width,
    unsigned int height)
{
    X11WasmRegion *regionPtr = (X11WasmRegion *)region;
    XRectangle rect;
    XRectangle intersection;
    int intersects = 0;
    int i;

    if ((regionPtr == NULL) || regionPtr->empty || (width == 0)
	    || (height == 0)) {
	return RectangleOut;
    }
    BrowserSetRectangleBounds(&rect, x, y, x + (int)width,
	    y + (int)height);
    if (!BrowserIntersectRectangles(&regionPtr->extents, &rect,
	    &intersection)) {
	return RectangleOut;
    }
    for (i = 0; i < regionPtr->rectCount; i++) {
	if (BrowserIntersectRectangles(&regionPtr->rects[i], &rect,
		&intersection)) {
	    intersects = 1;
	    break;
	}
    }
    if (!intersects) {
	return RectangleOut;
    }
    if (BrowserRectangleCoveredByList(&rect, regionPtr->rects,
	    regionPtr->rectCount)) {
	return RectangleIn;
    }
    return RectanglePart;
}

Bool
XPointInRegion(
    Region region,
    int x,
    int y)
{
    X11WasmRegion *regionPtr = (X11WasmRegion *)region;
    int i;

    if ((regionPtr == NULL) || regionPtr->empty) {
	return False;
    }
    if ((x < regionPtr->extents.x)
	    || (x >= regionPtr->extents.x + (int)regionPtr->extents.width)
	    || (y < regionPtr->extents.y)
	    || (y >= regionPtr->extents.y + (int)regionPtr->extents.height)) {
	return False;
    }
    for (i = 0; i < regionPtr->rectCount; i++) {
	const XRectangle *rectPtr = &regionPtr->rects[i];
	int right = rectPtr->x + (int)rectPtr->width;
	int bottom = rectPtr->y + (int)rectPtr->height;

	if ((x >= rectPtr->x) && (x < right)
		&& (y >= rectPtr->y) && (y < bottom)) {
	    return True;
	}
    }
    return False;
}

Bool
XEqualRegion(
    Region regionA,
    Region regionB)
{
    X11WasmRegion *aPtr = (X11WasmRegion *)regionA;
    X11WasmRegion *bPtr = (X11WasmRegion *)regionB;
    int i;

    if ((aPtr == NULL) || aPtr->empty) {
	return ((bPtr == NULL) || bPtr->empty) ? True : False;
    }
    if ((bPtr == NULL) || bPtr->empty) {
	return False;
    }
    if ((aPtr->extents.x != bPtr->extents.x)
	    || (aPtr->extents.y != bPtr->extents.y)
	    || (aPtr->extents.width != bPtr->extents.width)
	    || (aPtr->extents.height != bPtr->extents.height)) {
	return False;
    }
    for (i = 0; i < aPtr->rectCount; i++) {
	if (!BrowserRectangleCoveredByList(&aPtr->rects[i], bPtr->rects,
		bPtr->rectCount)) {
	    return False;
	}
    }
    for (i = 0; i < bPtr->rectCount; i++) {
	if (!BrowserRectangleCoveredByList(&bPtr->rects[i], aPtr->rects,
		aPtr->rectCount)) {
	    return False;
	}
    }
    return True;
}

static short
BrowserRegionOffsetShort(
    short value,
    int delta)
{
    long result = (long)value + (long)delta;

    if (result > SHRT_MAX) {
	return SHRT_MAX;
    }
    if (result < SHRT_MIN) {
	return SHRT_MIN;
    }
    return (short)result;
}

int
XOffsetRegion(
    Region region,
    int dx,
    int dy)
{
    X11WasmRegion *regionPtr = (X11WasmRegion *)region;
    if ((regionPtr != NULL) && !regionPtr->empty) {
	int i;

	regionPtr->extents.x = BrowserRegionOffsetShort(
		regionPtr->extents.x, dx);
	regionPtr->extents.y = BrowserRegionOffsetShort(
		regionPtr->extents.y, dy);
	for (i = 0; i < regionPtr->rectCount; i++) {
	    regionPtr->rects[i].x = BrowserRegionOffsetShort(
		    regionPtr->rects[i].x, dx);
	    regionPtr->rects[i].y = BrowserRegionOffsetShort(
		    regionPtr->rects[i].y, dy);
	}
    }
    return Success;
}

int
XShrinkRegion(
    Region region,
    int dx,
    int dy)
{
    X11WasmRegion *regionPtr = (X11WasmRegion *)region;
    XRectangle *rects = NULL;
    int count = 0;
    int i;

    if ((regionPtr == NULL) || regionPtr->empty) {
	return Success;
    }
    for (i = 0; i < regionPtr->rectCount; i++) {
	XRectangle rect;
	const XRectangle *sourcePtr = &regionPtr->rects[i];
	int left = sourcePtr->x + dx;
	int top = sourcePtr->y + dy;
	int right = sourcePtr->x + (int)sourcePtr->width - dx;
	int bottom = sourcePtr->y + (int)sourcePtr->height - dy;

	BrowserSetRectangleBounds(&rect, left, top, right, bottom);
	BrowserAppendRectangle(&rects, &count, &rect);
    }
    BrowserRegionSetRectangles(regionPtr, rects, count);
    if (rects != NULL) {
	ckfree(rects);
    }
    return Success;
}

int
XUnionRectWithRegion(
    XRectangle *rectangle,
    Region source,
    Region dest)
{
    X11WasmRegion *sourcePtr = (X11WasmRegion *)source;
    X11WasmRegion *destPtr = (X11WasmRegion *)dest;

    if (destPtr == NULL) {
	return Success;
    }
    if (destPtr != sourcePtr) {
	if ((sourcePtr != NULL) && !sourcePtr->empty) {
	    BrowserRegionSetRectangles(destPtr, sourcePtr->rects,
		    sourcePtr->rectCount);
	} else {
	    BrowserRegionClear(destPtr);
	}
    }
    BrowserRegionAppendRectangle(destPtr, rectangle);
    return Success;
}

int
XUnionRegion(
    Region sourceA,
    Region sourceB,
    Region dest)
{
    X11WasmRegion *aPtr = (X11WasmRegion *)sourceA;
    X11WasmRegion *bPtr = (X11WasmRegion *)sourceB;
    X11WasmRegion *destPtr = (X11WasmRegion *)dest;
    XRectangle *rects = NULL;
    int count = 0;
    int i;

    if (destPtr == NULL) {
	return Success;
    }
    if ((aPtr != NULL) && !aPtr->empty) {
	for (i = 0; i < aPtr->rectCount; i++) {
	    BrowserAppendRectangle(&rects, &count, &aPtr->rects[i]);
	}
    }
    if ((bPtr != NULL) && !bPtr->empty) {
	for (i = 0; i < bPtr->rectCount; i++) {
	    BrowserAppendRectangle(&rects, &count, &bPtr->rects[i]);
	}
    }
    BrowserRegionSetRectangles(destPtr, rects, count);
    if (rects != NULL) {
	ckfree(rects);
    }
    return Success;
}

int
XIntersectRegion(
    Region sourceA,
    Region sourceB,
    Region dest)
{
    X11WasmRegion *aPtr = (X11WasmRegion *)sourceA;
    X11WasmRegion *bPtr = (X11WasmRegion *)sourceB;
    X11WasmRegion *destPtr = (X11WasmRegion *)dest;
    XRectangle *rects = NULL;
    int count = 0;
    int i, j;

    if (destPtr == NULL) {
	return Success;
    }
    if ((aPtr == NULL) || aPtr->empty || (bPtr == NULL) || bPtr->empty) {
	BrowserRegionClear(destPtr);
	return Success;
    }
    for (i = 0; i < aPtr->rectCount; i++) {
	for (j = 0; j < bPtr->rectCount; j++) {
	    XRectangle intersection;

	    if (BrowserIntersectRectangles(&aPtr->rects[i], &bPtr->rects[j],
		    &intersection)) {
		BrowserAppendRectangle(&rects, &count, &intersection);
	    }
	}
    }
    BrowserRegionSetRectangles(destPtr, rects, count);
    if (rects != NULL) {
	ckfree(rects);
    }
    return Success;
}

int
XSubtractRegion(
    Region sourceA,
    Region sourceB,
    Region dest)
{
    X11WasmRegion *aPtr = (X11WasmRegion *)sourceA;
    X11WasmRegion *bPtr = (X11WasmRegion *)sourceB;
    X11WasmRegion *destPtr = (X11WasmRegion *)dest;
    XRectangle *current = NULL;
    int currentCount = 0;
    int i, j;

    if (destPtr == NULL) {
	return Success;
    }
    if ((aPtr == NULL) || aPtr->empty) {
	BrowserRegionClear(destPtr);
	return Success;
    }
    current = BrowserCopyRectangleList(aPtr->rects, aPtr->rectCount,
	    &currentCount, NULL);
    for (i = 0; (bPtr != NULL) && !bPtr->empty && (i < bPtr->rectCount)
	    && (currentCount > 0); i++) {
	XRectangle *next = NULL;
	int nextCount = 0;

	for (j = 0; j < currentCount; j++) {
	    BrowserSubtractRectangle(&current[j], &bPtr->rects[i], &next,
		    &nextCount);
	}
	if (current != NULL) {
	    ckfree(current);
	}
	current = next;
	currentCount = nextCount;
    }
    BrowserRegionSetRectangles(destPtr, current, currentCount);
    if (current != NULL) {
	ckfree(current);
    }
    return Success;
}

int
XXorRegion(
    Region sourceA,
    Region sourceB,
    Region dest)
{
    Region onlyA;
    Region onlyB;

    if (dest == NULL) {
	return Success;
    }
    onlyA = XCreateRegion();
    onlyB = XCreateRegion();
    (void)XSubtractRegion(sourceA, sourceB, onlyA);
    (void)XSubtractRegion(sourceB, sourceA, onlyB);
    (void)XUnionRegion(onlyA, onlyB, dest);
    (void)XDestroyRegion(onlyA);
    (void)XDestroyRegion(onlyB);
    return Success;
}

XImage *
XCreateImage(
    Display *display,
    Visual *visual,
    unsigned int depth,
    int format,
    int offset,
    char *data,
    unsigned int width,
    unsigned int height,
    int bitmapPad,
    int bytesPerLine)
{
    XImage *imagePtr;
    int bitsPerPixel;
    int imageBitmapPad;
    int minBytesPerLine;
    unsigned long long xyBitsPerLine;

    (void)display;
    if ((depth == 0) || (depth > 32) || !BrowserImageFormatIsValid(format)
	    || ((format == XYBitmap) && (depth != 1)) || (offset < 0)) {
	return NULL;
    }
    imageBitmapPad = (bitmapPad != 0) ? bitmapPad : 32;
    if ((imageBitmapPad != 8) && (imageBitmapPad != 16)
	    && (imageBitmapPad != 32)) {
	return NULL;
    }
    bitsPerPixel = (format == ZPixmap) ? BrowserImageBitsPerPixel(depth) : 1;
    if ((format == XYBitmap) || (format == XYPixmap)) {
	xyBitsPerLine = (unsigned long long)width
		+ (unsigned long long)offset;
	if (xyBitsPerLine > (unsigned long long)INT_MAX) {
	    return NULL;
	}
	minBytesPerLine = BrowserImageBytesPerLine((unsigned int)xyBitsPerLine,
		1, imageBitmapPad);
    } else {
	minBytesPerLine = BrowserImageBytesPerLine(width, bitsPerPixel,
		imageBitmapPad);
    }
    if ((minBytesPerLine <= 0)
	    || ((bytesPerLine != 0) && (bytesPerLine < minBytesPerLine))) {
	return NULL;
    }
    imagePtr = (XImage *)ckalloc(sizeof(XImage));
    memset(imagePtr, 0, sizeof(XImage));
    imagePtr->width = (int)width;
    imagePtr->height = (int)height;
    imagePtr->xoffset = offset;
    imagePtr->format = format;
    imagePtr->data = data;
    imagePtr->byte_order = LSBFirst;
    imagePtr->bitmap_unit = 32;
    imagePtr->bitmap_bit_order = LSBFirst;
    imagePtr->bitmap_pad = imageBitmapPad;
    imagePtr->depth = (int)depth;
    imagePtr->bits_per_pixel = bitsPerPixel;
    imagePtr->bytes_per_line = (bytesPerLine != 0) ? bytesPerLine
	    : minBytesPerLine;
    if (visual != NULL) {
	imagePtr->red_mask = visual->red_mask;
	imagePtr->green_mask = visual->green_mask;
	imagePtr->blue_mask = visual->blue_mask;
    }
    BrowserInitImageFuncs(imagePtr);
    return imagePtr;
}

int
_XInitImageFuncPtrs(
    XImage *image)
{
    if (image != NULL) {
	BrowserInitImageFuncs(image);
    }
    return Success;
}

Status
XInitImage(
    XImage *image)
{
    int bitmapPad;
    int bitsPerPixel;
    int minBytesPerLine;
    unsigned long long xyBitsPerLine;

    if ((image == NULL) || (image->width <= 0) || (image->height <= 0)
	    || (image->depth <= 0) || (image->depth > 32)
	    || !BrowserImageFormatIsValid(image->format)
	    || ((image->format == XYBitmap) && (image->depth != 1))
	    || (image->xoffset < 0)
	    || ((image->byte_order != LSBFirst)
		    && (image->byte_order != MSBFirst))
	    || ((image->bitmap_bit_order != LSBFirst)
		    && (image->bitmap_bit_order != MSBFirst))) {
	return 0;
    }
    bitmapPad = (image->bitmap_pad != 0) ? image->bitmap_pad : 32;
    if ((bitmapPad != 8) && (bitmapPad != 16) && (bitmapPad != 32)) {
	return 0;
    }
    bitsPerPixel = (image->bits_per_pixel != 0) ? image->bits_per_pixel
	    : ((image->format == ZPixmap)
		    ? BrowserImageBitsPerPixel((unsigned int)image->depth) : 1);
    if ((bitsPerPixel <= 0) || (bitsPerPixel > 32)
	    || ((bitsPerPixel != 1) && (bitsPerPixel != 4) && ((bitsPerPixel % 8) != 0))
	    || ((image->format == ZPixmap) && (bitsPerPixel < image->depth))
	    || (((image->format == XYBitmap) || (image->format == XYPixmap))
		    && (bitsPerPixel != 1))) {
	return 0;
    }
    if ((image->format == XYBitmap) || (image->format == XYPixmap)) {
	xyBitsPerLine = (unsigned long long)image->width
		+ (unsigned long long)image->xoffset;
	if (xyBitsPerLine > (unsigned long long)INT_MAX) {
	    return 0;
	}
	minBytesPerLine = BrowserImageBytesPerLine((unsigned int)xyBitsPerLine,
		1, bitmapPad);
    } else {
	minBytesPerLine = BrowserImageBytesPerLine((unsigned int)image->width,
		bitsPerPixel, bitmapPad);
    }
    if ((minBytesPerLine <= 0)
	    || ((image->bytes_per_line != 0)
		    && (image->bytes_per_line < minBytesPerLine))) {
	return 0;
    }
    image->bitmap_pad = bitmapPad;
    if (image->bitmap_unit == 0) {
	image->bitmap_unit = 32;
    }
    image->bits_per_pixel = bitsPerPixel;
    if (image->bytes_per_line == 0) {
	image->bytes_per_line = minBytesPerLine;
    }
    BrowserSetImageMasks(image);
    BrowserInitImageFuncs(image);
    return 1;
}

int
BrowserGetImageDrawableMatches(
    Display **displayPtr,
    X11WasmResource *resourcePtr,
    Drawable drawable,
    int x,
    int y,
    unsigned int width,
    unsigned int height)
{
    int border = 0;
    int64_t right = (int64_t)x + width, bottom = (int64_t)y + height;
    if (resourcePtr->type == X11_WASM_RESOURCE_WINDOW) {
        int rootX, rootY;
        Display *display = *displayPtr;
        int screen = DefaultScreen(display);
        BrowserWindowRootOffset(drawable, &rootX, &rootY);
        if (!BrowserResourceIsVisible(resourcePtr) ||
                (int64_t)rootX + x < 0 || (int64_t)rootY + y < 0 ||
                rootX + right > DisplayWidth(display, screen) ||
                rootY + bottom > DisplayHeight(display, screen))
            return BrowserBadMatchOrError(displayPtr, drawable, X11_WASM_XREQ_GET_IMAGE);
        border = resourcePtr->borderWidth;
    }
    if (x < -border || y < -border || right > (int64_t)resourcePtr->width + border ||
            bottom > (int64_t)resourcePtr->height + border)
        return BrowserBadMatchOrError(displayPtr, drawable, X11_WASM_XREQ_GET_IMAGE);
    return 1;
}

int
BrowserPutImageDrawableMatches(
    Display **displayPtr,
    X11WasmResource *resourcePtr,
    Drawable drawable,
    XImage *image)
{
    if (image == NULL) {
	return 1;
    }
    if (image->format == XYBitmap) {
	if ((image->depth != 1) || (image->bits_per_pixel != 1)) {
	    return BrowserBadMatchOrError(displayPtr, (XID)drawable,
		    X11_WASM_XREQ_PUT_IMAGE);
	}
	return 1;
    }
    if ((image->format == ZPixmap) || (image->format == XYPixmap)) {
	if ((unsigned int)image->depth != resourcePtr->depth) {
	    return BrowserBadMatchOrError(displayPtr, (XID)drawable,
		    X11_WASM_XREQ_PUT_IMAGE);
	}
    }
    return 1;
}

XImage *
BrowserConvertImageForPut(
    X11WasmResource *resourcePtr,
    GC gc,
    XImage *image,
    int srcX,
    int srcY,
    unsigned int width,
    unsigned int height)
{
    XImage *convertedImage;
    int dataLength;
    unsigned long foreground;
    unsigned long background;
    unsigned int x, y;

    /* The browser bridge reads native little-endian scanlines. Normalize
     * client-side XImages once when their storage differs from that format. */
    if (image == NULL || (image->format == ZPixmap
            && image->bits_per_pixel == BrowserImageBitsPerPixel(resourcePtr->depth)
            && image->byte_order == LSBFirst
            && (image->bits_per_pixel != 1
                || (image->bitmap_bit_order == LSBFirst && image->xoffset == 0)))) {
        return image;
    }
    convertedImage = XCreateImage(NULL, NULL, resourcePtr->depth, ZPixmap, 0,
	    NULL, width, height, 32, 0);
    if (convertedImage == NULL) {
	return NULL;
    }
    dataLength = BrowserImageStorageLength(convertedImage);
    if (dataLength <= 0) {
	(void)XDestroyImage(convertedImage);
	return NULL;
    }
    convertedImage->data = (char *)ckalloc((unsigned int)dataLength);
    memset(convertedImage->data, 0, (unsigned int)dataLength);
    convertedImage->obdata = (XPointer)convertedImage;
    if (image->format != XYBitmap) {
	for (y = 0; y < height; y++) {
	    for (x = 0; x < width; x++) {
		(void)BrowserImagePutPixel(convertedImage, (int)x, (int)y,
			BrowserImageGetPixel(image, srcX + (int)x,
				srcY + (int)y));
	    }
	}
	return convertedImage;
    }
    if (gc != NULL) {
	foreground = gc->foreground;
	background = gc->background;
    } else if ((resourcePtr != NULL) && (resourcePtr->depth == 1)) {
	foreground = 1UL;
	background = 0UL;
    } else {
	foreground = 0UL;
	background = 0xffffffUL;
    }
    for (y = 0; y < height; y++) {
	for (x = 0; x < width; x++) {
	    unsigned long pixel = BrowserImageGetPixel(image,
		    srcX + (int)x, srcY + (int)y) ? foreground : background;

	    (void)BrowserImagePutPixel(convertedImage, (int)x, (int)y, pixel);
	}
    }
    return convertedImage;
}

static unsigned int
BrowserXYPixmapDepthForPlaneMask(
    unsigned int drawableDepth,
    unsigned long planeMask)
{
    unsigned long depthMask = BrowserDepthPlaneMask(drawableDepth);
    unsigned long effectiveMask = planeMask & depthMask;
    unsigned int planeCount = 0;

    if ((planeMask == AllPlanes) || (effectiveMask == depthMask)) {
	return drawableDepth;
    }
    while (effectiveMask != 0UL) {
	if (effectiveMask & 1UL) {
	    planeCount++;
	}
	effectiveMask >>= 1;
    }
    return planeCount;
}

static unsigned long
BrowserXYPixmapPixelForPlaneMask(
    unsigned long pixel,
    unsigned int drawableDepth,
    unsigned long planeMask)
{
    unsigned long depthMask = BrowserDepthPlaneMask(drawableDepth);
    unsigned long effectiveMask = planeMask & depthMask;
    unsigned long packedPixel = 0UL;
    unsigned long targetBit = 1UL;
    unsigned int plane;

    if ((planeMask == AllPlanes) || (effectiveMask == depthMask)) {
	return pixel & depthMask;
    }
    for (plane = 0; plane < drawableDepth; plane++) {
	unsigned long sourceBit = 1UL << plane;

	if ((effectiveMask & sourceBit) == 0UL) {
	    continue;
	}
	if (pixel & sourceBit) {
	    packedPixel |= targetBit;
	}
	targetBit <<= 1;
    }
    return packedPixel;
}

static XImage *BrowserReadDrawableImage(Display *, X11WasmResource *,
        int, int, unsigned int, unsigned int, unsigned long, int);

/* The DOM canvas holds the interior; the X window border is a separate drawable area. */
static void
BrowserReadWindowBorder(Display *display, X11WasmResource *window, XImage *image, int x, int y)
{
    if (!window->clientShape[ShapeClip] && x >= 0 && y >= 0 && x + image->width <= (int)window->width &&
            y + image->height <= (int)window->height)
        return;
    unsigned long pixel;
    Pixmap tile;
    BrowserResolveWindowBorderStyle(window, NULL, &pixel, &tile);
    X11WasmResource *pixmap = tile ? X11WasmFindResource(tile) : NULL;
    XImage *pattern = pixmap ? XGetImage(display, tile, 0, 0,
            pixmap->width, pixmap->height, AllPlanes, ZPixmap) : NULL;
    /* The border tile and the background tile share the same origin. */
    long long offsetX = 0, offsetY = 0;
    if (pattern) {
        for (X11WasmResource *p = window; p->parentPtr && !p->hasBackgroundPixel &&
                p->atts.background_pixmap == ParentRelative; p = p->parentPtr) {
            offsetX += (long long)p->x + p->borderWidth;
            offsetY += (long long)p->y + p->borderWidth;
        }
    }
    for (int row = 0; row < image->height; row++) {
        int py = y + row;
        for (int col = 0; col < image->width; col++) {
            int px = x + col;
            if (window->clientShape[ShapeBounding] &&
                    !XPointInRegion(window->clientShape[ShapeBounding], px, py)) continue;
            if (px >= 0 && px < (int)window->width && py >= 0 && py < (int)window->height &&
                    (!window->clientShape[ShapeClip] || XPointInRegion(window->clientShape[ShapeClip], px, py)))
                continue;
            if (pattern) {
                int tx = ((px + offsetX) % pattern->width + pattern->width) % pattern->width;
                int ty = ((py + offsetY) % pattern->height + pattern->height) % pattern->height;
                pixel = BrowserImageGetPixel(pattern, tx, ty);
            }
            BrowserImagePutPixel(image, col, row, pixel);
        }
    }
    if (pattern) XDestroyImage(pattern);
}

/* Composite mapped children in X stacking order, clipping at each parent.
 * Browser chrome and CSS transforms are outside the X drawable. */
static void
BrowserReadWindowChildren(Display *display, X11WasmResource *parent,
        XImage *image, int x, int y)
{
    for (X11WasmResource *child = parent->firstChildPtr; child; child = child->nextSiblingPtr) {
        if (!child->mapped || child->c_class == InputOnly)
            continue;
        int border = child->borderWidth;
        int cx = child->x + border, cy = child->y + border;
        int left = MAX(MAX(x, child->x), 0), top = MAX(MAX(y, child->y), 0);
        int right = MIN(MIN(x + image->width, cx + (int)child->width + border), (int)parent->width);
        int bottom = MIN(MIN(y + image->height, cy + (int)child->height + border), (int)parent->height);
        if (left >= right || top >= bottom)
            continue;

        XImage *part = BrowserReadDrawableImage(display, child, left - cx, top - cy,
                right - left, bottom - top, AllPlanes, ZPixmap);
        if (part) {
            for (int row = 0; row < part->height; row++) {
                if (!child->clientShape[ShapeBounding] && !parent->clientShape[ShapeClip] &&
                        !parent->clientShape[ShapeBounding] && part->bits_per_pixel == 32 &&
                        image->bits_per_pixel == 32) {
                    memcpy(image->data + (top - y + row) * image->bytes_per_line + (left - x) * 4,
                            part->data + row * part->bytes_per_line, part->width * 4);
                } else {
                    for (int col = 0; col < part->width; col++) {
                        int px = left + col, py = top + row;
                        if ((child->clientShape[ShapeBounding] &&
                                !XPointInRegion(child->clientShape[ShapeBounding], px - cx, py - cy)) ||
                                (parent->clientShape[ShapeClip] &&
                                !XPointInRegion(parent->clientShape[ShapeClip], px, py)) ||
                                (parent->clientShape[ShapeBounding] &&
                                !XPointInRegion(parent->clientShape[ShapeBounding], px, py))) continue;
                        BrowserImagePutPixel(image, px - x, py - y, BrowserImageGetPixel(part, col, row));
                    }
                }
            }
            XDestroyImage(part);
        }
    }
}

XImage *
XGetImage(
    Display *display,
    Drawable drawable,
    int x,
    int y,
    unsigned int width,
    unsigned int height,
    unsigned long planeMask,
    int format)
{
    X11WasmResource *resourcePtr;

    resourcePtr = BrowserDrawableResourceOrError(&display, drawable,
	    X11_WASM_XREQ_GET_IMAGE);
    if (resourcePtr == NULL) {
	return NULL;
    }
    if (!BrowserValueOrError(&display, format,
	    (format == XYPixmap) || (format == ZPixmap),
	    X11_WASM_XREQ_GET_IMAGE)) {
	return NULL;
    }
    if (!BrowserValidateCard16(&display, (long)width, 1,
	    X11_WASM_XREQ_GET_IMAGE)
	    || !BrowserValidateCard16(&display, (long)height, 1,
		    X11_WASM_XREQ_GET_IMAGE)) {
	return NULL;
    }
    if (!BrowserGetImageDrawableMatches(&display, resourcePtr, drawable,
	    x, y, width, height)) {
	return NULL;
    }
    return BrowserReadDrawableImage(display, resourcePtr, x, y, width, height, planeMask, format);
}

static XImage *
BrowserReadDrawableImage(Display *display, X11WasmResource *resourcePtr, int x, int y,
        unsigned int width, unsigned int height, unsigned long planeMask, int format)
{
    Drawable drawable = resourcePtr->id;
    XImage *imagePtr;
    unsigned int drawableDepth, imageDepth;
    int dataLength;

    drawableDepth = resourcePtr->depth;
    imageDepth = (format == XYPixmap)
	    ? BrowserXYPixmapDepthForPlaneMask(drawableDepth, planeMask)
	    : drawableDepth;
    imagePtr = XCreateImage(display, resourcePtr->visual,
	    imageDepth, format, 0, NULL, width, height, 32, 0);
    if (imagePtr != NULL) {
	dataLength = BrowserImageStorageLength(imagePtr);
	if (dataLength <= 0) {
	    (void)XDestroyImage(imagePtr);
	    return NULL;
	}
	imagePtr->data = (char *)ckalloc((unsigned int)dataLength);
	memset(imagePtr->data, 0, (unsigned int)dataLength);
	imagePtr->obdata = (XPointer)imagePtr;
	if (format == XYPixmap) {
	    XImage *zImagePtr = BrowserReadDrawableImage(display, resourcePtr, x, y, width, height,
                    AllPlanes, ZPixmap);
	    unsigned int ix, iy;
	    if (zImagePtr == NULL) {
		(void)XDestroyImage(imagePtr);
		return NULL;
	    }
	    for (iy = 0; iy < height; iy++) {
		for (ix = 0; ix < width; ix++) {
		    unsigned long pixel = BrowserImageGetPixel(zImagePtr,
			    (int)ix, (int)iy);

		    (void)BrowserImagePutPixel(imagePtr, (int)ix, (int)iy,
			    BrowserXYPixmapPixelForPlaneMask(pixel, drawableDepth,
				    planeMask));
		}
	    }
	    (void)XDestroyImage(zImagePtr);
	} else {
	    if (!X11WasmJsGetImage(BrowserJsXId(drawable), x, y, width, height,
                    imagePtr->data, dataLength, imagePtr->bytes_per_line, imagePtr->bits_per_pixel)) {
                BrowserReadPixmapBacking(resourcePtr, imagePtr, x, y, width, height);
            }
	    if (resourcePtr->type == X11_WASM_RESOURCE_WINDOW) {
                BrowserReadWindowBorder(display, resourcePtr, imagePtr, x, y);
                BrowserReadWindowChildren(display, resourcePtr, imagePtr, x, y);
            }
	    BrowserImageApplyPlaneMask(imagePtr, planeMask);
	}
    }
    return imagePtr;
}

XImage *
XGetSubImage(
    Display *display,
    Drawable drawable,
    int x,
    int y,
    unsigned int width,
    unsigned int height,
    unsigned long planeMask,
    int format,
    XImage *destImage,
    int destX,
    int destY)
{
    X11WasmResource *resourcePtr;
    XImage *sourceImage;
    unsigned int ix, iy;

    resourcePtr = BrowserDrawableResourceOrError(&display, drawable,
	    X11_WASM_XREQ_GET_IMAGE);
    if (resourcePtr == NULL) {
	return NULL;
    }
    if (destImage && (unsigned int)destImage->depth != resourcePtr->depth) {
	(void)BrowserBadMatchOrError(&display, (XID)drawable,
		X11_WASM_XREQ_GET_IMAGE);
	return NULL;
    }
    sourceImage = XGetImage(display, drawable, x, y, width, height, planeMask,
	    format);
    if (sourceImage == NULL) {
	return NULL;
    }
    if (!destImage) {
        XDestroyImage(sourceImage);
        return NULL;
    }
    for (iy = 0; iy < height; iy++) {
	for (ix = 0; ix < width; ix++) {
	    (void)BrowserImagePutPixel(destImage, destX + (int)ix,
		    destY + (int)iy, BrowserImageGetPixel(sourceImage,
			    (int)ix, (int)iy));
	}
    }
    (void)XDestroyImage(sourceImage);
    return destImage;
}

/* Transfer disjoint rectangles of a composed window to the canvas that owns
 * each visible pixel. The GC clip and source image are anchored in the
 * original destination's coordinates. */
typedef struct {
    XImage *image;
    GC gc;
    int srcX, srcY, destX, destY;
} BrowserImageTransfer;

static void
BrowserPutVisibleImage(X11WasmResource *window, BrowserImageTransfer *transfer,
        const XRectangle *region)
{
    int right = region->x + region->width, bottom = region->y + region->height;
    XImage *image = transfer->image;
    for (int y = region->y; y < bottom;) {
        int band = bottom - y;
        for (int x = region->x; x < right && band > 1;) {
            int tx = x, ty = y, run = right - x;
            BrowserDrawableRectangle(window, &tx, &ty, &run, &band);
            x += run;
        }
        for (int x = region->x; x < right;) {
            int tx = x, ty = y, run = right - x;
            X11WasmResource *target = BrowserDrawableRectangle(window, &tx, &ty, &run, NULL);
            if (target) {
                BrowserApplyGCClipAt(transfer->gc, target->id, tx - x, ty - y);
                X11WasmJsPutImage(BrowserJsXId(target->id), image->data, BrowserImageDataLength(image),
                        transfer->srcX + x - transfer->destX, transfer->srcY + y - transfer->destY,
                        tx, ty, run, band, image->bytes_per_line, image->bits_per_pixel);
                BrowserMarkResourceDamage(target, tx, ty, run, band);
            }
            x += run;
        }
        y += band;
    }
}

int
BrowserCopyWithInferiors(Display *display, X11WasmResource *source, X11WasmResource *target,
        GC gc, int sx, int sy, unsigned int width, unsigned int height, int dx, int dy,
        unsigned long plane)
{
    Region available = BrowserCopyWindowShape(source, gc);
    if (!available && (!gc || gc->subwindow_mode != IncludeInferiors ||
            (!source->firstChildPtr && !target->firstChildPtr))) return 0;
    if (!BrowserNormalizeCopyArea(source, target, &sx, &sy, &width, &height, &dx, &dy)) {
        XDestroyRegion(available);
        return 1;
    }

    /* Snapshot before writing: source and destination can overlap, including
     * when one window is a descendant of the other. */
    XImage *image = BrowserReadDrawableImage(display, source, sx, sy, width, height,
            plane ? plane : AllPlanes, plane ? XYPixmap : ZPixmap);
    if (image) {
        if (plane) image->format = XYBitmap;
        if (available) {
            XRectangle request = {sx, sy, width, height};
            for (int i = 0; i < available->rectCount; i++) {
                XRectangle r;
                if (BrowserIntersectRectangles(&request, &available->rects[i], &r))
                    XPutImage(display, target->id, gc, image, r.x - sx, r.y - sy,
                            dx + r.x - sx, dy + r.y - sy, r.width, r.height);
            }
        } else {
            XPutImage(display, target->id, gc, image, 0, 0, dx, dy, width, height);
        }
        XDestroyImage(image);
        /* Subsequent exposure fills use the original destination clip. */
        BrowserApplyGCClip(gc, target->id);
    }
    XDestroyRegion(available);
    return 1;
}

int
XPutImage(
    Display *display,
    Drawable drawable,
    GC gc,
    XImage *image,
    int srcX,
    int srcY,
    int destX,
    int destY,
    unsigned int width,
    unsigned int height)
{
    X11WasmResource *resourcePtr = BrowserDrawableResourceOrError(&display,
	    drawable, X11_WASM_XREQ_PUT_IMAGE);
    XImage *putImage = image;

    if (resourcePtr == NULL) {
	return Success;
    }
    if (!BrowserResolveDrawableGC(&display, resourcePtr, drawable,
	    &gc, X11_WASM_XREQ_PUT_IMAGE)) {
	return Success;
    }
    if (!BrowserValidateCard16(&display, (long)width, 1,
	    X11_WASM_XREQ_PUT_IMAGE)
	    || !BrowserValidateCard16(&display, (long)height, 1,
		    X11_WASM_XREQ_PUT_IMAGE)) {
	return Success;
    }
    if ((image != NULL) && !BrowserValueOrError(&display, image->format,
	    BrowserImageFormatIsValid(image->format),
	    X11_WASM_XREQ_PUT_IMAGE)) {
	return Success;
    }
    if (!BrowserPutImageDrawableMatches(&display, resourcePtr, drawable,
	    image)) {
	return Success;
    }
    BrowserApplyGCStyle(gc);
    BrowserApplyGCClip(gc, drawable);
    putImage = BrowserConvertImageForPut(resourcePtr, gc, image,
	    srcX, srcY, width, height);
    if (putImage == NULL) {
	return Success;
    }
    if (putImage != image)
        srcX = srcY = 0;
    if (gc && gc->subwindow_mode == IncludeInferiors && resourcePtr->firstChildPtr) {
        BrowserImageTransfer transfer = { putImage, gc, srcX, srcY, destX, destY };
        XRectangle region;
        if (BrowserCopyTargetRectangle(resourcePtr, width, height, destX, destY, &region))
            BrowserPutVisibleImage(resourcePtr, &transfer, &region);
    } else {
        (void)X11WasmJsPutImage(BrowserJsXId(drawable), putImage->data,
                BrowserImageDataLength(putImage), srcX, srcY, destX, destY, width, height,
                putImage->bytes_per_line, putImage->bits_per_pixel);
        BrowserStorePixmapImage(resourcePtr, gc, putImage, srcX, srcY, destX, destY, width, height);
    }
    if ((putImage != NULL) && (putImage != image)) {
	(void)XDestroyImage(putImage);
    }
    BrowserMarkResourceDamage(resourcePtr, destX, destY, width, height);
    return Success;
}

Pixmap
XCreateBitmapFromData(
    Display *display,
    Drawable drawable,
    _Xconst char *data,
    unsigned int width,
    unsigned int height)
{
    Pixmap pixmap = XCreatePixmap(display, drawable, width, height, 1);
    XImage *imagePtr;

    if ((pixmap == None) || (data == NULL)) {
	return pixmap;
    }
    imagePtr = XCreateImage(display, DefaultVisual(display,
	    DefaultScreen(display)), 1, XYBitmap, 0, (char *)data, width,
	    height, 8, BrowserBitmapBytesPerLine(width));
    if (imagePtr == NULL) {
	return pixmap;
    }
    (void)XPutImage(display, pixmap, NULL, imagePtr, 0, 0, 0, 0, width,
	    height);
    (void)BrowserImageDestroy(imagePtr);
    return pixmap;
}

Pixmap
XCreatePixmapFromBitmapData(
    Display *display,
    Drawable drawable,
    char *data,
    unsigned int width,
    unsigned int height,
    unsigned long foreground,
    unsigned long background,
    unsigned int depth)
{
    Pixmap pixmap = XCreatePixmap(display, drawable, width, height, depth);
    XGCValues gcValues;
    XImage *imagePtr;
    GC gc;

    if ((pixmap == None) || (data == NULL)) {
	return pixmap;
    }
    memset(&gcValues, 0, sizeof(gcValues));
    gcValues.foreground = foreground;
    gcValues.background = background;
    gc = XCreateGC(display, pixmap, GCForeground | GCBackground, &gcValues);
    if (gc == NULL) {
	return pixmap;
    }
    imagePtr = XCreateImage(display, DefaultVisual(display,
	    DefaultScreen(display)), 1, XYBitmap, 0, data, width, height, 8,
	    BrowserBitmapBytesPerLine(width));
    if (imagePtr != NULL) {
	(void)XPutImage(display, pixmap, gc, imagePtr, 0, 0, 0, 0, width,
		height);
	(void)BrowserImageDestroy(imagePtr);
    }
    (void)XFreeGC(display, gc);
    return pixmap;
}

static Status
BrowserQueryBestDrawableResourceOrError(
    Display **displayPtr,
    Drawable drawable,
    int shape,
    unsigned char requestCode)
{
    Display *display = (displayPtr != NULL) ? *displayPtr : NULL;
    X11WasmResource *resourcePtr;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
	if (displayPtr != NULL) {
	    *displayPtr = display;
	}
    }
    resourcePtr = X11WasmFindResource(drawable);
    if ((resourcePtr == NULL)
	    || ((resourcePtr->type != X11_WASM_RESOURCE_WINDOW)
		    && (resourcePtr->type != X11_WASM_RESOURCE_PIXMAP))) {
	(void)BrowserReportXError(display, BadDrawable, (XID)drawable,
		requestCode, 0);
	return False;
    }
    if ((resourcePtr->type == X11_WASM_RESOURCE_WINDOW)
	    && (resourcePtr->c_class == InputOnly)
	    && ((shape == TileShape) || (shape == StippleShape))) {
	(void)BrowserBadMatchOrError(displayPtr, (XID)drawable, requestCode);
	return False;
    }
    return True;
}

static Status
BrowserQueryBestSize(
    Display *display,
    int shape,
    Drawable drawable,
    unsigned int width,
    unsigned int height,
    unsigned int *widthReturn,
    unsigned int *heightReturn)
{
    if (!BrowserQueryBestDrawableResourceOrError(&display, drawable, shape,
	    X11_WASM_XREQ_QUERY_BEST_SIZE)) {
	return False;
    }
    if (!BrowserValueOrError(&display, shape,
	    (shape == CursorShape) || (shape == TileShape)
	    || (shape == StippleShape), X11_WASM_XREQ_QUERY_BEST_SIZE)) {
	return False;
    }
    if (!BrowserValidateCard16(&display, (long)width, 1,
	    X11_WASM_XREQ_QUERY_BEST_SIZE)
	    || !BrowserValidateCard16(&display, (long)height, 1,
		    X11_WASM_XREQ_QUERY_BEST_SIZE)) {
	return False;
    }
    if (shape == CursorShape) {
	unsigned int maxWidth =
		(unsigned int)DisplayWidth(display, DefaultScreen(display));
	unsigned int maxHeight =
		(unsigned int)DisplayHeight(display, DefaultScreen(display));

	if ((maxWidth > 0U) && (width > maxWidth)) {
	    width = maxWidth;
	}
	if ((maxHeight > 0U) && (height > maxHeight)) {
	    height = maxHeight;
	}
    }
    if (widthReturn != NULL) {
	*widthReturn = width;
    }
    if (heightReturn != NULL) {
	*heightReturn = height;
    }
    return True;
}

Status
XQueryBestCursor(
    Display *display,
    Drawable drawable,
    unsigned int width,
    unsigned int height,
    unsigned int *widthReturn,
    unsigned int *heightReturn)
{
    return BrowserQueryBestSize(display, CursorShape, drawable, width, height,
	    widthReturn, heightReturn);
}

Status
XQueryBestSize(
    Display *display,
    int shape,
    Drawable drawable,
    unsigned int width,
    unsigned int height,
    unsigned int *widthReturn,
    unsigned int *heightReturn)
{
    return BrowserQueryBestSize(display, shape, drawable, width, height,
	    widthReturn, heightReturn);
}

Status
XQueryBestStipple(
    Display *display,
    Drawable drawable,
    unsigned int width,
    unsigned int height,
    unsigned int *widthReturn,
    unsigned int *heightReturn)
{
    return BrowserQueryBestSize(display, StippleShape, drawable, width, height,
	    widthReturn, heightReturn);
}

Status
XQueryBestTile(
    Display *display,
    Drawable drawable,
    unsigned int width,
    unsigned int height,
    unsigned int *widthReturn,
    unsigned int *heightReturn)
{
    return BrowserQueryBestSize(display, TileShape, drawable, width, height,
	    widthReturn, heightReturn);
}
