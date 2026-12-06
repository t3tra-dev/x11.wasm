#include "XlibInt.h"
#include "callbacks.h"

int
BrowserTestExternalClipboardTarget(
    Atom target,
    Atom expectedType,
    const unsigned char *expectedBytes,
    unsigned long expectedByteCount,
    const char *expectedUtf8)
{
    Atom actualType = None;
    Atom property;
    XEvent event;
    XTextProperty textProp;
    unsigned char *data = NULL;
    char **textList = NULL;
    int textCount = -1;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    int ok = 0;

    property = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_TEST_CLIPBOARD_TARGET", False);
    BrowserClearEventQueue();
    (void)XDeleteProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    property);
    (void)XConvertSelection(&x11wasm_browserDisplay.display,
	    BrowserClipboardSelectionAtom(), target, property,
	    x11wasm_browserDisplay.rootWindow, CurrentTime);
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != SelectionNotify)
	    || (event.xselection.selection != BrowserClipboardSelectionAtom())
	    || (event.xselection.target != target)
	    || (event.xselection.property != property)) {
	goto cleanup;
    }
    if (XGetWindowProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    property, 0, 4096, False, AnyPropertyType, &actualType,
	    &actualFormat, &nitems, &bytesAfter, &data) != Success) {
	goto cleanup;
    }
    if ((actualType != expectedType) || (actualFormat != 8)
	    || (bytesAfter != 0)) {
	goto cleanup;
    }
    if (expectedBytes != NULL) {
	if ((nitems != expectedByteCount)
		|| ((expectedByteCount > 0)
			&& (memcmp(data, expectedBytes,
				(size_t)expectedByteCount) != 0))) {
	    goto cleanup;
	}
    }
    if (expectedUtf8 != NULL) {
	memset(&textProp, 0, sizeof(textProp));
	textProp.value = data;
	textProp.encoding = actualType;
	textProp.format = actualFormat;
	textProp.nitems = nitems;
	if ((Xutf8TextPropertyToTextList(&x11wasm_browserDisplay.display, &textProp,
		&textList, &textCount) != Success)
		|| (textCount != 1) || (textList == NULL)
		|| (textList[0] == NULL)
		|| (strcmp(textList[0], expectedUtf8) != 0)) {
	    goto cleanup;
	}
    }
    ok = 1;

cleanup:
    if (textList != NULL) {
	XFreeStringList(textList);
    }
    if (data != NULL) {
	XFree(data);
    }
    (void)XDeleteProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    property);
    return ok;
}

static int
BrowserTestPropertyAtomListContains(
    const unsigned char *data,
    unsigned long count,
    Atom atom)
{
    unsigned long i;

    for (i = 0; i < count; i++) {
	if (BrowserPropertyAtomAt(data, i) == atom) {
	    return 1;
	}
    }
    return 0;
}

static int
BrowserTestExternalClipboardTargetList(void)
{
    Atom actualType = None;
    Atom property;
    XEvent event;
    unsigned char *data = NULL;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    int ok = 0;

    property = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_TEST_CLIPBOARD_TARGET_LIST", False);
    BrowserClearEventQueue();
    (void)XDeleteProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    property);
    (void)XConvertSelection(&x11wasm_browserDisplay.display,
	    BrowserClipboardSelectionAtom(), BrowserTargetsAtom(), property,
	    x11wasm_browserDisplay.rootWindow, CurrentTime);
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != SelectionNotify)
	    || (event.xselection.selection != BrowserClipboardSelectionAtom())
	    || (event.xselection.target != BrowserTargetsAtom())
	    || (event.xselection.property != property)) {
	goto cleanup;
    }
    if (XGetWindowProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    property, 0, 4096, False, XA_ATOM, &actualType, &actualFormat,
	    &nitems, &bytesAfter, &data) != Success) {
	goto cleanup;
    }
    if ((actualType != XA_ATOM) || (actualFormat != 32)
	    || (bytesAfter != 0) || (nitems != 8)
	    || !BrowserTestPropertyAtomListContains(data, nitems,
		    XA_STRING)
	    || !BrowserTestPropertyAtomListContains(data, nitems,
		    BrowserUtf8StringAtom())
	    || !BrowserTestPropertyAtomListContains(data, nitems,
		    BrowserTextAtom())
	    || !BrowserTestPropertyAtomListContains(data, nitems,
		    BrowserCompoundTextAtom())
	    || !BrowserTestPropertyAtomListContains(data, nitems,
		    BrowserLengthAtom())
	    || !BrowserTestPropertyAtomListContains(data, nitems,
		    BrowserTargetsAtom())
	    || !BrowserTestPropertyAtomListContains(data, nitems,
		    BrowserTimestampAtom())
	    || !BrowserTestPropertyAtomListContains(data, nitems,
		    BrowserMultipleAtom())) {
	goto cleanup;
    }
    ok = 1;

