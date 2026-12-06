#include "XlibInt.h"

char *
XKeysymToString(
    KeySym keySym)
{
    static char buffer[16];
    unsigned int codepoint;
    size_t i;

    if ((keySym >= XK_F1) && (keySym <= XK_F35)) {
	snprintf(buffer, sizeof(buffer), "F%lu",
		(unsigned long)(keySym - XK_F1 + 1));
	return buffer;
    }
    if ((keySym >= XK_KP_0) && (keySym <= XK_KP_9)) {
	snprintf(buffer, sizeof(buffer), "KP_%lu",
		(unsigned long)(keySym - XK_KP_0));
	return buffer;
    }
    for (i = 0; i < x11wasm_browserKeySymNameCount;
	    i++) {
	if (keySym == x11wasm_browserKeySymNames[i].keySym) {
	    return (char *)x11wasm_browserKeySymNames[i].name;
	}
    }
    if ((keySym >= 0x21) && (keySym <= 0x7e)) {
	buffer[0] = (char)keySym;
	buffer[1] = '\0';
	return buffer;
    }
    if (BrowserIsUnicodeKeySym(keySym)) {
	codepoint = ((unsigned int)keySym & 0x00ffffffU);
	if (BrowserIsAlgorithmicUnicodeCodepoint(codepoint)) {
	    if (codepoint <= 0xffffU) {
		snprintf(buffer, sizeof(buffer), "U%04X", codepoint);
	    } else {
		snprintf(buffer, sizeof(buffer), "U%08X", codepoint);
	    }
	    return buffer;
	}
    } else if (BrowserIsAlgorithmicUnicodeCodepoint((unsigned int)keySym)
	    && ((unsigned int)keySym >= 0xa0U)
	    && ((unsigned int)keySym <= 0xffU)) {
	snprintf(buffer, sizeof(buffer), "U%04X", (unsigned int)keySym);
	return buffer;
    }
    return NULL;
}
