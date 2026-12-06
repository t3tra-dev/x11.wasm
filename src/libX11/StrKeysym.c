#include "XlibInt.h"

KeySym
XStringToKeysym(
    _Xconst char *name)
{
    unsigned long value;
    size_t i;

    if ((name == NULL) || (name[0] == '\0')) {
	return NoSymbol;
    }
    if (name[1] == '\0') {
	return (KeySym)(unsigned char)name[0];
    }
    if ((name[0] == 'F') && (name[1] >= '1') && (name[1] <= '9')) {
	int number = 0;
	const char *p;

	for (p = name + 1; *p != '\0'; p++) {
	    if ((*p < '0') || (*p > '9')) {
		number = 0;
		break;
	    }
	    number = number * 10 + (*p - '0');
	}
	if ((number >= 1) && (number <= 35)) {
	    return XK_F1 + (KeySym)(number - 1);
	}
    }
    if ((strncmp(name, "KP_", 3) == 0) && (name[3] >= '0')
	    && (name[3] <= '9') && (name[4] == '\0')) {
	return XK_KP_0 + (KeySym)(name[3] - '0');
    }
    if ((name[0] == 'U')
	    && BrowserParseKeySymHex(name + 1, 4, 8, &value)
	    && BrowserIsAlgorithmicUnicodeCodepoint((unsigned int)value)) {
	return BrowserKeySymFromCodepoint((unsigned int)value);
    }
    if ((name[0] == '0') && ((name[1] == 'x') || (name[1] == 'X'))
	    && BrowserParseKeySymHex(name + 2, 1, 8, &value)) {
	return (KeySym)value;
    }
    for (i = 0; i < x11wasm_browserKeySymNameCount;
	    i++) {
	if (strcmp(name, x11wasm_browserKeySymNames[i].name) == 0) {
	    return x11wasm_browserKeySymNames[i].keySym;
	}
    }
    return NoSymbol;
}