cleanup:
    if (data != NULL) {
	XFree(data);
    }
    (void)XDeleteProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    property);
    return ok;
}

static int
BrowserTestExternalClipboardLength(
    unsigned int expectedLength)
{
    Atom actualType = None;
    Atom property;
    XEvent event;
    unsigned char *data = NULL;
    unsigned int actualLength = 0;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    int ok = 0;

    property = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_TEST_CLIPBOARD_LENGTH", False);
    BrowserClearEventQueue();
    (void)XDeleteProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    property);
    (void)XConvertSelection(&x11wasm_browserDisplay.display,
	    BrowserClipboardSelectionAtom(), BrowserLengthAtom(), property,
	    x11wasm_browserDisplay.rootWindow, CurrentTime);
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != SelectionNotify)
	    || (event.xselection.selection != BrowserClipboardSelectionAtom())
	    || (event.xselection.target != BrowserLengthAtom())
	    || (event.xselection.property != property)) {
	goto cleanup;
    }
    if (XGetWindowProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    property, 0, 1, False, AnyPropertyType, &actualType,
	    &actualFormat, &nitems, &bytesAfter, &data) != Success) {
	goto cleanup;
    }
    if ((actualType != XA_INTEGER) || (actualFormat != 32)
	    || (nitems != 1) || (bytesAfter != 0) || (data == NULL)) {
	goto cleanup;
    }
    memcpy(&actualLength, data, sizeof(actualLength));
    if (actualLength != expectedLength) {
	goto cleanup;
    }
    ok = 1;

cleanup:
    if (data != NULL) {
	XFree(data);
    }
    (void)XDeleteProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    property);
    return ok;
}

