#include "XlibInt.h"

int
BrowserTextByteCount(
    const char *text,
    int byteCount)
{
    if (text == NULL) {
	return 0;
    }
    return (byteCount >= 0) ? byteCount : (int)strlen(text);
}

int
BrowserUtf8SequenceLength(
    const char *text,
    int available)
{
    const unsigned char *bytes = (const unsigned char *)text;

    if ((text == NULL) || (available <= 0)) {
	return 0;
    }
    if (bytes[0] < 0x80U) {
	return 1;
    }
    if (((bytes[0] & 0xe0U) == 0xc0U) && (available >= 2)
	    && ((bytes[1] & 0xc0U) == 0x80U)) {
	return 2;
    }
    if (((bytes[0] & 0xf0U) == 0xe0U) && (available >= 3)
	    && ((bytes[1] & 0xc0U) == 0x80U)
	    && ((bytes[2] & 0xc0U) == 0x80U)) {
	return 3;
    }
    if (((bytes[0] & 0xf8U) == 0xf0U) && (available >= 4)
	    && ((bytes[1] & 0xc0U) == 0x80U)
	    && ((bytes[2] & 0xc0U) == 0x80U)
	    && ((bytes[3] & 0xc0U) == 0x80U)) {
	return 4;
    }
    return 1;
}

int
BrowserUtf8CharacterCount(
    const char *utf8,
    int length)
{
    int count = 0;
    int offset = 0;

    while (offset < length) {
	int charLength = BrowserUtf8SequenceLength(utf8 + offset,
		length - offset);

	if (charLength <= 0) {
	    break;
	}
	offset += charLength;
	count++;
    }
    return count;
}

int
BrowserUtf8FromCodepoint(
    unsigned int codepoint,
    char *buffer,
    int bufferLength)
{
    if ((buffer == NULL) || (bufferLength <= 0)) {
	return 0;
    }
    if (codepoint <= 0x7fU) {
	if (bufferLength < 1) return 0;
	buffer[0] = (char)codepoint;
	return 1;
    }
    if (codepoint <= 0x7ffU) {
	if (bufferLength < 2) return 0;
	buffer[0] = (char)(0xc0U | (codepoint >> 6));
	buffer[1] = (char)(0x80U | (codepoint & 0x3fU));
	return 2;
    }
    if (codepoint <= 0xffffU) {
	if (bufferLength < 3) return 0;
	buffer[0] = (char)(0xe0U | (codepoint >> 12));
	buffer[1] = (char)(0x80U | ((codepoint >> 6) & 0x3fU));
	buffer[2] = (char)(0x80U | (codepoint & 0x3fU));
	return 3;
    }
    if (codepoint <= 0x10ffffU) {
	if (bufferLength < 4) return 0;
	buffer[0] = (char)(0xf0U | (codepoint >> 18));
	buffer[1] = (char)(0x80U | ((codepoint >> 12) & 0x3fU));
	buffer[2] = (char)(0x80U | ((codepoint >> 6) & 0x3fU));
	buffer[3] = (char)(0x80U | (codepoint & 0x3fU));
	return 4;
    }
    return 0;
}

int
BrowserUtf8CodepointLength(
    unsigned int codepoint)
{
    if (codepoint <= 0x7fU) {
	return 1;
    }
    if (codepoint <= 0x7ffU) {
	return 2;
    }
    if (codepoint <= 0xffffU) {
	return 3;
    }
    if (codepoint <= 0x10ffffU) {
	return 4;
    }
    return 0;
}

char *
BrowserUtf8FromLatin1String(
    const char *string,
    int count,
    int *lengthPtr)
{
    char *utf8;
    int out = 0;
    int i;

    if (lengthPtr != NULL) {
	*lengthPtr = 0;
    }
    if ((string == NULL) || (count <= 0)) {
	return NULL;
    }
    utf8 = (char *)ckalloc((unsigned int)(count * 2 + 1));
    for (i = 0; i < count; i++) {
	unsigned int codepoint = (unsigned char)string[i];
	int written = BrowserUtf8FromCodepoint(codepoint, utf8 + out,
		count * 2 - out);

	if (written <= 0) {
	    continue;
	}
	out += written;
    }
    utf8[out] = '\0';
    if (lengthPtr != NULL) {
	*lengthPtr = out;
    }
    return utf8;
}

