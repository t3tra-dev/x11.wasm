#include "XlibInt.h"

Status
BrowserTextPropertyToStringList(
    const XTextProperty *textProp,
    char ***listReturn,
    int *countReturn)
{
    char **list;
    unsigned long start = 0;
    unsigned long i;
    int count = 1;
    int out = 0;

    if ((textProp == NULL) || (textProp->format != 8)
	    || ((textProp->nitems > 0) && (textProp->value == NULL))) {
	return False;
    }
    if (listReturn != NULL) {
	*listReturn = NULL;
    }
    if (countReturn != NULL) {
	*countReturn = 0;
    }
    if (textProp->nitems == 0) {
	return True;
    }
    for (i = 0; i < textProp->nitems; i++) {
	if (textProp->value[i] == '\0') {
	    count++;
	}
    }
    list = (char **)ckalloc(sizeof(char *) * ((size_t)count + 1U));
    for (i = 0; i <= textProp->nitems; i++) {
	if ((i == textProp->nitems) || (textProp->value[i] == '\0')) {
	    unsigned long length = i - start;

	    list[out] = (char *)ckalloc((size_t)length + 1U);
	    if (length > 0) {
		memcpy(list[out], textProp->value + start, (size_t)length);
	    }
	    list[out][length] = '\0';
	    out++;
	    start = i + 1U;
	}
    }
    list[out] = NULL;
    if (listReturn != NULL) {
	*listReturn = list;
    } else {
	XFreeStringList(list);
    }
    if (countReturn != NULL) {
	*countReturn = count;
    }
    return True;
}

const char *
BrowserTextPropertyEncodingName(
    Atom encoding)
{
    if (encoding == XA_STRING) {
	return "iso8859-1";
    }
    if (encoding == BrowserUtf8StringAtom()) {
	return "utf-8";
    }
    if (encoding == BrowserCompoundTextAtom()) {
	return "iso2022";
    }
    return NULL;
}

char *
BrowserUtf8StringFromLatin1(
    const char *source)
{
    const unsigned char *p;
    char *result;
    char *out;

    if (source == NULL) {
	source = "";
    }
    result = (char *)ckalloc((strlen(source) * 2U) + 1U);
    out = result;
    for (p = (const unsigned char *)source; *p != '\0'; p++) {
	if (*p < 0x80) {
	    *out++ = (char)*p;
	} else {
	    *out++ = (char)(0xc0 | (*p >> 6));
	    *out++ = (char)(0x80 | (*p & 0x3f));
	}
    }
    *out = '\0';
    return result;
}

Status
BrowserTextPropertyToUtf8StringList(
    const XTextProperty *textProp,
    char ***listReturn,
    int *countReturn)
{
    const char *encodingName;
    X11WasmEncoding encoding;
    char **externalList = NULL;
    char **utf8List = NULL;
    int externalCount = 0;
    int i;

    if (listReturn != NULL) {
	*listReturn = NULL;
    }
    if (countReturn != NULL) {
	*countReturn = 0;
    }
    if ((textProp == NULL) || (textProp->format != 8)
	    || ((textProp->nitems > 0) && (textProp->value == NULL))) {
	return False;
    }
    if (textProp->encoding == BrowserUtf8StringAtom()) {
	return BrowserTextPropertyToStringList(textProp, listReturn,
		countReturn);
    }
    encodingName = BrowserTextPropertyEncodingName(textProp->encoding);
    if (encodingName == NULL) {
	return False;
    }
    if (textProp->nitems == 0) {
	return True;
    }
    if (textProp->encoding == XA_STRING) {
	if (!BrowserTextPropertyToStringList(textProp, &externalList,
		&externalCount)) {
	    return False;
	}
	utf8List = (char **)ckalloc(sizeof(char *) * ((size_t)externalCount
		+ 1U));
	for (i = 0; i < externalCount; i++) {
	    utf8List[i] = BrowserUtf8StringFromLatin1(externalList[i]);
	}
	utf8List[externalCount] = NULL;
	XFreeStringList(externalList);
	if (listReturn != NULL) {
	    *listReturn = utf8List;
	} else {
	    XFreeStringList(utf8List);
	}
	if (countReturn != NULL) {
	    *countReturn = externalCount;
	}
	return True;
    }
    encoding = X11WasmGetEncoding(encodingName);
    if (encoding == NULL) {
	return False;
    }
    if (!BrowserTextPropertyToStringList(textProp, &externalList,
	    &externalCount)) {
	X11WasmFreeEncoding(encoding);
	return False;
    }
    utf8List = (char **)ckalloc(sizeof(char *) * ((size_t)externalCount
	    + 1U));
    for (i = 0; i < externalCount; i++) {
	X11WasmDString utf8;
	int length;

	X11WasmExternalToUtfDString(encoding,
		(externalList[i] != NULL) ? externalList[i] : "", -1, &utf8);
	length = X11WasmDStringLength(&utf8);
	utf8List[i] = (char *)ckalloc((size_t)length + 1U);
	if (length > 0) {
	    memcpy(utf8List[i], X11WasmDStringValue(&utf8), (size_t)length);
	}
	utf8List[i][length] = '\0';
	X11WasmDStringFree(&utf8);
    }
    utf8List[externalCount] = NULL;
    X11WasmFreeEncoding(encoding);
    XFreeStringList(externalList);
    if (listReturn != NULL) {
	*listReturn = utf8List;
    } else {
	XFreeStringList(utf8List);
    }
    if (countReturn != NULL) {
	*countReturn = externalCount;
    }
    return True;
}