static int
BrowserTestExternalClipboardMultiple(
    const unsigned char *expectedString,
    unsigned long expectedStringCount,
    const unsigned char *expectedUtf8,
    unsigned long expectedUtf8Count,
    unsigned int expectedLength)
{
    Atom actualType = None;
    Atom multipleProperty;
    Atom stringProperty;
    Atom utf8Property;
    Atom timestampProperty;
    Atom lengthProperty;
    Atom unsupportedProperty;
    Atom unsupportedTarget;
    XEvent event;
    unsigned int pairs[12];
    unsigned char *data = NULL;
    int actualFormat = 0;
    unsigned int actualLength = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    int ok = 0;

    multipleProperty = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_TEST_CLIPBOARD_MULTIPLE", False);
    stringProperty = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_TEST_CLIPBOARD_MULTIPLE_STRING", False);
    utf8Property = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_TEST_CLIPBOARD_MULTIPLE_UTF8", False);
    timestampProperty = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_TEST_CLIPBOARD_MULTIPLE_TIMESTAMP", False);
    lengthProperty = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_TEST_CLIPBOARD_MULTIPLE_LENGTH", False);
    unsupportedProperty = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_TEST_CLIPBOARD_MULTIPLE_UNSUPPORTED_PROPERTY", False);
    unsupportedTarget = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_TEST_CLIPBOARD_MULTIPLE_UNSUPPORTED_TARGET", False);

    pairs[0] = (unsigned int)XA_STRING;
    pairs[1] = (unsigned int)stringProperty;
    pairs[2] = (unsigned int)BrowserUtf8StringAtom();
    pairs[3] = (unsigned int)utf8Property;
    pairs[4] = (unsigned int)BrowserTimestampAtom();
    pairs[5] = (unsigned int)timestampProperty;
    pairs[6] = (unsigned int)unsupportedTarget;
    pairs[7] = (unsigned int)unsupportedProperty;
    pairs[8] = (unsigned int)BrowserTextAtom();
    pairs[9] = (unsigned int)None;
    pairs[10] = (unsigned int)BrowserLengthAtom();
    pairs[11] = (unsigned int)lengthProperty;

    BrowserClearEventQueue();
    (void)XDeleteProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    multipleProperty);
    (void)XDeleteProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    stringProperty);
    (void)XDeleteProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    utf8Property);
    (void)XDeleteProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    timestampProperty);
    (void)XDeleteProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    lengthProperty);
    (void)XDeleteProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    unsupportedProperty);

    (void)XChangeProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    multipleProperty, BrowserAtomPairAtom(), 32, PropModeReplace,
	    (const unsigned char *)pairs, (int)(sizeof(pairs) / sizeof(pairs[0])));
    (void)XConvertSelection(&x11wasm_browserDisplay.display,
	    BrowserClipboardSelectionAtom(), BrowserMultipleAtom(),
	    multipleProperty, x11wasm_browserDisplay.rootWindow, CurrentTime);
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != SelectionNotify)
	    || (event.xselection.selection != BrowserClipboardSelectionAtom())
	    || (event.xselection.target != BrowserMultipleAtom())
	    || (event.xselection.property != multipleProperty)) {
	goto cleanup;
    }

    if (XGetWindowProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    multipleProperty, 0, 16, False, BrowserAtomPairAtom(),
	    &actualType, &actualFormat, &nitems, &bytesAfter, &data)
	    != Success) {
	goto cleanup;
    }
    if ((actualType != BrowserAtomPairAtom()) || (actualFormat != 32)
	    || (nitems != 12) || (bytesAfter != 0)
	    || (BrowserPropertyAtomAt(data, 0) != XA_STRING)
	    || (BrowserPropertyAtomAt(data, 1) != stringProperty)
	    || (BrowserPropertyAtomAt(data, 2) != BrowserUtf8StringAtom())
	    || (BrowserPropertyAtomAt(data, 3) != utf8Property)
	    || (BrowserPropertyAtomAt(data, 4) != BrowserTimestampAtom())
	    || (BrowserPropertyAtomAt(data, 5) != timestampProperty)
	    || (BrowserPropertyAtomAt(data, 6) != unsupportedTarget)
	    || (BrowserPropertyAtomAt(data, 7) != None)
	    || (BrowserPropertyAtomAt(data, 8) != BrowserTextAtom())
	    || (BrowserPropertyAtomAt(data, 9) != None)
	    || (BrowserPropertyAtomAt(data, 10) != BrowserLengthAtom())
	    || (BrowserPropertyAtomAt(data, 11) != lengthProperty)) {
	goto cleanup;
    }
    XFree(data);
    data = NULL;

    actualType = None;
    actualFormat = 0;
    nitems = 0;
    bytesAfter = 0;
    if (XGetWindowProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    stringProperty, 0, 4096, False, AnyPropertyType, &actualType,
	    &actualFormat, &nitems, &bytesAfter, &data) != Success) {
	goto cleanup;
    }
    if ((actualType != XA_STRING) || (actualFormat != 8)
	    || (nitems != expectedStringCount) || (bytesAfter != 0)
	    || ((expectedStringCount > 0)
		    && (memcmp(data, expectedString,
			    (size_t)expectedStringCount) != 0))) {
	goto cleanup;
    }
    XFree(data);
    data = NULL;

    actualType = None;
    actualFormat = 0;
    nitems = 0;
    bytesAfter = 0;
    if (XGetWindowProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    utf8Property, 0, 4096, False, AnyPropertyType, &actualType,
	    &actualFormat, &nitems, &bytesAfter, &data) != Success) {
	goto cleanup;
    }
    if ((actualType != BrowserUtf8StringAtom()) || (actualFormat != 8)
	    || (nitems != expectedUtf8Count) || (bytesAfter != 0)
	    || ((expectedUtf8Count > 0)
		    && (memcmp(data, expectedUtf8,
			    (size_t)expectedUtf8Count) != 0))) {
	goto cleanup;
    }
    XFree(data);
    data = NULL;

    actualType = None;
    actualFormat = 0;
    nitems = 0;
    bytesAfter = 0;
    if (XGetWindowProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    timestampProperty, 0, 1, False, AnyPropertyType, &actualType,
	    &actualFormat, &nitems, &bytesAfter, &data) != Success) {
	goto cleanup;
    }
    if ((actualType != XA_INTEGER) || (actualFormat != 32)
	    || (nitems != 1) || (bytesAfter != 0)) {
	goto cleanup;
    }
    XFree(data);
    data = NULL;

    actualType = None;
    actualFormat = 0;
    nitems = 0;
    bytesAfter = 0;
    if (XGetWindowProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    lengthProperty, 0, 1, False, AnyPropertyType, &actualType,
	    &actualFormat, &nitems, &bytesAfter, &data) != Success) {
	goto cleanup;
    }
    if ((actualType != XA_INTEGER) || (actualFormat != 32)
	    || (nitems != 1) || (bytesAfter != 0) || (data == NULL)) {
	goto cleanup;
    }
    memcpy(&actualLength, data, sizeof(actualLength));
    if (actualLength != expectedLength) {
	goto cleanup;
    }
    ok = 1;