static int
BrowserParseUnicodeEscape(
    const char *string,
    int count,
    unsigned int *codepointPtr)
{
    unsigned int codepoint = 0;
    int digitCount;
    int i;

    if ((string == NULL) || (count < 2) || (string[0] != '\\')
	    || ((string[1] != 'u') && (string[1] != 'U'))) {
	return 0;
    }
    digitCount = (string[1] == 'u') ? 4 : 8;
    if (count < digitCount + 2) {
	return 0;
    }
    for (i = 0; i < digitCount; i++) {
	int digit = BrowserHexDigit((unsigned char)string[i + 2]);

	if (digit < 0) {
	    return 0;
	}
	codepoint = (codepoint << 4) | (unsigned int)digit;
    }
    if ((string[1] == 'u') && ((codepoint & 0xfc00U) == 0xd800U)
	    && (count >= 12) && (string[6] == '\\') && (string[7] == 'u')) {
	unsigned int low = 0;

	for (i = 0; i < 4; i++) {
	    int digit = BrowserHexDigit((unsigned char)string[i + 8]);

	    if (digit < 0) {
		low = 0;
		break;
	    }
	    low = (low << 4) | (unsigned int)digit;
	}
	if ((low & 0xfc00U) == 0xdc00U) {
	    *codepointPtr = (((codepoint & 0x3ffU) << 10)
		    | (low & 0x3ffU)) + 0x10000U;
	    return 12;
	}
    }
    if (((codepoint & 0xfc00U) == 0xd800U)
	    || ((codepoint & 0xfc00U) == 0xdc00U)
	    || (codepoint > 0x10ffffU)) {
	codepoint = 0xfffdU;
    }
    *codepointPtr = codepoint;
    return digitCount + 2;
}

char *
BrowserUtf8FromLatin1OrUnicodeEscapes(
    const char *string,
    int count,
    int *lengthPtr)
{
    char *utf8;
    int out = 0;
    int i;

    if (lengthPtr != NULL) {
	*lengthPtr = 0;
    }
    if ((string == NULL) || (count <= 0)) {
	return NULL;
    }
    utf8 = (char *)ckalloc((unsigned int)(count * 2 + 1));
    for (i = 0; i < count; ) {
	unsigned int codepoint = (unsigned char)string[i];
	int consumed = 1;
	int written;

	if (string[i] == '\\') {
	    unsigned int escapedCodepoint = 0;
	    int escapedLength = BrowserParseUnicodeEscape(string + i,
		    count - i, &escapedCodepoint);

	    if (escapedLength > 0) {
		codepoint = escapedCodepoint;
		consumed = escapedLength;
	    }
	}
	written = BrowserUtf8FromCodepoint(codepoint, utf8 + out,
		count * 2 - out);
	if (written <= 0) {
	    i += consumed;
	    continue;
	}
	out += written;
	i += consumed;
    }
    utf8[out] = '\0';
    if (lengthPtr != NULL) {
	*lengthPtr = out;
    }
    return utf8;
}

char *
BrowserUtf8FromXChar2bString(
    const XChar2b *string,
    int count,
    int *lengthPtr)
{
    char *utf8;
    int out = 0;
    int i;

    if (lengthPtr != NULL) {
	*lengthPtr = 0;
    }
    if ((string == NULL) || (count <= 0)) {
	return NULL;
    }
    utf8 = (char *)ckalloc((unsigned int)(count * 4 + 1));
    for (i = 0; i < count; i++) {
	unsigned int codepoint = ((unsigned int)string[i].byte1 << 8)
		| (unsigned int)string[i].byte2;
	int written = BrowserUtf8FromCodepoint(codepoint, utf8 + out,
		count * 4 - out);

	if (written <= 0) {
	    continue;
	}
	out += written;
    }
    utf8[out] = '\0';
    if (lengthPtr != NULL) {
	*lengthPtr = out;
    }
    return utf8;
}

