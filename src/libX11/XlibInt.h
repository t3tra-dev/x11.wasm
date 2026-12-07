/*
 * XlibInt.h --
 *
 *	Internal declarations shared by the x11.wasm libX11 compatibility
 *	layer translation units.
 */

#ifndef X11WASM_LIBX11_XLIBINT_H
#define X11WASM_LIBX11_XLIBINT_H

#include "X11Wasm/Browser.h"

#include <ctype.h>
#include <limits.h>
#include <locale.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <wchar.h>

#include <X11/Xatom.h>
#include <X11/cursorfont.h>
#include <X11/extensions/scrnsaver.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#else
#define EMSCRIPTEN_KEEPALIVE
#endif

#ifndef c_class
#define c_class class
#endif
#ifndef UCHAR
#define UCHAR(c) ((unsigned char)(c))
#endif

#include "browser/Protocol.h"
#include "browser/Extensions.h"
#include "browser/Server.h"
#include "browser/Events.h"
#include "browser/Input.h"
#include "browser/Window.h"
#include "browser/Color.h"
#include "browser/Graphics.h"
#include "browser/Fonts.h"
#include "browser/Properties.h"
#include "browser/Bridge.h"

typedef void (*_XInternalConnectionProc)(Display *, int, XPointer);
Status _XRegisterInternalConnection(Display *, int, _XInternalConnectionProc, XPointer);
void _XUnregisterInternalConnection(Display *, int);

/* Shared scalar validation and string helpers. */
int BrowserBadMatchOrError(
    Display **displayPtr,
    XID resource,
    unsigned char requestCode);
unsigned short BrowserClampUShort(
    unsigned int value);
short BrowserClampShort(
    int value);
void BrowserCopyString(
    char *buffer,
    int length,
    const char *string);
void BrowserDStringAppendHexByte(
    X11WasmDString *dsPtr,
    unsigned char byte);
char *BrowserDupCountedString(
    const unsigned char *string,
    int maxLength);
char *BrowserDupString(
    const char *string);
int BrowserHasCasePrefix(
    const char *string,
    const char *prefix);
int BrowserHexDigit(
    int ch);
int BrowserValidateCard16(
    Display **displayPtr,
    long value,
    int allowZero,
    unsigned char requestCode);
int BrowserValidateBool(
    Display **displayPtr,
    int value,
    unsigned char requestCode);
int BrowserValidateCountedList(
    Display **displayPtr,
    const void *items,
    int count,
    unsigned char requestCode);
int BrowserValueOrError(
    Display **displayPtr,
    long value,
    int valid,
    unsigned char requestCode);

#endif /* X11WASM_LIBX11_XLIBINT_H */