cleanup:
    if (data != NULL) {
	XFree(data);
    }
    (void)XDeleteProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    multipleProperty);
    (void)XDeleteProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    stringProperty);
    (void)XDeleteProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    utf8Property);
    (void)XDeleteProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    timestampProperty);
    (void)XDeleteProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    lengthProperty);
    (void)XDeleteProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    unsupportedProperty);
    return ok;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestExternalClipboardTargets(void)
{
    static const char latin1Utf8[] = "caf\303\251";
    static const unsigned char latin1String[] = {'c', 'a', 'f', 0xe9};
    static const unsigned char latin1Utf8Bytes[] = {
	'c', 'a', 'f', 0xc3, 0xa9
    };
    static const char unicodeUtf8[] = "kana \343\201\202";
    int result = 1;

    BrowserInitDisplay();
    (void)XSetSelectionOwner(&x11wasm_browserDisplay.display,
	    BrowserClipboardSelectionAtom(), None, CurrentTime);
    BrowserSetExternalClipboardText(latin1Utf8, -1);
    if (!BrowserTestExternalClipboardTarget(XA_STRING, XA_STRING,
	    latin1String, (unsigned long)sizeof(latin1String), latin1Utf8)) {
	result = 10;
	goto cleanup;
    }
    if (!BrowserTestExternalClipboardTarget(BrowserUtf8StringAtom(),
	    BrowserUtf8StringAtom(), latin1Utf8Bytes,
	    (unsigned long)sizeof(latin1Utf8Bytes), latin1Utf8)) {
	result = 11;
	goto cleanup;
    }
    if (!BrowserTestExternalClipboardTarget(BrowserTextAtom(), XA_STRING,
	    latin1String, (unsigned long)sizeof(latin1String), latin1Utf8)) {
	result = 12;
	goto cleanup;
    }
    if (!BrowserTestExternalClipboardTarget(BrowserCompoundTextAtom(),
	    BrowserCompoundTextAtom(), NULL, 0, latin1Utf8)) {
	result = 13;
	goto cleanup;
    }
    if (!BrowserTestExternalClipboardTargetList()) {
	result = 17;
	goto cleanup;
    }
    if (!BrowserTestExternalClipboardLength(
	    (unsigned int)sizeof(latin1Utf8Bytes))) {
	result = 18;
	goto cleanup;
    }
    if (!BrowserTestExternalClipboardMultiple(latin1String,
	    (unsigned long)sizeof(latin1String), latin1Utf8Bytes,
	    (unsigned long)sizeof(latin1Utf8Bytes),
	    (unsigned int)sizeof(latin1Utf8Bytes))) {
	result = 16;
	goto cleanup;
    }

    BrowserSetExternalClipboardText(unicodeUtf8, -1);
    if (!BrowserTestExternalClipboardLength((unsigned int)strlen(unicodeUtf8))) {
	result = 19;
	goto cleanup;
    }
    if (!BrowserTestExternalClipboardTarget(BrowserTextAtom(),
	    BrowserCompoundTextAtom(), NULL, 0, unicodeUtf8)) {
	result = 14;
	goto cleanup;
    }
    if (!BrowserTestExternalClipboardTarget(XA_STRING,
	    BrowserUtf8StringAtom(), (const unsigned char *)unicodeUtf8,
	    (unsigned long)strlen(unicodeUtf8), unicodeUtf8)) {
	result = 15;
	goto cleanup;
    }

cleanup:
    BrowserClearExternalClipboardText();
    BrowserClearEventQueue();
    return result;
}
