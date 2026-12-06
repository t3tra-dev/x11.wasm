#include "XlibInt.h"

static int
BrowserReadGeometryUnsignedInteger(
    const char **cursorPtr,
    int *valuePtr)
{
    const char *cursor = *cursorPtr;
    long value = 0;
    int sawDigit = 0;

    while ((*cursor >= '0') && (*cursor <= '9')) {
	if (value <= (LONG_MAX - 9L) / 10L) {
	    value = (value * 10L) + (long)(*cursor - '0');
	}
	cursor++;
	sawDigit = 1;
    }
    if (!sawDigit) {
	return 0;
    }
    if (value > INT_MAX) {
	value = INT_MAX;
    }

    *cursorPtr = cursor;
    *valuePtr = (int)value;
    return 1;
}

int
XParseGeometry(
    _Xconst char *string,
    int *xReturn,
    int *yReturn,
    unsigned int *widthReturn,
    unsigned int *heightReturn)
{
    const char *cursor;
    int value = 0;
    int mask = NoValue;
    int x = 0;
    int y = 0;
    unsigned int width = 0;
    unsigned int height = 0;

    if ((string == NULL) || (string[0] == '\0')) {
	return NoValue;
    }
    cursor = string;
    if (*cursor == '=') {
	cursor++;
    }

    if ((*cursor != '+') && (*cursor != '-') && (*cursor != 'x')
	    && (*cursor != 'X')) {
	if (!BrowserReadGeometryUnsignedInteger(&cursor, &value)) {
	    return NoValue;
	}
	width = (unsigned int)value;
	mask |= WidthValue;
    }

    if ((*cursor == 'x') || (*cursor == 'X')) {
	cursor++;
	if (!BrowserReadGeometryUnsignedInteger(&cursor, &value)) {
	    return NoValue;
	}
	height = (unsigned int)value;
	mask |= HeightValue;
    }

    if ((*cursor == '+') || (*cursor == '-')) {
	if (*cursor == '-') {
	    cursor++;
	    if (!BrowserReadGeometryUnsignedInteger(&cursor, &value)) {
		return NoValue;
	    }
	    x = -value;
	    mask |= XNegative;
	} else {
	    cursor++;
	    if (!BrowserReadGeometryUnsignedInteger(&cursor, &value)) {
		return NoValue;
	    }
	    x = value;
	}
	mask |= XValue;

	if ((*cursor == '+') || (*cursor == '-')) {
	    if (*cursor == '-') {
		cursor++;
		if (!BrowserReadGeometryUnsignedInteger(&cursor, &value)) {
		    return NoValue;
		}
		y = -value;
		mask |= YNegative;
	    } else {
		cursor++;
		if (!BrowserReadGeometryUnsignedInteger(&cursor, &value)) {
		    return NoValue;
		}
		y = value;
	    }
	    mask |= YValue;
	}
    }

    if (*cursor != '\0') {
	return NoValue;
    }
    if ((mask & XValue) && (xReturn != NULL)) {
	*xReturn = x;
    }
    if ((mask & YValue) && (yReturn != NULL)) {
	*yReturn = y;
    }
    if ((mask & WidthValue) && (widthReturn != NULL)) {
	*widthReturn = width;
    }
    if ((mask & HeightValue) && (heightReturn != NULL)) {
	*heightReturn = height;
    }
    return mask;
}
