#include "XlibInt.h"

char *
BrowserDupString(
    const char *string)
{
    size_t length;
    char *copy;

    if (string == NULL) {
	string = "";
    }
    length = strlen(string);
    copy = (char *)ckalloc(length + 1);
    memcpy(copy, string, length + 1);
    return copy;
}

char *
BrowserDupCountedString(
    const unsigned char *string,
    int maxLength)
{
    int length = 0;
    char *copy;

    if ((string == NULL) || (maxLength <= 0)) {
	return BrowserDupString("");
    }
    while ((length < maxLength) && (string[length] != '\0')) {
	length++;
    }
    copy = (char *)ckalloc((size_t)length + 1U);
    if (length > 0) {
	memcpy(copy, string, (size_t)length);
    }
    copy[length] = '\0';
    return copy;
}

void
BrowserCopyString(
    char *buffer,
    int length,
    const char *string)
{
    size_t sourceLength;
    size_t copyLength;

    if ((buffer == NULL) || (length <= 0)) {
	return;
    }
    if (string == NULL) {
	string = "";
    }
    sourceLength = strlen(string);
    copyLength = (sourceLength < (size_t)(length - 1))
	    ? sourceLength : (size_t)(length - 1);
    if (copyLength > 0) {
	memcpy(buffer, string, copyLength);
    }
    buffer[copyLength] = '\0';
}

int
BrowserHexDigit(
    int ch)
{
    if ((ch >= '0') && (ch <= '9')) {
	return ch - '0';
    }
    if ((ch >= 'a') && (ch <= 'f')) {
	return ch - 'a' + 10;
    }
    if ((ch >= 'A') && (ch <= 'F')) {
	return ch - 'A' + 10;
    }
    return -1;
}

void
BrowserDStringAppendHexByte(
    X11WasmDString *dsPtr,
    unsigned char byte)
{
    static const char digits[] = "0123456789abcdef";
    char hex[2];

    hex[0] = digits[(byte >> 4) & 0xfU];
    hex[1] = digits[byte & 0xfU];
    X11WasmDStringAppend(dsPtr, hex, 2);
}

int
BrowserHasCasePrefix(
    const char *string,
    const char *prefix)
{
    while (*prefix != '\0') {
	if (tolower((unsigned char)*string)
		!= tolower((unsigned char)*prefix)) {
	    return 0;
	}
	string++;
	prefix++;
    }
    return 1;
}
