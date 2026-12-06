#include "XlibInt.h"

int
BrowserParseColor(
    const char *name,
    XColor *colorPtr)
{
    unsigned int red = 0, green = 0, blue = 0;
    char normalized[64];
    size_t normalizedLength = 0;
    size_t i;

    if ((name == NULL) || (colorPtr == NULL)) {
	return 0;
    }

    if (name[0] == '#') {
	size_t length = strlen(name + 1);
	size_t componentDigits = length / 3;
	unsigned int shift;

	if (((length % 3) != 0) || (componentDigits < 1)
		|| (componentDigits > 4)) {
	    return 0;
	}
	if (!BrowserParseHexComponent(name + 1, componentDigits, &red)
		|| !BrowserParseHexComponent(name + 1 + componentDigits,
			componentDigits, &green)
		|| !BrowserParseHexComponent(name + 1 + 2 * componentDigits,
			componentDigits, &blue)) {
	    return 0;
	}
	/* The historical # forms put the supplied digits in the high bits. */
	shift = 4U * (4U - componentDigits);
	red <<= shift;
	green <<= shift;
	blue <<= shift;
    } else if (BrowserHasCasePrefix(name, "rgb:")) {
	if (!BrowserParseRgbHexSpec(name + 4, &red, &green, &blue)) {
	    return 0;
	}
    } else if (BrowserHasCasePrefix(name, "rgbi:")) {
	if (!BrowserParseRgbiSpec(name + 5, &red, &green, &blue)) {
	    return 0;
	}
    } else {
	for (i = 0; name[i] != '\0'; i++) {
	    unsigned char ch = (unsigned char)name[i];

	    if ((ch == ' ') || (ch == '_') || (ch == '-')) {
		continue;
	    }
	    if (normalizedLength + 1 >= sizeof(normalized)) {
		return 0;
	    }
	    normalized[normalizedLength++] = (char)tolower(ch);
	}
	normalized[normalizedLength] = '\0';
	for (i = 0; i < x11wasm_browserNamedColorCount;
		i++) {
	    if (strcmp(normalized, x11wasm_browserNamedColors[i].name) == 0) {
		red = x11wasm_browserNamedColors[i].red;
		green = x11wasm_browserNamedColors[i].green;
		blue = x11wasm_browserNamedColors[i].blue;
		break;
	    }
	}
	if (i == x11wasm_browserNamedColorCount) {
	    const char *suffix = NULL;

	    if (strncmp(normalized, "gray", 4) == 0) {
		suffix = normalized + 4;
	    } else if (strncmp(normalized, "grey", 4) == 0) {
		suffix = normalized + 4;
	    }
	    if ((suffix != NULL) && (*suffix != '\0')) {
		int percent = 0;
		int byte;

		for (i = 0; suffix[i] != '\0'; i++) {
		    if (!isdigit((unsigned char)suffix[i])) {
			return 0;
		    }
		    percent = percent * 10 + (suffix[i] - '0');
		    if (percent > 100) {
			return 0;
		    }
		}
		byte = percent * 255 / 100;
		red = green = blue = (unsigned int)byte * 257U;
	    } else {
		return 0;
	    }
	}
    }

    colorPtr->red = (unsigned short)red;
    colorPtr->green = (unsigned short)green;
    colorPtr->blue = (unsigned short)blue;
    colorPtr->flags = DoRed | DoGreen | DoBlue;
    colorPtr->pixel = ((unsigned long)(red >> 8) << 16)
	    | ((unsigned long)(green >> 8) << 8) | (unsigned long)(blue >> 8);
    colorPtr->pad = 0;
    return 1;
}
