#include "XlibInt.h"

void
BrowserClearExternalClipboardText(void)
{
    if (x11wasm_externalClipboardText != NULL) {
	ckfree(x11wasm_externalClipboardText);
	x11wasm_externalClipboardText = NULL;
    }
    x11wasm_externalClipboardAvailable = 0;
    x11wasm_externalClipboardTime = CurrentTime;
}

void
BrowserSetExternalClipboardText(
    const char *utf8,
    int utf8Length)
{
    char *copy;

    if (utf8 == NULL) {
	utf8 = "";
	utf8Length = 0;
    } else if (utf8Length < 0) {
	utf8Length = (int)strlen(utf8);
    }
    copy = (char *)ckalloc((size_t)utf8Length + 1U);
    if (utf8Length > 0) {
	memcpy(copy, utf8, (size_t)utf8Length);
    }
    copy[utf8Length] = '\0';
    BrowserClearExternalClipboardText();
    x11wasm_externalClipboardText = copy;
    x11wasm_externalClipboardAvailable = 1;
    x11wasm_externalClipboardTime = x11wasm_eventTime;
}

int
BrowserSelectionTargetIsText(
    Atom target)
{
    return (target == XA_STRING) || (target == BrowserUtf8StringAtom())
	    || (target == BrowserTextAtom())
	    || (target == BrowserCompoundTextAtom());
}

void
BrowserSyncClipboardProperty(
    Atom property,
    const X11WasmProperty *propertyPtr)
{
    XTextProperty textProp;
    char **list = NULL;
    int count = 0;
    const char *text = "";

    if ((property != BrowserClipboardSelectionAtom()) || (propertyPtr == NULL)
	    || (BrowserSelectionOwnerWindow(BrowserClipboardSelectionAtom())
		== None)
	    || (propertyPtr->format != 8)
	    || !BrowserPropertyIsTextEncoding(propertyPtr->type)) {
	return;
    }
    memset(&textProp, 0, sizeof(textProp));
    textProp.value = propertyPtr->data;
    textProp.encoding = propertyPtr->type;
    textProp.format = propertyPtr->format;
    textProp.nitems = propertyPtr->nitems;
    if (!BrowserTextPropertyToUtf8StringList(&textProp, &list, &count)) {
	return;
    }
    if ((count > 0) && (list != NULL) && (list[0] != NULL)) {
	text = list[0];
    }
    (void)X11WasmJsSetClipboardText(text, (int)strlen(text));
    if (list != NULL) {
	XFreeStringList(list);
    }
}

int
BrowserExternalClipboardTextProperty(
    Atom target,
    XTextProperty *textPropPtr)
{
    char *list[1];
    XICCEncodingStyle style;
    int result;

    if (textPropPtr == NULL) {
	return XNoMemory;
    }
    memset(textPropPtr, 0, sizeof(*textPropPtr));
    if (x11wasm_externalClipboardText == NULL) {
	return XConverterNotFound;
    }
    if (target == XA_STRING) {
	style = XStringStyle;
    } else if (target == BrowserUtf8StringAtom()) {
	style = XUTF8StringStyle;
    } else if (target == BrowserTextAtom()) {
	style = XStdICCTextStyle;
    } else if (target == BrowserCompoundTextAtom()) {
	style = XCompoundTextStyle;
    } else {
	return XConverterNotFound;
    }

    list[0] = x11wasm_externalClipboardText;
    result = BrowserTextListToTextProperty(&x11wasm_browserDisplay.display, list, 1,
	    style, textPropPtr);
    if ((result == XConverterNotFound) && (target == XA_STRING)) {
	result = BrowserTextListToTextProperty(&x11wasm_browserDisplay.display, list, 1,
		XUTF8StringStyle, textPropPtr);
    }
    return result;
}