int BrowserUtf8ListFitsLatin1(char **list, int count);

Atom
BrowserTextPropertyEncodingForStyle(
    XICCEncodingStyle style,
    char **list,
    int count)
{
    switch (style) {
    case XStringStyle:
    case XTextStyle:
	return XA_STRING;
    case XStdICCTextStyle:
	return BrowserUtf8ListFitsLatin1(list, count) ? XA_STRING
		: BrowserCompoundTextAtom();
    case XCompoundTextStyle:
	return BrowserCompoundTextAtom();
    case XUTF8StringStyle:
	return BrowserUtf8StringAtom();
    default:
	return None;
    }
}

int
BrowserRawTextListToTextProperty(
    char **list,
    int count,
    Atom encoding,
    XTextProperty *textPropReturn)
{
    size_t byteLength = 0;
    size_t offset = 0;
    int i;

    if (textPropReturn == NULL) {
	return XNoMemory;
    }
    memset(textPropReturn, 0, sizeof(*textPropReturn));
    if (encoding == None) {
	return XConverterNotFound;
    }
    if ((list != NULL) && (count > 0)) {
	for (i = 0; i < count; i++) {
	    if (list[i] != NULL) {
		byteLength += strlen(list[i]);
	    }
	}
	byteLength += (size_t)count - 1U;
    }
    textPropReturn->value = (unsigned char *)ckalloc(byteLength + 1U);
    if ((list != NULL) && (count > 0)) {
	for (i = 0; i < count; i++) {
	    size_t length = (list[i] != NULL) ? strlen(list[i]) : 0U;

	    if (length > 0) {
		memcpy(textPropReturn->value + offset, list[i], length);
	    }
	    offset += length;
	    if (i < count - 1) {
		textPropReturn->value[offset++] = '\0';
	    }
	}
    }
    textPropReturn->value[byteLength] = '\0';
    textPropReturn->encoding = encoding;
    textPropReturn->format = 8;
    textPropReturn->nitems = (unsigned long)byteLength;
    return Success;
}

int
BrowserUtf8StringFitsLatin1(
    const char *string)
{
    const char *p;

    if (string == NULL) {
	return 1;
    }
    for (p = string; *p != '\0'; ) {
	X11WasmCodepoint ch;
	int length = X11WasmUtfToCodepoint(p, &ch);

	if ((length <= 0) || (ch > 0xff)) {
	    return 0;
	}
	p += length;
    }
    return 1;
}

int
BrowserUtf8ListFitsLatin1(
    char **list,
    int count)
{
    int i;

    if ((list == NULL) || (count <= 0)) {
	return 1;
    }
    for (i = 0; i < count; i++) {
	if (!BrowserUtf8StringFitsLatin1(list[i])) {
	    return 0;
	}
    }
    return 1;
}