char *
BrowserUtf8FromWideStringCount(
    const wchar_t *string,
    int count,
    int *lengthPtr)
{
    char *utf8;
    int length = 0;
    int out = 0;
    int i;

    if (lengthPtr != NULL) {
	*lengthPtr = 0;
    }
    if (string == NULL) {
	return BrowserDupString("");
    }
    if (count >= 0) {
	length = count;
    } else {
	while (string[length] != 0) {
	    length++;
	}
    }
    if (length <= 0) {
	return BrowserDupString("");
    }
    utf8 = (char *)ckalloc((unsigned int)(length * 4 + 1));
    for (i = 0; i < length; i++) {
	unsigned int codepoint = (unsigned int)string[i];
	int written;

	if (codepoint > 0x10ffffU) {
	    codepoint = 0xfffdU;
	}
	written = BrowserUtf8FromCodepoint(codepoint, utf8 + out,
		length * 4 - out);
	if (written <= 0) {
	    written = BrowserUtf8FromCodepoint(0xfffdU, utf8 + out,
		    length * 4 - out);
	}
	out += written;
    }
    utf8[out] = '\0';
    if (lengthPtr != NULL) {
	*lengthPtr = out;
    }
    return utf8;
}

char *
BrowserUtf8FromWideString(
    const wchar_t *string)
{
    return BrowserUtf8FromWideStringCount(string, -1, NULL);
}

unsigned int
BrowserUtf8DecodeOne(
    const unsigned char **cursorPtr)
{
    const unsigned char *cursor = *cursorPtr;
    unsigned int b0 = cursor[0];

    if (b0 == '\0') {
	return 0;
    }
    if (b0 < 0x80U) {
	*cursorPtr = cursor + 1;
	return b0;
    }
    if (((b0 & 0xe0U) == 0xc0U) && (cursor[1] != '\0')
	    && ((cursor[1] & 0xc0U) == 0x80U)) {
	unsigned int codepoint = ((b0 & 0x1fU) << 6)
		| (cursor[1] & 0x3fU);

	*cursorPtr = cursor + 2;
	return (codepoint >= 0x80U) ? codepoint : 0xfffdU;
    }
    if (((b0 & 0xf0U) == 0xe0U) && (cursor[1] != '\0')
	    && (cursor[2] != '\0')
	    && ((cursor[1] & 0xc0U) == 0x80U)
	    && ((cursor[2] & 0xc0U) == 0x80U)) {
	unsigned int codepoint = ((b0 & 0x0fU) << 12)
		| ((cursor[1] & 0x3fU) << 6)
		| (cursor[2] & 0x3fU);

	*cursorPtr = cursor + 3;
	return (codepoint >= 0x800U) ? codepoint : 0xfffdU;
    }
    if (((b0 & 0xf8U) == 0xf0U) && (cursor[1] != '\0')
	    && (cursor[2] != '\0') && (cursor[3] != '\0')
	    && ((cursor[1] & 0xc0U) == 0x80U)
	    && ((cursor[2] & 0xc0U) == 0x80U)
	    && ((cursor[3] & 0xc0U) == 0x80U)) {
	unsigned int codepoint = ((b0 & 0x07U) << 18)
		| ((cursor[1] & 0x3fU) << 12)
		| ((cursor[2] & 0x3fU) << 6)
		| (cursor[3] & 0x3fU);

	*cursorPtr = cursor + 4;
	return ((codepoint >= 0x10000U) && (codepoint <= 0x10ffffU))
		? codepoint : 0xfffdU;
    }
    *cursorPtr = cursor + 1;
    return 0xfffdU;
}