static int
BrowserStoreExternalClipboardTarget(
    Window requestor,
    Atom target,
    Atom property,
    Time time)
{
    unsigned int targets[8];
    Time timestamp = x11wasm_externalClipboardTime;

    if ((property == None) || (BrowserWindowResource(requestor) == NULL)) {
	return 0;
    }
    if (target == BrowserTargetsAtom()) {
	targets[0] = (unsigned int)XA_STRING;
	targets[1] = (unsigned int)BrowserUtf8StringAtom();
	targets[2] = (unsigned int)BrowserTextAtom();
	targets[3] = (unsigned int)BrowserCompoundTextAtom();
	targets[4] = (unsigned int)BrowserTargetsAtom();
	targets[5] = (unsigned int)BrowserTimestampAtom();
	targets[6] = (unsigned int)BrowserMultipleAtom();
	targets[7] = (unsigned int)BrowserLengthAtom();
	(void)XChangeProperty(&x11wasm_browserDisplay.display, requestor,
		property, XA_ATOM, 32, PropModeReplace,
		(const unsigned char *)targets,
		(int)(sizeof(targets) / sizeof(targets[0])));
	return 1;
    }
    if (target == BrowserTimestampAtom()) {
	unsigned int timestampValue;

	if (timestamp == CurrentTime) {
	    timestamp = BrowserSelectionEventTime(time);
	}
	timestampValue = (unsigned int)timestamp;
	(void)XChangeProperty(&x11wasm_browserDisplay.display, requestor,
		property, XA_INTEGER, 32, PropModeReplace,
		(const unsigned char *)&timestampValue, 1);
	return 1;
    }
    if (target == BrowserLengthAtom()) {
	unsigned int lengthValue = 0;

	if (x11wasm_externalClipboardText != NULL) {
	    lengthValue = (unsigned int)strlen(x11wasm_externalClipboardText);
	}
	(void)XChangeProperty(&x11wasm_browserDisplay.display, requestor,
		property, XA_INTEGER, 32, PropModeReplace,
		(const unsigned char *)&lengthValue, 1);
	return 1;
    }
    if (!BrowserSelectionTargetIsText(target)) {
	return 0;
    }
    {
	XTextProperty textProp;
	int result;

	result = BrowserExternalClipboardTextProperty(target, &textProp);
	if ((result != Success) || (textProp.nitems > (unsigned long)INT_MAX)) {
	    if (textProp.value != NULL) {
		XFree(textProp.value);
	    }
	    return 0;
	}
	(void)XChangeProperty(&x11wasm_browserDisplay.display, requestor,
		property, textProp.encoding, textProp.format,
		PropModeReplace, (const unsigned char *)textProp.value,
		(int)textProp.nitems);
	if (textProp.value != NULL) {
	    XFree(textProp.value);
	}
    }
    return 1;
}

static int
BrowserConvertExternalClipboardMultiple(
    Window requestor,
    Atom property,
    Time time)
{
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *data = NULL;
    unsigned int *pairs;
    unsigned long i;
    int ok = 0;

    if ((property == None) || (BrowserWindowResource(requestor) == NULL)) {
	return 0;
    }
    if (XGetWindowProperty(&x11wasm_browserDisplay.display, requestor, property, 0,
	    (long)(LONG_MAX / 4L), False, BrowserAtomPairAtom(), &actualType,
	    &actualFormat, &nitems, &bytesAfter, &data) != Success) {
	goto cleanup;
    }
    if ((actualType != BrowserAtomPairAtom()) || (actualFormat != 32)
	    || (bytesAfter != 0) || (data == NULL) || ((nitems % 2UL) != 0)
	    || (nitems > (unsigned long)INT_MAX)) {
	goto cleanup;
    }
    pairs = (unsigned int *)data;
    for (i = 0; i < nitems; i += 2UL) {
	Atom target = (Atom)pairs[i];
	Atom targetProperty = (Atom)pairs[i + 1UL];

	if ((target == BrowserMultipleAtom()) || (targetProperty == None)
		|| !BrowserStoreExternalClipboardTarget(requestor, target,
			targetProperty, time)) {
	    pairs[i + 1UL] = (unsigned int)None;
	}
    }
    (void)XChangeProperty(&x11wasm_browserDisplay.display, requestor, property,
	    BrowserAtomPairAtom(), 32, PropModeReplace, data, (int)nitems);
    ok = 1;

cleanup:
    if (data != NULL) {
	XFree(data);
    }
    return ok;
}

int
BrowserConvertExternalClipboardSelection(
    BrowserClient *client,
    Window requestor,
    Atom selection,
    Atom target,
    Atom property,
    Time time)
{
    Atom effectiveProperty = property;

    if ((selection != BrowserClipboardSelectionAtom())
	    || !x11wasm_externalClipboardAvailable) {
	return 0;
    }
    if (target == BrowserMultipleAtom()) {
	if (!BrowserConvertExternalClipboardMultiple(requestor, property,
		time)) {
	    return 0;
	}
	(void)BrowserQueueSelectionNotify(client, requestor, selection, target,
		property, time);
	return 1;
    }
    if (effectiveProperty == None) {
	effectiveProperty = target;
    }
    if (!BrowserStoreExternalClipboardTarget(requestor, target,
	    effectiveProperty, time)) {
	return 0;
    }
    (void)BrowserQueueSelectionNotify(client, requestor, selection, target,
	    effectiveProperty, time);
    return 1;
}