void
BrowserFreeTemporaryStringList(
    char **list,
    int count)
{
    int i;

    if (list == NULL) {
	return;
    }
    for (i = 0; i < count; i++) {
	if (list[i] != NULL) {
	    ckfree(list[i]);
	}
    }
    ckfree(list);
}

char *
BrowserLatin1StringFromUtf8(
    const char *source)
{
    const char *p;
    char *result;
    char *out;

    if (source == NULL) {
	source = "";
    }
    result = (char *)ckalloc(strlen(source) + 1U);
    out = result;
    for (p = source; *p != '\0'; ) {
	X11WasmCodepoint ch;
	int length = X11WasmUtfToCodepoint(p, &ch);

	if ((length <= 0) || (ch > 0xff)) {
	    ckfree(result);
	    return NULL;
	}
	*out++ = (char)(unsigned char)ch;
	p += length;
    }
    *out = '\0';
    return result;
}

int
BrowserConvertUtf8ListToEncoding(
    char **list,
    int count,
    Atom encoding,
    char ***convertedListPtr)
{
    const char *encodingName;
    X11WasmEncoding browserEncoding;
    char **convertedList = NULL;
    int i;

    *convertedListPtr = NULL;
    if ((list == NULL) || (count <= 0)) {
	return Success;
    }
    if ((encoding == XA_STRING) && !BrowserUtf8ListFitsLatin1(list, count)) {
	return XConverterNotFound;
    }
    if (encoding == XA_STRING) {
	convertedList = (char **)ckalloc(sizeof(char *) * (size_t)count);
	memset(convertedList, 0, sizeof(char *) * (size_t)count);
	for (i = 0; i < count; i++) {
	    convertedList[i] = BrowserLatin1StringFromUtf8(list[i]);
	    if (convertedList[i] == NULL) {
		BrowserFreeTemporaryStringList(convertedList, count);
		return XConverterNotFound;
	    }
	}
	*convertedListPtr = convertedList;
	return Success;
    }
    encodingName = BrowserTextPropertyEncodingName(encoding);
    if (encodingName == NULL) {
	return XConverterNotFound;
    }
    browserEncoding = X11WasmGetEncoding(encodingName);
    if (browserEncoding == NULL) {
	return XConverterNotFound;
    }
    convertedList = (char **)ckalloc(sizeof(char *) * (size_t)count);
    memset(convertedList, 0, sizeof(char *) * (size_t)count);
    for (i = 0; i < count; i++) {
	X11WasmDString external;
	const char *source = (list[i] != NULL) ? list[i] : "";
	int length;

	X11WasmUtfToExternalDString(browserEncoding, source, -1, &external);
	length = X11WasmDStringLength(&external);
	convertedList[i] = (char *)ckalloc((size_t)length + 1U);
	if (length > 0) {
	    memcpy(convertedList[i], X11WasmDStringValue(&external),
		    (size_t)length);
	}
	convertedList[i][length] = '\0';
	X11WasmDStringFree(&external);
    }
    X11WasmFreeEncoding(browserEncoding);
    *convertedListPtr = convertedList;
    return Success;
}

int
BrowserTextListToTextProperty(
    Display *display,
    char **list,
    int count,
    XICCEncodingStyle style,
    XTextProperty *textPropReturn)
{
    Atom encoding;
    char **convertedList = NULL;
    int result;

    (void)display;
    if (textPropReturn == NULL) {
	return XNoMemory;
    }
    memset(textPropReturn, 0, sizeof(*textPropReturn));
    encoding = BrowserTextPropertyEncodingForStyle(style, list, count);
    if (encoding == None) {
	return XConverterNotFound;
    }
    result = BrowserConvertUtf8ListToEncoding(list, count, encoding,
	    &convertedList);
    if (result != Success) {
	return result;
    }
    result = BrowserRawTextListToTextProperty(convertedList, count, encoding,
	    textPropReturn);
    BrowserFreeTemporaryStringList(convertedList, count);
    return result;
}
