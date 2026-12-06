#include "XlibInt.h"

int
BrowserIsAlgorithmicUnicodeCodepoint(
    unsigned int codepoint)
{
    if (codepoint > 0x10ffffU) {
	return 0;
    }
    if ((codepoint >= 0xd800U) && (codepoint <= 0xdfffU)) {
	return 0;
    }
    return (((codepoint >= 0x20U) && (codepoint <= 0x7eU))
	    || (codepoint >= 0xa0U));
}

int
BrowserParseKeySymHex(
    const char *string,
    size_t minDigits,
    size_t maxDigits,
    unsigned long *valuePtr)
{
    size_t digits = 0;
    unsigned long value = 0;

    while ((digits < maxDigits) && (BrowserHexDigit(string[digits]) >= 0)) {
	int digit = BrowserHexDigit(string[digits]);

	if (value > ((ULONG_MAX - (unsigned long)digit) / 16UL)) {
	    return 0;
	}
	value = (value << 4) | (unsigned long)digit;
	digits++;
    }
    if ((digits < minDigits) || (string[digits] != '\0')) {
	return 0;
    }
    *valuePtr = value;
    return 1;
}
