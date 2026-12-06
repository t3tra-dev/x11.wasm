#include "XlibInt.h"

int
BrowserParseHexComponent(
    const char *string,
    size_t digits,
    unsigned int *valuePtr)
{
    size_t i;
    unsigned int value = 0;

    for (i = 0; i < digits; i++) {
	int digit = BrowserHexDigit(string[i]);

	if (digit < 0) {
	    return 0;
	}
	value = (value << 4) | (unsigned int)digit;
    }
    *valuePtr = value;
    return 1;
}

int
BrowserParseRgbHexSpec(
    const char *string,
    unsigned int *redPtr,
    unsigned int *greenPtr,
    unsigned int *bluePtr)
{
    unsigned int values[3];
    int component;

    for (component = 0; component < 3; component++) {
	const char *start = string;
	size_t digits = 0;
	unsigned int maxValue;

	while ((digits < 4) && (BrowserHexDigit(string[digits]) >= 0)) {
	    digits++;
	}
	if ((digits < 1)
		|| !BrowserParseHexComponent(start, digits,
			&values[component])) {
	    return 0;
	}
	/* rgb: scales each independently sized component to the full range. */
	maxValue = (1U << (4 * digits)) - 1U;
	values[component] = (values[component] * 0xffffU + maxValue / 2U) / maxValue;
	string += digits;
	if (component < 2) {
	    if (*string != '/') {
		return 0;
	    }
	    string++;
	} else if (*string != '\0') {
	    return 0;
	}
    }
    *redPtr = values[0];
    *greenPtr = values[1];
    *bluePtr = values[2];
    return 1;
}

int
BrowserParseRgbiComponent(
    const char **cursorPtr,
    unsigned int *valuePtr)
{
    const char *cursor = *cursorPtr;
    double value = 0.0;
    double scale = 0.1;
    int sawDigit = 0;

    while (isdigit((unsigned char)*cursor)) {
	value = value * 10.0 + (double)(*cursor - '0');
	cursor++;
	sawDigit = 1;
    }
    if (*cursor == '.') {
	cursor++;
	while (isdigit((unsigned char)*cursor)) {
	    value += scale * (double)(*cursor - '0');
	    scale *= 0.1;
	    cursor++;
	    sawDigit = 1;
	}
    }
    if (!sawDigit || (value < 0.0) || (value > 1.0)) {
	return 0;
    }
    *valuePtr = (unsigned int)(value * 65535.0 + 0.5);
    *cursorPtr = cursor;
    return 1;
}

int
BrowserParseRgbiSpec(
    const char *string,
    unsigned int *redPtr,
    unsigned int *greenPtr,
    unsigned int *bluePtr)
{
    unsigned int values[3];
    int component;

    for (component = 0; component < 3; component++) {
	if (!BrowserParseRgbiComponent(&string, &values[component])) {
	    return 0;
	}
	if (component < 2) {
	    if (*string != '/') {
		return 0;
	    }
	    string++;
	} else if (*string != '\0') {
	    return 0;
	}
    }
    *redPtr = values[0];
    *greenPtr = values[1];
    *bluePtr = values[2];
    return 1;
}
