#include "XlibInt.h"
#include "callbacks.h"
#include <sys/stat.h>

static int
BrowserTestXrmResourceEquals(
    XrmDatabase database,
    const char *resourceName,
    const char *resourceClass,
    const char *expectedValue)
{
    XrmValue value;
    char *resourceType = NULL;

    value.size = 0U;
    value.addr = NULL;
    if (!XrmGetResource(database, resourceName, resourceClass,
	    &resourceType, &value)) {
	return 0;
    }
    return (resourceType != NULL) && (strcmp(resourceType, "String") == 0)
	    && (value.addr != NULL)
	    && (strcmp((const char *)value.addr, expectedValue) == 0)
	    && (value.size == ((unsigned int)strlen(expectedValue) + 1U));
}

typedef struct BrowserTestXrmEnumerateState {
    int count;
    int invalid;
    int sawGlobalGeometry;
    int sawWildcardGeometry;
    int sawGeometry;
    int sawForeground;
    int sawBackground;
    int sawEmpty;
    int sawPrefixRoot;
    int sawOneLevel;
    int sawQuestionAccent;
    int sawLooseBacktrack;
    int stopOnGeometry;
    int stopped;
} BrowserTestXrmEnumerateState;

static int
BrowserTestXrmValueEquals(
    XrmRepresentation *type,
    XrmValue *value,
    const char *expectedValue)
{
    return (type != NULL) && (*type == XrmStringToRepresentation("String"))
	    && (value != NULL) && (value->addr != NULL)
	    && (strcmp((const char *)value->addr, expectedValue) == 0)
	    && (value->size == ((unsigned int)strlen(expectedValue) + 1U));
}

static Bool
BrowserTestXrmEnumerateProc(
    XrmDatabase *databasePtr,
    XrmBindingList bindings,
    XrmQuarkList quarks,
    XrmRepresentation *type,
    XrmValue *value,
    XPointer closure)
{
    BrowserTestXrmEnumerateState *statePtr =
	    (BrowserTestXrmEnumerateState *)closure;
    const char *first = (quarks != NULL) ? XrmQuarkToString(quarks[0]) : NULL;
    const char *second = ((quarks != NULL) && (quarks[0] != NULLQUARK))
	    ? XrmQuarkToString(quarks[1]) : NULL;
    const char *third = ((quarks != NULL) && (quarks[0] != NULLQUARK)
	    && (quarks[1] != NULLQUARK)) ? XrmQuarkToString(quarks[2]) : NULL;

    if ((statePtr == NULL) || (databasePtr == NULL) || (*databasePtr == NULL)
	    || (bindings == NULL) || (quarks == NULL)
	    || (first == NULL)) {
	return False;
    }
    statePtr->count++;
    if ((strcmp(first, "geometry") == 0) && (second == NULL)
	    && (bindings[0] == XrmBindLoosely)
	    && BrowserTestXrmValueEquals(type, value, "global-geometry")) {
	statePtr->sawGlobalGeometry = 1;
    } else if ((strcmp(first, "wish") == 0)
	    && (second != NULL) && (strcmp(second, "geometry") == 0)
	    && (quarks[2] == NULLQUARK)
	    && (bindings[0] == XrmBindTightly)
	    && (bindings[1] == XrmBindLoosely)
	    && BrowserTestXrmValueEquals(type, value,
		    "wildcard-geometry")) {
	statePtr->sawWildcardGeometry = 1;
    } else if ((strcmp(first, "wish") == 0)
	    && (second != NULL) && (strcmp(second, "geometry") == 0)
	    && (quarks[2] == NULLQUARK)
	    && (bindings[0] == XrmBindTightly)
	    && (bindings[1] == XrmBindTightly)
	    && BrowserTestXrmValueEquals(type, value, "last-geometry")) {
	statePtr->sawGeometry = 1;
	if (statePtr->stopOnGeometry) {
	    statePtr->stopped = 1;
	    return True;
	}
    } else if ((strcmp(first, "wish") == 0)
	    && (second != NULL) && (strcmp(second, "foreground") == 0)
	    && (quarks[2] == NULLQUARK)
	    && (bindings[0] == XrmBindTightly)
	    && (bindings[1] == XrmBindLoosely)
	    && BrowserTestXrmValueEquals(type, value,
		    "wildcard-foreground")) {
	statePtr->sawForeground = 1;
    } else if ((strcmp(first, "Background") == 0) && (second == NULL)
	    && (bindings[0] == XrmBindLoosely)
	    && BrowserTestXrmValueEquals(type, value,
		    "class-background")) {
	statePtr->sawBackground = 1;
    } else if ((strcmp(first, "wish") == 0) && (second == NULL)
	    && (bindings[0] == XrmBindTightly)
	    && BrowserTestXrmValueEquals(type, value, "prefix-root")) {
	statePtr->sawPrefixRoot = 1;
    } else if ((strcmp(first, "wish") == 0)
	    && (second != NULL) && (strcmp(second, "empty") == 0)
	    && (quarks[2] == NULLQUARK)
	    && BrowserTestXrmValueEquals(type, value, "")) {
	statePtr->sawEmpty = 1;
    } else if ((strcmp(first, "wish") == 0)
	    && (second != NULL) && (strcmp(second, "geometry") == 0)
	    && (quarks[2] == NULLQUARK)
	    && (bindings[0] == XrmBindTightly)
	    && (bindings[1] == XrmBindTightly)
	    && BrowserTestXrmValueEquals(type, value, "one-level")) {
	statePtr->sawOneLevel = 1;
    } else if ((strcmp(first, "wish") == 0)
	    && (second != NULL) && (strcmp(second, "?") == 0)
	    && (third != NULL) && (strcmp(third, "accent") == 0)
	    && (quarks[3] == NULLQUARK)
	    && (bindings[0] == XrmBindTightly)
	    && (bindings[1] == XrmBindTightly)
	    && (bindings[2] == XrmBindTightly)
	    && BrowserTestXrmValueEquals(type, value, "question-accent")) {
	statePtr->sawQuestionAccent = 1;
    } else if ((strcmp(first, "a") == 0)
	    && (second != NULL) && (strcmp(second, "b") == 0)
	    && (quarks[2] == NULLQUARK)
	    && (bindings[0] == XrmBindLoosely)
	    && (bindings[1] == XrmBindTightly)
	    && BrowserTestXrmValueEquals(type, value, "loose-backtrack")) {
	statePtr->sawLooseBacktrack = 1;
    } else {
	statePtr->invalid = 1;
    }
    return False;
}

static int
BrowserTestWriteTextFile(
    const char *path,
    const char *text)
{
    FILE *file;
    size_t length;
    int ok;

    if ((path == NULL) || (text == NULL)) {
	return 0;
    }
    file = fopen(path, "wb");
    if (file == NULL) {
	return 0;
    }
    length = strlen(text);
    ok = (fwrite(text, 1U, length, file) == length);
    if (fclose(file) != 0) {
	ok = 0;
    }
    return ok;
}

