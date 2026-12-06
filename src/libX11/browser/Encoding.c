#include "XlibInt.h"

X11WasmEncoding
X11WasmGetEncoding(
    const char *name)
{
    (void)name;
    return (X11WasmEncoding)1;
}

void
X11WasmFreeEncoding(
    X11WasmEncoding encoding)
{
    (void)encoding;
}

char *
X11WasmExternalToUtfDString(
    X11WasmEncoding encoding,
    const char *src,
    int srcLen,
    X11WasmDString *dsPtr)
{
    (void)encoding;
    X11WasmDStringInit(dsPtr);
    return X11WasmDStringAppend(dsPtr, src, srcLen);
}

char *
X11WasmUtfToExternalDString(
    X11WasmEncoding encoding,
    const char *src,
    int srcLen,
    X11WasmDString *dsPtr)
{
    (void)encoding;
    X11WasmDStringInit(dsPtr);
    return X11WasmDStringAppend(dsPtr, src, srcLen);
}

int
X11WasmUtfToCodepoint(
    const char *src,
    X11WasmCodepoint *chPtr)
{
    unsigned char b0, b1, b2, b3;
    X11WasmCodepoint ch = 0xfffdU;
    int length = 1;

    if ((src == NULL) || (src[0] == '\0')) {
	if (chPtr != NULL) {
	    *chPtr = 0;
	}
	return 0;
    }
    b0 = UCHAR(src[0]);
    if (b0 < 0x80U) {
	ch = b0;
    } else if ((b0 >= 0xc2U) && (b0 <= 0xdfU)) {
	b1 = UCHAR(src[1]);
	if ((b1 & 0xc0U) == 0x80U) {
	    ch = (X11WasmCodepoint)(((b0 & 0x1fU) << 6)
		    | (b1 & 0x3fU));
	    length = 2;
	}
    } else if ((b0 >= 0xe0U) && (b0 <= 0xefU)) {
	b1 = UCHAR(src[1]);
	if ((b1 & 0xc0U) == 0x80U) {
	    b2 = UCHAR(src[2]);
	} else {
	    b2 = 0;
	}
	if ((b2 & 0xc0U) == 0x80U) {
	    ch = (X11WasmCodepoint)(((b0 & 0x0fU) << 12)
		    | ((b1 & 0x3fU) << 6)
		    | (b2 & 0x3fU));
	    if ((ch >= 0x800U) && ((ch < 0xd800U) || (ch > 0xdfffU))) {
		length = 3;
	    } else {
		ch = 0xfffdU;
	    }
	}
    } else if ((b0 >= 0xf0U) && (b0 <= 0xf4U)) {
	b1 = UCHAR(src[1]);
	if ((b1 & 0xc0U) == 0x80U) {
	    b2 = UCHAR(src[2]);
	} else {
	    b2 = 0;
	}
	if ((b2 & 0xc0U) == 0x80U) {
	    b3 = UCHAR(src[3]);
	} else {
	    b3 = 0;
	}
	if ((b3 & 0xc0U) == 0x80U) {
	    ch = (X11WasmCodepoint)(((b0 & 0x07U) << 18)
		    | ((b1 & 0x3fU) << 12)
		    | ((b2 & 0x3fU) << 6)
		    | (b3 & 0x3fU));
	    if ((ch >= 0x10000U) && (ch <= 0x10ffffU)) {
		length = 4;
	    } else {
		ch = 0xfffdU;
	    }
	}
    }
    if (chPtr != NULL) {
	*chPtr = ch;
    }
    return length;
}