int
BrowserUtf8DecodeOneCounted(
    const unsigned char *bytes,
    int length,
    unsigned int *codepointPtr)
{
    unsigned int b0;
    unsigned int codepoint = 0xfffdU;
    int consumed = 1;

    if ((bytes == NULL) || (length <= 0)) {
	if (codepointPtr != NULL) {
	    *codepointPtr = 0;
	}
	return 0;
    }
    b0 = bytes[0];
    if (b0 < 0x80U) {
	codepoint = b0;
    } else if (((b0 & 0xe0U) == 0xc0U) && (length >= 2)
	    && ((bytes[1] & 0xc0U) == 0x80U)) {
	codepoint = ((b0 & 0x1fU) << 6) | (bytes[1] & 0x3fU);
	if (codepoint >= 0x80U) {
	    consumed = 2;
	} else {
	    codepoint = 0xfffdU;
	}
    } else if (((b0 & 0xf0U) == 0xe0U) && (length >= 3)
	    && ((bytes[1] & 0xc0U) == 0x80U)
	    && ((bytes[2] & 0xc0U) == 0x80U)) {
	codepoint = ((b0 & 0x0fU) << 12) | ((bytes[1] & 0x3fU) << 6)
		| (bytes[2] & 0x3fU);
	if ((codepoint >= 0x800U)
		&& ((codepoint < 0xd800U) || (codepoint > 0xdfffU))) {
	    consumed = 3;
	} else {
	    codepoint = 0xfffdU;
	}
    } else if (((b0 & 0xf8U) == 0xf0U) && (length >= 4)
	    && ((bytes[1] & 0xc0U) == 0x80U)
	    && ((bytes[2] & 0xc0U) == 0x80U)
	    && ((bytes[3] & 0xc0U) == 0x80U)) {
	codepoint = ((b0 & 0x07U) << 18) | ((bytes[1] & 0x3fU) << 12)
		| ((bytes[2] & 0x3fU) << 6) | (bytes[3] & 0x3fU);
	if ((codepoint >= 0x10000U) && (codepoint <= 0x10ffffU)) {
	    consumed = 4;
	} else {
	    codepoint = 0xfffdU;
	}
    }
    if ((sizeof(wchar_t) < 4U) && (codepoint > 0xffffU)) {
	codepoint = 0xfffdU;
    }
    if (codepointPtr != NULL) {
	*codepointPtr = codepoint;
    }
    return consumed;
}

int
BrowserWideCharCountFromUtf8(
    const char *utf8,
    int utf8Length)
{
    const unsigned char *bytes = (const unsigned char *)utf8;
    int count = 0;
    int offset = 0;

    if ((bytes == NULL) || (utf8Length <= 0)) {
	return 0;
    }
    while (offset < utf8Length) {
	int consumed = BrowserUtf8DecodeOneCounted(bytes + offset,
		utf8Length - offset, NULL);

	if (consumed <= 0) {
	    break;
	}
	offset += consumed;
	count++;
    }
    return count;
}

int
BrowserWideCharsFromUtf8(
    const char *utf8,
    int utf8Length,
    wchar_t *buffer,
    int wchars)
{
    const unsigned char *bytes = (const unsigned char *)utf8;
    int offset = 0;
    int out = 0;

    if ((bytes == NULL) || (utf8Length <= 0) || (buffer == NULL)
	    || (wchars <= 0)) {
	return 0;
    }
    while ((offset < utf8Length) && (out < wchars)) {
	unsigned int codepoint;
	int consumed = BrowserUtf8DecodeOneCounted(bytes + offset,
		utf8Length - offset, &codepoint);

	if (consumed <= 0) {
	    break;
	}
	buffer[out++] = (wchar_t)codepoint;
	offset += consumed;
    }
    return out;
}

wchar_t *
BrowserWideStringFromUtf8(
    const char *utf8)
{
    const unsigned char *cursor = (const unsigned char *)utf8;
    size_t capacity;
    wchar_t *wide;
    size_t out = 0;

    if (utf8 == NULL) {
	utf8 = "";
	cursor = (const unsigned char *)utf8;
    }
    capacity = strlen(utf8) + 1U;
    wide = (wchar_t *)ckalloc(sizeof(wchar_t) * capacity);
    while (*cursor != '\0') {
	unsigned int codepoint = BrowserUtf8DecodeOne(&cursor);

	if ((sizeof(wchar_t) < 4U) && (codepoint > 0xffffU)) {
	    codepoint = 0xfffdU;
	}
	wide[out++] = (wchar_t)codepoint;
    }
    wide[out] = 0;
    return wide;
}