static int
BrowserTestXrmDatabaseApis(void)
{
    Display *display;
    const char binaryData[] = { 'A', '\0', 'B', 'C' };
    const char resourceText[] =
	    "! ignored comment\n"
	    "# ignored: hash-comment\n"
	    "*geometry: global-geometry\n"
	    "wish*geometry: wildcard-geometry\n"
	    "wish.geometry: exact-geometry\n"
	    "wish*foreground: wildcard-foreground\n"
	    "*Background: class-background\n"
	    "wish.geometry: last-geometry\n"
	    "wish.empty:\n";
    const char xrmFileText[] =
	    "# file.comment: ignored\n"
	    "# include x11wasm-xrm-include/included.txt\n"
	    "# include x11wasm-xrm-include/missing.txt\n"
	    "wish.geometry: file-geometry\n"
	    "wish.file: file-value\n"
	    "wish.continued: first\\\n"
	    " second\\\n"
	    " third\n"
	    "wish.crlfContinued: crlf\\\r\n"
	    " value\r\n"
	    "wish.escaped:\\ leading\\\\path\\nline\n"
	    "wish.unknownEscape: keep\\qslash\n"
	    "wish.octalShort: a\\1b\n"
	    "wish.octalPair: a\\12b\n"
	    "wish.octalFull: a\\123b\n"
	    "wish.embeddedSpace: a\\ b\n"
	    "wish.trailing: value   \n";
    const char xrmIncludedFileText[] =
	    "wish.included: include-value\n"
	    "# include nested.txt\n";
    const char xrmNestedIncludedFileText[] =
	    "wish.nested: nested-value\n"
	    "wish.geometry: nested-geometry\n";
    const char xrmFilePath[] = "x11wasm-xrm-input.txt";
    const char xrmIncludeDir[] = "x11wasm-xrm-include";
    const char xrmIncludeFilePath[] = "x11wasm-xrm-include/included.txt";
    const char xrmNestedIncludeFilePath[] =
	    "x11wasm-xrm-include/nested.txt";
    const char xrmMissingIncludeFilePath[] =
	    "x11wasm-xrm-include/missing.txt";
    const char xrmOutputPath[] = "x11wasm-xrm-output.txt";
    const char xrmMissingPath[] = "x11wasm-xrm-missing.txt";
    XrmDatabase database = NULL;
    XrmDatabase precedenceDatabase = NULL;
    XrmDatabase finalQuestionDatabase = NULL;
    XrmDatabase trailingStarDatabase = NULL;
    XrmDatabase terminalDotDatabase = NULL;
    XrmDatabase dotStarDatabase = NULL;
    XrmDatabase separatorDatabase = NULL;
    XrmDatabase enumeratePrefixDatabase = NULL;
    XrmDatabase enumerateQuestionDatabase = NULL;
    XrmDatabase enumerateBacktrackDatabase = NULL;
    XrmDatabase emptyDatabase = NULL;
    XrmDatabase localeDatabase = NULL;
    XrmDatabase alternateLocaleDatabase = NULL;
    XrmDatabase restoredLocaleDatabase = NULL;
    XrmDatabase putDatabase = NULL;
    XrmDatabase mergeDatabase = NULL;
    XrmDatabase fileDatabase = NULL;
    XrmDatabase outputDatabase = NULL;
    XrmDatabase roundTripDatabase = NULL;
    XrmDatabase parseDatabase = NULL;
    XrmDatabase dottedNameDatabase = NULL;
    XrmValue binaryValue;
    XrmValue readValue;
    char *permanentAllocation = NULL;
    XrmBinding qBindings[8];
    XrmQuark qQuarks[8];
    XrmName qNames[8];
    XrmClass qClasses[8];
    XrmName emptyNames[1];
    XrmClass emptyClasses[1];
    XrmHashTable searchList[8];
    XrmHashTable shortSearchList[1];
    XrmHashTable emptySearchList[2];
    XrmRepresentation qType = NULLQUARK;
    char *resourceType = NULL;
    char *savedLocaleName = NULL;
    char *alternateLocaleName = NULL;
    char *restoredLocaleName = NULL;
    const char *localeResult = NULL;
    const char *localeCandidates[] = { "C.UTF-8", "en_US.UTF-8", "C", NULL };
    XrmOptionDescRec parseOptions[] = {
	{ "-rv", ".reverse", XrmoptionNoArg, (XPointer)"on" },
	{ "-title", ".title", XrmoptionSepArg, NULL },
	{ "-geom", ".geometry", XrmoptionStickyArg, NULL },
	{ "-self", ".self", XrmoptionIsArg, NULL },
	{ "-xrm", NULL, XrmoptionResArg, NULL },
	{ "-skip", NULL, XrmoptionSkipArg, NULL },
	{ "-skipline", NULL, XrmoptionSkipLine, NULL },
	{ "-skipn", NULL, XrmoptionSkipNArgs, (XPointer)2 }
    };
    char *parseArgv[] = {
	"wish", "-rv", "-tit", "Window Title", "-geom120x40+1+2",
	"-selfValue", "-xrm", "wish.extra: extra-value",
	"-skip", "skip-value", "-skipn", "n1", "n2", "left",
	"-skipline", "tail1", "tail2", NULL
    };
    char *dottedNameArgv[] = {
	"app.name", "-title", "Dotted Title", NULL
    };
    BrowserTestXrmEnumerateState enumAllState = { 0 };
    BrowserTestXrmEnumerateState enumPrefixState = { 0 };
    BrowserTestXrmEnumerateState enumOneLevelState = { 0 };
    BrowserTestXrmEnumerateState enumStopState = { 0 };
    BrowserTestXrmEnumerateState enumExactPrefixAllState = { 0 };
    BrowserTestXrmEnumerateState enumExactPrefixOneState = { 0 };
    BrowserTestXrmEnumerateState enumQuestionState = { 0 };
    BrowserTestXrmEnumerateState enumBacktrackState = { 0 };
    int localeIndex = 0;
    int parseArgc = 17;
    int dottedNameArgc = 3;
    int result = 0;

    emptyNames[0] = NULLQUARK;
    emptyClasses[0] = NULLQUARK;
    (void)remove(xrmFilePath);
    (void)remove(xrmNestedIncludeFilePath);
    (void)remove(xrmIncludeFilePath);
    (void)remove(xrmMissingIncludeFilePath);
    (void)remove(xrmIncludeDir);
    (void)remove(xrmOutputPath);
    (void)remove(xrmMissingPath);
    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    XrmSetDatabase(display, NULL);
    if (XrmGetDatabase(display) != NULL) {
	goto cleanup;
    }
    database = XrmGetStringDatabase(resourceText);
    if (database == NULL) {
	goto cleanup;
    }
    XrmSetDatabase(display, database);
    if ((XrmGetDatabase(display) != database)
	    || !BrowserTestXrmResourceEquals(XrmGetDatabase(display),
		    "wish.geometry", "Wish.Geometry", "last-geometry")) {
	goto cleanup;
    }
    XrmSetDatabase(display, NULL);
    if (XrmGetDatabase(display) != NULL) {
	goto cleanup;
    }
    if (!BrowserTestXrmResourceEquals(database, "wish.geometry",
	    "Wish.Geometry", "last-geometry")
	    || !BrowserTestXrmResourceEquals(database, "wish.main.foreground",
		    "Wish.Main.Foreground", "wildcard-foreground")
	    || !BrowserTestXrmResourceEquals(database, "other.background",
		    "Other.Background", "class-background")
	    || !BrowserTestXrmResourceEquals(database, "wish.empty",
		    "Wish.Empty", "")) {
	goto cleanup;
    }
    if (XrmGetResource(database, "wish.missing", "Wish.Missing",
	    NULL, NULL) != False) {
	goto cleanup;
    }
    if (XrmGetResource(database, "# ignored", "# Ignored", NULL, NULL)
	    != False) {
	goto cleanup;
    }
    precedenceDatabase = XrmGetStringDatabase(
	    "*main.foreground: elided-foreground\n"
	    "wish*foreground: component-foreground\n"
	    "wish*color: name-color\n"
	    "wish*Color: class-color\n"
	    "wish*?.accent: question-accent\n");
    if ((precedenceDatabase == NULL)
	    || !BrowserTestXrmResourceEquals(precedenceDatabase,
		    "wish.main.foreground", "Wish.Main.Foreground",
		    "component-foreground")
	    || !BrowserTestXrmResourceEquals(precedenceDatabase,
		    "wish.main.color", "Wish.Main.Color", "name-color")
	    || !BrowserTestXrmResourceEquals(precedenceDatabase,
		    "wish.main.panel.accent", "Wish.Main.Panel.Accent",
		    "question-accent")) {
	goto cleanup;
    }
    finalQuestionDatabase = XrmGetStringDatabase(
	    "wish.?: literal-question\n"
	    "wish.?.accent: question-accent\n");
    if ((finalQuestionDatabase == NULL)
	    || (XrmGetResource(finalQuestionDatabase, "wish.main",
		    "Wish.Main", NULL, NULL) != False)
	    || !BrowserTestXrmResourceEquals(finalQuestionDatabase,
		    "wish.?", "Wish.Question", "literal-question")
	    || !BrowserTestXrmResourceEquals(finalQuestionDatabase,
		    "wish.main.accent", "Wish.Main.Accent", "question-accent")) {
	goto cleanup;
    }
    trailingStarDatabase = XrmGetStringDatabase(
	    "wish*: trailing-star\n"
	    "wish*foreground: trailing-loose-foreground\n");
    if ((trailingStarDatabase == NULL)
	    || (XrmGetResource(trailingStarDatabase, "wish", "Wish",
		    NULL, NULL) != False)
	    || !BrowserTestXrmResourceEquals(trailingStarDatabase,
		    "wish*", "WishStar", "trailing-star")
	    || !BrowserTestXrmResourceEquals(trailingStarDatabase,
		    "wish.", "Wish.", "trailing-star")
	    || !BrowserTestXrmResourceEquals(trailingStarDatabase,
		    "wish.main*", "Wish.MainStar", "trailing-star")
	    || (XrmGetResource(trailingStarDatabase, "wish.main",
		    "Wish.Main", NULL, NULL) != False)
	    || !BrowserTestXrmResourceEquals(trailingStarDatabase,
		    "wish.main.foreground", "Wish.Main.Foreground",
		    "trailing-loose-foreground")) {
	goto cleanup;
    }
    terminalDotDatabase = XrmGetStringDatabase("wish.: terminal-dot\n");
    if ((terminalDotDatabase == NULL)
	    || (XrmGetResource(terminalDotDatabase, "wish", "Wish",
		    NULL, NULL) != False)
	    || !BrowserTestXrmResourceEquals(terminalDotDatabase,
		    "wish*", "WishStar", "terminal-dot")
	    || !BrowserTestXrmResourceEquals(terminalDotDatabase,
		    "wish.", "Wish.", "terminal-dot")
	    || (XrmGetResource(terminalDotDatabase, "wish.main*",
		    "Wish.MainStar", NULL, NULL) != False)) {
	goto cleanup;
    }
    dotStarDatabase = XrmGetStringDatabase("wish.*: dot-star\n");
    if ((dotStarDatabase == NULL)
	    || (XrmGetResource(dotStarDatabase, "wish", "Wish",
		    NULL, NULL) != False)
	    || !BrowserTestXrmResourceEquals(dotStarDatabase,
		    "wish*", "WishStar", "dot-star")
	    || !BrowserTestXrmResourceEquals(dotStarDatabase,
		    "wish.*", "Wish.Star", "dot-star")
	    || !BrowserTestXrmResourceEquals(dotStarDatabase,
		    "wish.main*", "Wish.MainStar", "dot-star")
	    || (XrmGetResource(dotStarDatabase, "wish.main",
		    "Wish.Main", NULL, NULL) != False)) {
	goto cleanup;
    }
    separatorDatabase = XrmGetStringDatabase(
	    "wish..geometry: collapsed-dots\n"
	    "wish.geometry: exact-dot\n"
	    "wish**foreground: loose-star\n"
	    "wish.*foreground: collapsed-star\n");
    if ((separatorDatabase == NULL)
	    || !BrowserTestXrmResourceEquals(separatorDatabase,
		    "wish.geometry", "Wish.Geometry", "exact-dot")
	    || !BrowserTestXrmResourceEquals(separatorDatabase,
		    "wish.main.foreground", "Wish.Main.Foreground",
		    "collapsed-star")) {
	goto cleanup;
    }
    permanentAllocation = Xpermalloc(4);
    if (permanentAllocation == NULL) {
	goto cleanup;
    }
    permanentAllocation[0] = 'x';
    permanentAllocation[1] = 'r';
    permanentAllocation[2] = 'm';
    permanentAllocation[3] = '\0';
    if (strcmp(permanentAllocation, "xrm") != 0) {
	goto cleanup;
    }
    XFree(permanentAllocation);
    permanentAllocation = NULL;
    emptyDatabase = XrmGetStringDatabase("");
    if ((emptyDatabase == NULL)
	    || (XrmGetResource(emptyDatabase, "wish.geometry",
		    "Wish.Geometry", NULL, NULL) != False)
	    || (XrmGetStringDatabase(NULL) != NULL)) {
	goto cleanup;
    }
    localeResult = setlocale(LC_CTYPE, NULL);
    savedLocaleName = BrowserDupString(
	    (localeResult != NULL) ? localeResult : "C");
    localeDatabase = XrmGetStringDatabase("wish.locale: current\n");
    if ((localeDatabase == NULL)
	    || (XrmLocaleOfDatabase(localeDatabase) == NULL)
	    || (strcmp(XrmLocaleOfDatabase(localeDatabase),
		    savedLocaleName) != 0)) {
	goto cleanup;
    }
    for (localeIndex = 0; localeCandidates[localeIndex] != NULL;
	    localeIndex++) {
	if (strcmp(localeCandidates[localeIndex], savedLocaleName) == 0) {
	    continue;
	}
	localeResult = setlocale(LC_CTYPE, localeCandidates[localeIndex]);
	if ((localeResult != NULL)
		&& (strcmp(localeResult, savedLocaleName) != 0)) {
	    alternateLocaleName = BrowserDupString(localeResult);
	    break;
	}
    }
    if (alternateLocaleName != NULL) {
	alternateLocaleDatabase =
		XrmGetStringDatabase("wish.locale: alternate\n");
	if ((alternateLocaleDatabase == NULL)
		|| (XrmLocaleOfDatabase(alternateLocaleDatabase) == NULL)
		|| (strcmp(XrmLocaleOfDatabase(alternateLocaleDatabase),
			alternateLocaleName) != 0)) {
	    goto cleanup;
	}
	localeResult = setlocale(LC_CTYPE, savedLocaleName);
	if (localeResult == NULL) {
	    goto cleanup;
	}
	restoredLocaleName = BrowserDupString(localeResult);
	if ((strcmp(XrmLocaleOfDatabase(alternateLocaleDatabase),
		alternateLocaleName) != 0)) {
	    goto cleanup;
	}
	restoredLocaleDatabase =
		XrmGetStringDatabase("wish.locale: restored\n");
	if ((restoredLocaleDatabase == NULL)
		|| (XrmLocaleOfDatabase(restoredLocaleDatabase) == NULL)
		|| (strcmp(XrmLocaleOfDatabase(restoredLocaleDatabase),
			restoredLocaleName) != 0)) {
	    goto cleanup;
	}
    } else if (setlocale(LC_CTYPE, savedLocaleName) == NULL) {
	goto cleanup;
    }
    XrmStringToQuarkList("wish.main.foreground", qNames);
    XrmStringToQuarkList("Wish.Main.Foreground", qClasses);
    readValue.size = 0U;
    readValue.addr = NULL;
    qType = NULLQUARK;
    if ((qNames[0] != XrmStringToName("wish"))
	    || (qNames[1] != XrmStringToName("main"))
	    || (qNames[2] != XrmStringToName("foreground"))
	    || (qNames[3] != NULLQUARK)
	    || !XrmQGetResource(database, qNames, qClasses, &qType,
		    &readValue)
	    || (qType != XrmStringToRepresentation("String"))
	    || (readValue.addr == NULL)
	    || (strcmp((const char *)readValue.addr,
		    "wildcard-foreground") != 0)) {
	goto cleanup;
    }
    XrmStringToQuarkList("", qNames);
    if ((qNames[0] != XrmStringToName(""))
	    || (qNames[1] != NULLQUARK)) {
	goto cleanup;
    }
    XrmStringToQuarkList("wish*", qNames);
    if ((qNames[0] != XrmStringToName("wish"))
	    || (qNames[1] != XrmStringToName(""))
	    || (qNames[2] != NULLQUARK)) {
	goto cleanup;
    }
    XrmStringToNameList("wish.main", qNames);
    XrmStringToClassList("Wish.Main", qClasses);
    readValue.size = 0U;
    readValue.addr = NULL;
    qType = NULLQUARK;
    if (!XrmQGetSearchList(database, qNames, qClasses, searchList,
	    (int)(sizeof(searchList) / sizeof(searchList[0])))
	    || (searchList[0] == NULL)
	    || (XrmQGetSearchList(database, qNames, qClasses,
		    shortSearchList, 1) != False)
	    || !XrmQGetSearchList(NULL, qNames, qClasses, emptySearchList,
		    (int)(sizeof(emptySearchList) / sizeof(emptySearchList[0])))
	    || (emptySearchList[0] != NULL)
	    || !XrmQGetSearchResource(searchList,
		    XrmStringToName("foreground"),
		    XrmStringToClass("Foreground"), &qType, &readValue)
	    || (qType != XrmStringToRepresentation("String"))
	    || (readValue.addr == NULL)
	    || (strcmp((const char *)readValue.addr,
		    "wildcard-foreground") != 0)) {
	goto cleanup;
    }
    readValue.size = 0U;
    readValue.addr = NULL;
    qType = NULLQUARK;
    if (!XrmQGetSearchResource(searchList, NULLQUARK,
	    XrmStringToClass("Background"), &qType, &readValue)
	    || (qType != XrmStringToRepresentation("String"))
	    || (readValue.addr == NULL)
	    || (strcmp((const char *)readValue.addr,
		    "class-background") != 0)) {
	goto cleanup;
    }
    readValue.size = 99U;
    readValue.addr = (XPointer)"stale";
    qType = XrmStringToRepresentation("Stale");
    if ((XrmQGetSearchResource(searchList, XrmStringToName("missing"),
	    XrmStringToClass("Missing"), &qType, &readValue) != False)
	    || (qType != NULLQUARK) || (readValue.size != 0U)
	    || (readValue.addr != NULL)) {
	goto cleanup;
    }
    readValue.size = 99U;
    readValue.addr = (XPointer)"stale";
    qType = XrmStringToRepresentation("Stale");
    if ((XrmQGetSearchResource(emptySearchList,
	    XrmStringToName("foreground"), XrmStringToClass("Foreground"),
	    &qType, &readValue) != False)
	    || (qType != NULLQUARK) || (readValue.size != 0U)
	    || (readValue.addr != NULL)) {
	goto cleanup;
    }
    if ((XrmEnumerateDatabase(NULL, emptyNames, emptyClasses,
	    XrmEnumAllLevels, BrowserTestXrmEnumerateProc,
	    (XPointer)&enumAllState) != False)
	    || (XrmEnumerateDatabase(database, emptyNames, emptyClasses,
		    XrmEnumAllLevels, NULL, NULL) != False)) {
	goto cleanup;
    }
    if ((XrmEnumerateDatabase(database, emptyNames, emptyClasses,
	    XrmEnumAllLevels, BrowserTestXrmEnumerateProc,
	    (XPointer)&enumAllState) != False)
	    || (enumAllState.invalid != 0) || (enumAllState.count != 6)
	    || !enumAllState.sawGlobalGeometry
	    || !enumAllState.sawWildcardGeometry
	    || !enumAllState.sawGeometry
	    || !enumAllState.sawForeground
	    || !enumAllState.sawBackground
	    || !enumAllState.sawEmpty) {
	goto cleanup;
    }
    XrmStringToNameList("wish", qNames);
    XrmStringToClassList("Wish", qClasses);
    if ((XrmEnumerateDatabase(database, qNames, qClasses,
	    XrmEnumAllLevels, BrowserTestXrmEnumerateProc,
	    (XPointer)&enumPrefixState) != False)
	    || (enumPrefixState.invalid != 0)
	    || !enumPrefixState.sawWildcardGeometry
	    || !enumPrefixState.sawGeometry
	    || !enumPrefixState.sawForeground
	    || !enumPrefixState.sawEmpty) {
	goto cleanup;
    }
    if ((XrmEnumerateDatabase(database, emptyNames, emptyClasses,
	    XrmEnumOneLevel, BrowserTestXrmEnumerateProc,
	    (XPointer)&enumOneLevelState) != False)
	    || (enumOneLevelState.invalid != 0)
	    || !enumOneLevelState.sawGlobalGeometry
	    || !enumOneLevelState.sawBackground
	    || enumOneLevelState.sawGeometry
	    || enumOneLevelState.sawForeground
	    || enumOneLevelState.sawEmpty) {
	goto cleanup;
    }
    enumStopState.stopOnGeometry = 1;
    if ((XrmEnumerateDatabase(database, emptyNames, emptyClasses,
	    XrmEnumAllLevels, BrowserTestXrmEnumerateProc,
	    (XPointer)&enumStopState) != True)
	    || !enumStopState.stopped || !enumStopState.sawGeometry
	    || (enumStopState.invalid != 0)) {
	goto cleanup;
    }
    enumeratePrefixDatabase = XrmGetStringDatabase(
	    "wish: prefix-root\n"
	    "wish.geometry: one-level\n");
    XrmStringToNameList("wish", qNames);
    XrmStringToClassList("Wish", qClasses);
    if ((enumeratePrefixDatabase == NULL)
	    || (XrmEnumerateDatabase(enumeratePrefixDatabase, qNames, qClasses,
		    XrmEnumAllLevels, BrowserTestXrmEnumerateProc,
		    (XPointer)&enumExactPrefixAllState) != False)
	    || (enumExactPrefixAllState.invalid != 0)
	    || (enumExactPrefixAllState.count != 1)
	    || enumExactPrefixAllState.sawPrefixRoot
	    || !enumExactPrefixAllState.sawOneLevel
	    || (XrmEnumerateDatabase(enumeratePrefixDatabase, qNames, qClasses,
		    XrmEnumOneLevel, BrowserTestXrmEnumerateProc,
		    (XPointer)&enumExactPrefixOneState) != False)
	    || (enumExactPrefixOneState.invalid != 0)
	    || (enumExactPrefixOneState.count != 1)
	    || enumExactPrefixOneState.sawPrefixRoot
	    || !enumExactPrefixOneState.sawOneLevel) {
	goto cleanup;
    }
    enumerateQuestionDatabase = XrmGetStringDatabase(
	    "wish.?.accent: question-accent\n");
    XrmStringToNameList("wish.main", qNames);
    XrmStringToClassList("Wish.Main", qClasses);
    if ((enumerateQuestionDatabase == NULL)
	    || (XrmEnumerateDatabase(enumerateQuestionDatabase, qNames,
		    qClasses, XrmEnumOneLevel, BrowserTestXrmEnumerateProc,
		    (XPointer)&enumQuestionState) != False)
	    || (enumQuestionState.invalid != 0)
	    || (enumQuestionState.count != 1)
	    || !enumQuestionState.sawQuestionAccent) {
	goto cleanup;
    }
    enumerateBacktrackDatabase = XrmGetStringDatabase("*a.b: loose-backtrack\n");
    XrmStringToNameList("a.a", qNames);
    XrmStringToClassList("A.A", qClasses);
    if ((enumerateBacktrackDatabase == NULL)
	    || (XrmEnumerateDatabase(enumerateBacktrackDatabase, qNames,
		    qClasses, XrmEnumOneLevel, BrowserTestXrmEnumerateProc,
		    (XPointer)&enumBacktrackState) != False)
	    || (enumBacktrackState.invalid != 0)
	    || (enumBacktrackState.count != 1)
	    || !enumBacktrackState.sawLooseBacktrack) {
	goto cleanup;
    }
    XrmPutStringResource(&putDatabase, "wish.geometry", "put-geometry");
    XrmPutStringResource(&putDatabase, "wish.geometry",
	    "put-geometry-override");
    XrmPutLineResource(&putDatabase, "wish..geometry: put-collapsed-dots");
    XrmPutLineResource(&putDatabase, "wish.geometry: put-dot-override");
    XrmPutLineResource(&putDatabase, "wish.*foreground: put-star");
    XrmPutLineResource(&putDatabase, "wish**foreground: put-star-override");
    XrmPutLineResource(&putDatabase, "wish*foreground: put-foreground");
    XrmPutLineResource(&putDatabase, "! ignored");
    XrmPutLineResource(&putDatabase, "wish.empty:");
    XrmPutLineResource(&putDatabase, "wish.unknownEscape: put\\qslash");
    XrmPutLineResource(&putDatabase, "wish.octalShort: put\\1value");
    XrmPutLineResource(&putDatabase, "wish.octalFull: put\\123value");
    XrmPutLineResource(&putDatabase, "wish.embeddedSpace: put\\ value");
    XrmPutLineResource(&putDatabase, "wish.trailing: put-value   ");
    binaryValue.addr = (XPointer)binaryData;
    binaryValue.size = (unsigned int)sizeof(binaryData);
    XrmPutResource(&putDatabase, "wish.binary", "Binary", &binaryValue);
    if (!BrowserTestXrmResourceEquals(putDatabase, "wish.geometry",
	    "Wish.Geometry", "put-dot-override")
	    || !BrowserTestXrmResourceEquals(putDatabase,
		    "wish.main.foreground", "Wish.Main.Foreground",
		    "put-foreground")
	    || !BrowserTestXrmResourceEquals(putDatabase, "wish.empty",
		    "Wish.Empty", "")
	    || !BrowserTestXrmResourceEquals(putDatabase,
		    "wish.unknownEscape", "Wish.UnknownEscape", "putqslash")
	    || !BrowserTestXrmResourceEquals(putDatabase,
		    "wish.octalShort", "Wish.OctalShort", "put1value")
	    || !BrowserTestXrmResourceEquals(putDatabase,
		    "wish.octalFull", "Wish.OctalFull", "putSvalue")
	    || !BrowserTestXrmResourceEquals(putDatabase,
		    "wish.embeddedSpace", "Wish.EmbeddedSpace", "put value")
	    || !BrowserTestXrmResourceEquals(putDatabase, "wish.trailing",
		    "Wish.Trailing", "put-value   ")) {
	goto cleanup;
    }
    readValue.size = 0U;
    readValue.addr = NULL;
    if (!XrmGetResource(putDatabase, "wish.binary", "Wish.Binary",
	    &resourceType, &readValue)
	    || (resourceType == NULL) || (strcmp(resourceType, "Binary") != 0)
	    || (readValue.size != sizeof(binaryData))
	    || (readValue.addr == NULL)
	    || (memcmp(readValue.addr, binaryData, sizeof(binaryData)) != 0)) {
	goto cleanup;
    }
    XrmStringToBindingQuarkList("wish*palette.background", qBindings,
	    qQuarks);
    if ((qBindings[0] != XrmBindTightly)
	    || (qBindings[1] != XrmBindLoosely)
	    || (qBindings[2] != XrmBindTightly)
	    || (qQuarks[0] != XrmStringToQuark("wish"))
	    || (qQuarks[1] != XrmStringToQuark("palette"))
	    || (qQuarks[2] != XrmStringToQuark("background"))
	    || (qQuarks[3] != NULLQUARK)) {
	goto cleanup;
    }
    XrmQPutStringResource(&putDatabase, qBindings, qQuarks,
	    "q-background");
    if (!BrowserTestXrmResourceEquals(putDatabase,
	    "wish.main.palette.background", "Wish.Main.Palette.Background",
	    "q-background")) {
	goto cleanup;
    }
    qBindings[0] = XrmBindTightly;
    qBindings[1] = XrmBindTightly;
    qQuarks[0] = XrmStringToName("wish.main");
    qQuarks[1] = XrmStringToName("literal");
    qQuarks[2] = NULLQUARK;
    XrmQPutStringResource(&putDatabase, qBindings, qQuarks,
	    "literal-dot-component");
    qNames[0] = XrmStringToName("wish.main");
    qNames[1] = XrmStringToName("literal");
    qNames[2] = NULLQUARK;
    qClasses[0] = XrmStringToClass("Wish.Main");
    qClasses[1] = XrmStringToClass("Literal");
    qClasses[2] = NULLQUARK;
    readValue.size = 0U;
    readValue.addr = NULL;
    qType = NULLQUARK;
    if (!XrmQGetResource(putDatabase, qNames, qClasses, &qType, &readValue)
	    || (qType != XrmStringToRepresentation("String"))
	    || (readValue.addr == NULL)
	    || (strcmp((const char *)readValue.addr,
		    "literal-dot-component") != 0)
	    || (XrmGetResource(putDatabase, "wish.main.literal",
		    "Wish.Main.Literal", NULL, NULL) != False)) {
	goto cleanup;
    }
    qNames[0] = XrmStringToName("wish.main");
    qNames[1] = NULLQUARK;
    qClasses[0] = XrmStringToClass("Wish.Main");
    qClasses[1] = NULLQUARK;
    readValue.size = 0U;
    readValue.addr = NULL;
    qType = NULLQUARK;
    if (!XrmQGetSearchList(putDatabase, qNames, qClasses, searchList,
	    (int)(sizeof(searchList) / sizeof(searchList[0])))
	    || !XrmQGetSearchResource(searchList, XrmStringToName("literal"),
		    XrmStringToClass("Literal"), &qType, &readValue)
	    || (qType != XrmStringToRepresentation("String"))
	    || (readValue.addr == NULL)
	    || (strcmp((const char *)readValue.addr,
		    "literal-dot-component") != 0)) {
	goto cleanup;
    }
    XrmStringToBindingQuarkList("wish..panel.*accent", qBindings,
	    qQuarks);
    if ((qBindings[0] != XrmBindTightly)
	    || (qBindings[1] != XrmBindTightly)
	    || (qBindings[2] != XrmBindLoosely)
	    || (qQuarks[0] != XrmStringToQuark("wish"))
	    || (qQuarks[1] != XrmStringToQuark("panel"))
	    || (qQuarks[2] != XrmStringToQuark("accent"))
	    || (qQuarks[3] != NULLQUARK)) {
	goto cleanup;
    }
    XrmStringToBindingQuarkList("", qBindings, qQuarks);
    if ((qBindings[0] != XrmBindTightly)
	    || (qQuarks[0] != XrmStringToQuark(""))
	    || (qQuarks[1] != NULLQUARK)) {
	goto cleanup;
    }
    XrmStringToBindingQuarkList("*", qBindings, qQuarks);
    if ((qBindings[0] != XrmBindLoosely)
	    || (qQuarks[0] != XrmStringToQuark(""))
	    || (qQuarks[1] != NULLQUARK)) {
	goto cleanup;
    }
    XrmStringToBindingQuarkList("wish*", qBindings, qQuarks);
    if ((qBindings[0] != XrmBindTightly)
	    || (qBindings[1] != XrmBindLoosely)
	    || (qQuarks[0] != XrmStringToQuark("wish"))
	    || (qQuarks[1] != XrmStringToQuark(""))
	    || (qQuarks[2] != NULLQUARK)) {
	goto cleanup;
    }
    XrmStringToBindingQuarkList("wish.", qBindings, qQuarks);
    if ((qBindings[0] != XrmBindTightly)
	    || (qBindings[1] != XrmBindTightly)
	    || (qQuarks[0] != XrmStringToQuark("wish"))
	    || (qQuarks[1] != XrmStringToQuark(""))
	    || (qQuarks[2] != NULLQUARK)) {
	goto cleanup;
    }
    XrmStringToBindingQuarkList("wish.*", qBindings, qQuarks);
    if ((qBindings[0] != XrmBindTightly)
	    || (qBindings[1] != XrmBindLoosely)
	    || (qQuarks[0] != XrmStringToQuark("wish"))
	    || (qQuarks[1] != XrmStringToQuark(""))
	    || (qQuarks[2] != NULLQUARK)) {
	goto cleanup;
    }
    XrmStringToBindingQuarkList("wish*qbinary", qBindings, qQuarks);
    XrmQPutResource(&putDatabase, qBindings, qQuarks,
	    XrmStringToRepresentation("QBinary"), &binaryValue);
    XrmStringToNameList("wish.main.qbinary", qNames);
    XrmStringToClassList("Wish.Main.QBinary", qClasses);
    readValue.size = 0U;
    readValue.addr = NULL;
    qType = NULLQUARK;
    if (!XrmQGetResource(putDatabase, qNames, qClasses, &qType,
	    &readValue)
	    || (qType != XrmStringToRepresentation("QBinary"))
	    || (readValue.size != sizeof(binaryData))
	    || (readValue.addr == NULL)
	    || (memcmp(readValue.addr, binaryData, sizeof(binaryData)) != 0)) {
	goto cleanup;
    }
    XrmParseCommand(&parseDatabase, parseOptions,
	    (int)(sizeof(parseOptions) / sizeof(parseOptions[0])), "wish",
	    &parseArgc, parseArgv);
    if ((parseArgc != 10)
	    || (strcmp(parseArgv[0], "wish") != 0)
	    || (strcmp(parseArgv[1], "-skip") != 0)
	    || (strcmp(parseArgv[2], "skip-value") != 0)
	    || (strcmp(parseArgv[3], "-skipn") != 0)
	    || (strcmp(parseArgv[4], "n1") != 0)
	    || (strcmp(parseArgv[5], "n2") != 0)
	    || (strcmp(parseArgv[6], "left") != 0)
	    || (strcmp(parseArgv[7], "-skipline") != 0)
	    || (strcmp(parseArgv[8], "tail1") != 0)
	    || (strcmp(parseArgv[9], "tail2") != 0)
	    || (parseArgv[10] != NULL)
	    || !BrowserTestXrmResourceEquals(parseDatabase, "wish.reverse",
		    "Wish.Reverse", "on")
	    || !BrowserTestXrmResourceEquals(parseDatabase, "wish.title",
		    "Wish.Title", "Window Title")
	    || !BrowserTestXrmResourceEquals(parseDatabase, "wish.geometry",
		    "Wish.Geometry", "120x40+1+2")
	    || !BrowserTestXrmResourceEquals(parseDatabase, "wish.self",
		    "Wish.Self", "-selfValue")
	    || !BrowserTestXrmResourceEquals(parseDatabase, "wish.extra",
		    "Wish.Extra", "extra-value")) {
	goto cleanup;
    }
    XrmParseCommand(&dottedNameDatabase, parseOptions,
	    (int)(sizeof(parseOptions) / sizeof(parseOptions[0])), "app.name",
	    &dottedNameArgc, dottedNameArgv);
    qNames[0] = XrmStringToName("app.name");
    qNames[1] = XrmStringToName("title");
    qNames[2] = NULLQUARK;
    qClasses[0] = XrmStringToClass("App.Name");
    qClasses[1] = XrmStringToClass("Title");
    qClasses[2] = NULLQUARK;
    readValue.size = 0U;
    readValue.addr = NULL;
    qType = NULLQUARK;
    if ((dottedNameArgc != 1)
	    || (strcmp(dottedNameArgv[0], "app.name") != 0)
	    || !XrmQGetResource(dottedNameDatabase, qNames, qClasses, &qType,
		    &readValue)
	    || (qType != XrmStringToRepresentation("String"))
	    || (readValue.addr == NULL)
	    || (strcmp((const char *)readValue.addr, "Dotted Title") != 0)
	    || (XrmGetResource(dottedNameDatabase, "app.name.title",
		    "App.Name.Title", NULL, NULL) != False)) {
	goto cleanup;
    }
    mergeDatabase = XrmGetStringDatabase(
	    "wish.geometry: combine-skipped\n"
	    "wish.background: combine-background\n");
    XrmCombineDatabase(mergeDatabase, &putDatabase, False);
    mergeDatabase = NULL;
    if (!BrowserTestXrmResourceEquals(putDatabase, "wish.geometry",
	    "Wish.Geometry", "put-dot-override")
	    || !BrowserTestXrmResourceEquals(putDatabase, "wish.background",
		    "Wish.Background", "combine-background")) {
	goto cleanup;
    }
    mergeDatabase = XrmGetStringDatabase(
	    "wish.geometry: merge-override\n"
	    "wish.border: merge-border\n");
    XrmMergeDatabases(mergeDatabase, &putDatabase);
    mergeDatabase = NULL;
    if (!BrowserTestXrmResourceEquals(putDatabase, "wish.geometry",
	    "Wish.Geometry", "merge-override")
	    || !BrowserTestXrmResourceEquals(putDatabase, "wish.border",
		    "Wish.Border", "merge-border")) {
	goto cleanup;
    }
    if ((mkdir(xrmIncludeDir, 0777) != 0)
	    || !BrowserTestWriteTextFile(xrmNestedIncludeFilePath,
		    xrmNestedIncludedFileText)
	    || !BrowserTestWriteTextFile(xrmIncludeFilePath,
		    xrmIncludedFileText)
	    || !BrowserTestWriteTextFile(xrmFilePath, xrmFileText)) {
	goto cleanup;
    }
    if (XrmGetFileDatabase(xrmMissingPath) != NULL) {
	goto cleanup;
    }
    fileDatabase = XrmGetFileDatabase(xrmFilePath);
    if ((fileDatabase == NULL)
	    || (XrmLocaleOfDatabase(fileDatabase) == NULL)
	    || (strcmp(XrmLocaleOfDatabase(fileDatabase), "C") != 0)
	    || !BrowserTestXrmResourceEquals(fileDatabase, "wish.geometry",
		    "Wish.Geometry", "file-geometry")
	    || !BrowserTestXrmResourceEquals(fileDatabase, "wish.included",
		    "Wish.Included", "include-value")
	    || !BrowserTestXrmResourceEquals(fileDatabase, "wish.nested",
		    "Wish.Nested", "nested-value")
	    || !BrowserTestXrmResourceEquals(fileDatabase, "wish.file",
		    "Wish.File", "file-value")
	    || !BrowserTestXrmResourceEquals(fileDatabase, "wish.continued",
		    "Wish.Continued", "first second third")
	    || !BrowserTestXrmResourceEquals(fileDatabase,
		    "wish.crlfContinued", "Wish.CrlfContinued", "crlf value")
	    || !BrowserTestXrmResourceEquals(fileDatabase, "wish.escaped",
		    "Wish.Escaped", " leading\\path\nline")
	    || !BrowserTestXrmResourceEquals(fileDatabase,
		    "wish.unknownEscape", "Wish.UnknownEscape", "keepqslash")
	    || !BrowserTestXrmResourceEquals(fileDatabase,
		    "wish.octalShort", "Wish.OctalShort", "a1b")
	    || !BrowserTestXrmResourceEquals(fileDatabase,
		    "wish.octalPair", "Wish.OctalPair", "a12b")
	    || !BrowserTestXrmResourceEquals(fileDatabase,
		    "wish.octalFull", "Wish.OctalFull", "aSb")
	    || !BrowserTestXrmResourceEquals(fileDatabase,
		    "wish.embeddedSpace", "Wish.EmbeddedSpace", "a b")
	    || !BrowserTestXrmResourceEquals(fileDatabase, "wish.trailing",
		    "Wish.Trailing", "value   ")) {
	goto cleanup;
    }
    if (XrmGetResource(fileDatabase, "# file.comment", "# File.Comment",
	    NULL, NULL) != False) {
	goto cleanup;
    }
    if ((XrmCombineFileDatabase(xrmMissingPath, &putDatabase, True) != 0)
	    || (XrmCombineFileDatabase(xrmFilePath, &putDatabase, False)
		    != 1)
	    || !BrowserTestXrmResourceEquals(putDatabase, "wish.geometry",
		    "Wish.Geometry", "merge-override")
	    || !BrowserTestXrmResourceEquals(putDatabase, "wish.included",
		    "Wish.Included", "include-value")
	    || !BrowserTestXrmResourceEquals(putDatabase, "wish.nested",
		    "Wish.Nested", "nested-value")
	    || !BrowserTestXrmResourceEquals(putDatabase, "wish.file",
		    "Wish.File", "file-value")
	    || (XrmCombineFileDatabase(xrmFilePath, &putDatabase, True)
		    != 1)
	    || !BrowserTestXrmResourceEquals(putDatabase, "wish.geometry",
		    "Wish.Geometry", "file-geometry")) {
	goto cleanup;
    }
    XrmPutStringResource(&outputDatabase, "wish.output",
	    " leading\\path\nline");
    XrmPutStringResource(&outputDatabase, "wish.outputTrailing",
	    "tail   ");
    XrmPutResource(&outputDatabase, "wish.outputBinary", "Binary",
	    &binaryValue);
    XrmPutFileDatabase(outputDatabase, xrmOutputPath);
    roundTripDatabase = XrmGetFileDatabase(xrmOutputPath);
    if ((roundTripDatabase == NULL)
	    || !BrowserTestXrmResourceEquals(roundTripDatabase, "wish.output",
		    "Wish.Output", " leading\\path\nline")
	    || !BrowserTestXrmResourceEquals(roundTripDatabase,
		    "wish.outputTrailing", "Wish.OutputTrailing", "tail   ")
	    || (XrmGetResource(roundTripDatabase, "wish.outputBinary",
		    "Wish.OutputBinary", NULL, NULL) != False)) {
	goto cleanup;
    }
    XrmSetDatabase(display, database);
    if ((XCloseDisplay(display) != Success)
	    || (XrmGetDatabase(display) != NULL)) {
	goto cleanup;
    }
    XrmDestroyDatabase(NULL);
    result = 1;

cleanup:
    if (permanentAllocation != NULL) {
	XFree(permanentAllocation);
    }
    if (savedLocaleName != NULL) {
	(void)setlocale(LC_CTYPE, savedLocaleName);
    }
    if (restoredLocaleName != NULL) {
	ckfree(restoredLocaleName);
    }
    if (alternateLocaleName != NULL) {
	ckfree(alternateLocaleName);
    }
    if (savedLocaleName != NULL) {
	ckfree(savedLocaleName);
    }
    XrmSetDatabase(display, NULL);
    if (roundTripDatabase != NULL) {
	XrmDestroyDatabase(roundTripDatabase);
    }
    if (outputDatabase != NULL) {
	XrmDestroyDatabase(outputDatabase);
    }
    if (fileDatabase != NULL) {
	XrmDestroyDatabase(fileDatabase);
    }
    if (parseDatabase != NULL) {
	XrmDestroyDatabase(parseDatabase);
    }
    if (dottedNameDatabase != NULL) {
	XrmDestroyDatabase(dottedNameDatabase);
    }
    if (mergeDatabase != NULL) {
	XrmDestroyDatabase(mergeDatabase);
    }
    if (putDatabase != NULL) {
	XrmDestroyDatabase(putDatabase);
    }
    if (emptyDatabase != NULL) {
	XrmDestroyDatabase(emptyDatabase);
    }
    if (restoredLocaleDatabase != NULL) {
	XrmDestroyDatabase(restoredLocaleDatabase);
    }
    if (alternateLocaleDatabase != NULL) {
	XrmDestroyDatabase(alternateLocaleDatabase);
    }
    if (localeDatabase != NULL) {
	XrmDestroyDatabase(localeDatabase);
    }
    if (enumerateBacktrackDatabase != NULL) {
	XrmDestroyDatabase(enumerateBacktrackDatabase);
    }
    if (enumerateQuestionDatabase != NULL) {
	XrmDestroyDatabase(enumerateQuestionDatabase);
    }
    if (enumeratePrefixDatabase != NULL) {
	XrmDestroyDatabase(enumeratePrefixDatabase);
    }
    if (finalQuestionDatabase != NULL) {
	XrmDestroyDatabase(finalQuestionDatabase);
    }
    if (dotStarDatabase != NULL) {
	XrmDestroyDatabase(dotStarDatabase);
    }
    if (separatorDatabase != NULL) {
	XrmDestroyDatabase(separatorDatabase);
    }
    if (terminalDotDatabase != NULL) {
	XrmDestroyDatabase(terminalDotDatabase);
    }
    if (trailingStarDatabase != NULL) {
	XrmDestroyDatabase(trailingStarDatabase);
    }
    if (precedenceDatabase != NULL) {
	XrmDestroyDatabase(precedenceDatabase);
    }
    if (database != NULL) {
	XrmDestroyDatabase(database);
    }
    (void)remove(xrmFilePath);
    (void)remove(xrmNestedIncludeFilePath);
    (void)remove(xrmIncludeFilePath);
    (void)remove(xrmMissingIncludeFilePath);
    (void)remove(xrmIncludeDir);
    (void)remove(xrmOutputPath);
    (void)remove(xrmMissingPath);
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestResourceManagerApis(void)
{
    Display *display;
    const char resourceText[] =
	    "! ignored comment\n"
	    "*geometry: global-geometry\n"
	    "wish*geometry: wildcard-geometry\n"
	    "wish.geometry: exact-geometry\n"
	    "wish.background: black\n"
	    "wish.main.foreground: multilevel-foreground\n"
	    "*foreground: white\n"
	    "standalone: bare-value\n"
	    "wish.continued: root\\\n"
	    " default\n"
	    "wish.empty:\n";
    const char replacementText[] =
	    "wish.geometry: first\n"
	    "wish.geometry: second\n";
    const char databaseDefaultText[] =
	    "wish.geometry: database-geometry\n"
	    "wish.main.foreground: database-multilevel-foreground\n"
	    "*foreground: database-foreground\n";
    const char screenResourceText[] = "screen.option: screen-value\n";
    Atom screenResourcesAtom;
    XrmDatabase defaultDatabase;
    XrmDatabase manualDefaultDatabase = NULL;
    char *screenResourceString = NULL;
    char *defaultValue;

    BrowserInitDisplay();
    if (!BrowserTestXrmDatabaseApis()) {
	return 0;
    }
    /* Keep the server alive across the reader's close and reopen. */
    Display *owner = XOpenDisplay(NULL);
    if (!owner) return 0;
    display = owner;
    screenResourcesAtom = XInternAtom(display, "SCREEN_RESOURCES", False);
    (void)XDeleteProperty(display, x11wasm_browserDisplay.rootWindow,
	    XA_RESOURCE_MANAGER);
    (void)XDeleteProperty(display, x11wasm_browserDisplay.rootWindow,
	    screenResourcesAtom);
    if ((XResourceManagerString(display) != NULL)
	    || (XScreenResourceString(DefaultScreenOfDisplay(display)) != NULL)
	    || (XGetDefault(display, "wish", "geometry") != NULL)) {
	return 0;
    }

    if (XChangeProperty(display, x11wasm_browserDisplay.rootWindow,
	    XA_RESOURCE_MANAGER, XA_STRING, 8, PropModeReplace,
	    (const unsigned char *)resourceText,
	    (int)strlen(resourceText)) != Success) {
	return 0;
    }
    display = XOpenDisplay(NULL);
    if (display == NULL) {
	return 0;
    }
    defaultValue = XGetDefault(display, "wish", "geometry");
    if ((defaultValue == NULL)
	    || (strcmp(defaultValue, "exact-geometry") != 0)) {
	return 0;
    }
    defaultValue = XGetDefault(display, "/usr/bin/wish", "geometry");
    if ((defaultValue == NULL)
	    || (strcmp(defaultValue, "exact-geometry") != 0)) {
	return 0;
    }
    defaultValue = XGetDefault(display, "wish", "background");
    if ((defaultValue == NULL) || (strcmp(defaultValue, "black") != 0)) {
	return 0;
    }
    defaultValue = XGetDefault(display, "other", "foreground");
    if ((defaultValue == NULL) || (strcmp(defaultValue, "white") != 0)) {
	return 0;
    }
    if (XGetDefault(display, "other", "standalone") != NULL) {
	return 0;
    }
    defaultValue = XGetDefault(display, "wish", "empty");
    if ((defaultValue == NULL) || (strcmp(defaultValue, "") != 0)) {
	return 0;
    }
    defaultValue = XGetDefault(display, "wish", "continued");
    if ((defaultValue == NULL) || (strcmp(defaultValue, "root default") != 0)) {
	return 0;
    }
    if ((XGetDefault(display, "other", "background") != NULL)
	    || (XGetDefault(display, "wish", "main.foreground") != NULL)
	    || (XGetDefault(display, "wish", "main*foreground") != NULL)
	    || (XGetDefault(display, NULL, NULL) != NULL)) {
	return 0;
    }
    if (XChangeProperty(display, x11wasm_browserDisplay.rootWindow,
	    screenResourcesAtom, XA_STRING, 8, PropModeReplace,
	    (const unsigned char *)screenResourceText,
	    (int)strlen(screenResourceText)) != Success) {
	return 0;
    }
    screenResourceString = XScreenResourceString(DefaultScreenOfDisplay(display));
    if ((screenResourceString == NULL)
	    || (strcmp(screenResourceString, screenResourceText) != 0)) {
	return 0;
    }
    XFree(screenResourceString);
    screenResourceString = NULL;

    defaultDatabase = XrmGetDatabase(display);
    XrmSetDatabase(display, NULL);
    if (defaultDatabase != NULL) {
	XrmDestroyDatabase(defaultDatabase);
    }
    manualDefaultDatabase = XrmGetStringDatabase(databaseDefaultText);
    if (manualDefaultDatabase == NULL) {
	return 0;
    }
    XrmSetDatabase(display, manualDefaultDatabase);
    defaultValue = XGetDefault(display, "wish", "geometry");
    if ((defaultValue == NULL)
	    || (strcmp(defaultValue, "database-geometry") != 0)) {
	return 0;
    }
    defaultValue = XGetDefault(display, "other", "foreground");
    if ((defaultValue == NULL)
	    || (strcmp(defaultValue, "database-foreground") != 0)) {
	return 0;
    }
    if (XGetDefault(display, "wish", "main.foreground") != NULL) {
	return 0;
    }
    XrmSetDatabase(display, NULL);
    XrmDestroyDatabase(manualDefaultDatabase);
    manualDefaultDatabase = NULL;

    if (XChangeProperty(display, x11wasm_browserDisplay.rootWindow,
	    XA_RESOURCE_MANAGER, XA_STRING, 8, PropModeReplace,
	    (const unsigned char *)replacementText,
	    (int)strlen(replacementText)) != Success) {
	return 0;
    }
    XCloseDisplay(display);
    display = XOpenDisplay(NULL);
    if (display == NULL) {
	return 0;
    }
    defaultValue = XGetDefault(display, "wish", "geometry");
    if ((defaultValue == NULL) || (strcmp(defaultValue, "second") != 0)) {
	return 0;
    }

    defaultDatabase = XrmGetDatabase(display);
    XrmSetDatabase(display, NULL);
    if (defaultDatabase != NULL) {
	XrmDestroyDatabase(defaultDatabase);
    }
    XCloseDisplay(display);
    display = owner;
    (void)XDeleteProperty(display, x11wasm_browserDisplay.rootWindow,
	    XA_RESOURCE_MANAGER);
    (void)XDeleteProperty(display, x11wasm_browserDisplay.rootWindow,
	    screenResourcesAtom);
    if ((XResourceManagerString(display) != NULL)
	    || (XScreenResourceString(DefaultScreenOfDisplay(display)) != NULL)
	    || (XGetDefault(display, "wish", "geometry") != NULL)) {
	return 0;
    }
    XCloseDisplay(owner);
    return 1;
}
