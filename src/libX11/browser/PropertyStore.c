#include "XlibInt.h"

int
BrowserPropertyElementBytes(
    int format)
{
    switch (format) {
    case 8:
	return 1;
    case 16:
	return 2;
    case 32:
	return 4;
    default:
	return 0;
    }
}

int
BrowserAtomIsValid(
    Atom atom)
{
    X11WasmAtomName *atomPtr;

    if ((atom >= 1) && (atom <= XA_LAST_PREDEFINED)) {
	return 1;
    }
    for (atomPtr = x11wasm_atomList; atomPtr != NULL; atomPtr = atomPtr->nextPtr) {
	if (atomPtr->atom == atom) {
	    return 1;
	}
    }
    return 0;
}

int
BrowserPropertyAtomOrError(
    Display **displayPtr,
    Atom atom,
    unsigned char requestCode)
{
    Display *display = (displayPtr != NULL) ? *displayPtr : NULL;

    BrowserFlushPixmapRequests(display);
    if (BrowserAtomIsValid(atom)) {
	return 1;
    }
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
	if (displayPtr != NULL) {
	    *displayPtr = display;
	}
    }
    (void)BrowserReportXError(display, BadAtom, (XID)atom, requestCode, 0);
    return 0;
}

int
BrowserOptionalPropertyAtomOrError(
    Display **displayPtr,
    Atom atom,
    unsigned char requestCode)
{
    return (atom == None) || BrowserPropertyAtomOrError(displayPtr, atom,
	    requestCode);
}

int
BrowserPropertyValueOrError(
    Display **displayPtr,
    XID resourceId,
    unsigned char requestCode)
{
    Display *display = (displayPtr != NULL) ? *displayPtr : NULL;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
	if (displayPtr != NULL) {
	    *displayPtr = display;
	}
    }
    (void)BrowserReportXError(display, BadValue, resourceId, requestCode, 0);
    return 0;
}

int
BrowserPropertyChangeOrError(
    Display **displayPtr,
    X11WasmProperty *propertyPtr,
    Atom property,
    Atom type,
    int format,
    int mode,
    unsigned char requestCode)
{
    Display *display = (displayPtr != NULL) ? *displayPtr : NULL;

    if ((mode != PropModeAppend) && (mode != PropModePrepend)
	    && (mode != PropModeReplace)) {
	return BrowserPropertyValueOrError(displayPtr, (XID)mode,
		requestCode);
    }
    if (BrowserPropertyElementBytes(format) == 0) {
	return BrowserPropertyValueOrError(displayPtr, (XID)format,
		requestCode);
    }
    if ((propertyPtr == NULL) || (propertyPtr->data == NULL)
	    || (mode == PropModeReplace)
	    || ((propertyPtr->type == type) && (propertyPtr->format == format))) {
	return 1;
    }
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
	if (displayPtr != NULL) {
	    *displayPtr = display;
	}
    }
    (void)BrowserReportXError(display, BadMatch, (XID)property, requestCode,
	    0);
    return 0;
}

int
BrowserPropertyByteLength(
    int format,
    int nelements)
{
    int elementBytes = BrowserPropertyElementBytes(format);

    if ((elementBytes == 0) || (nelements <= 0)) {
	return 0;
    }
    if (nelements > (INT_MAX / elementBytes)) {
	return -1;
    }
    return elementBytes * nelements;
}

Atom
BrowserPropertyAtomAt(
    const unsigned char *data,
    unsigned long index)
{
    unsigned int atomValue = 0;

    if (data != NULL) {
	memcpy(&atomValue, data + (index * 4U), sizeof(atomValue));
    }
    return (Atom)atomValue;
}

X11WasmProperty *
BrowserFindProperty(
    X11WasmResource *resourcePtr,
    Atom atom)
{
    X11WasmProperty *propertyPtr;

    if (resourcePtr == NULL) {
	return NULL;
    }
    for (propertyPtr = resourcePtr->propertyList; propertyPtr != NULL;
	    propertyPtr = propertyPtr->nextPtr) {
	if (propertyPtr->atom == atom) {
	    return propertyPtr;
	}
    }
    return NULL;
}

X11WasmProperty *
BrowserCreateProperty(
    X11WasmResource *resourcePtr,
    Atom atom)
{
    X11WasmProperty *propertyPtr;

    if (resourcePtr == NULL) {
	return NULL;
    }
    propertyPtr = BrowserFindProperty(resourcePtr, atom);
    if (propertyPtr != NULL) {
	return propertyPtr;
    }
    propertyPtr = (X11WasmProperty *)ckalloc(sizeof(X11WasmProperty));
    memset(propertyPtr, 0, sizeof(X11WasmProperty));
    propertyPtr->atom = atom;
    propertyPtr->nextPtr = resourcePtr->propertyList;
    resourcePtr->propertyList = propertyPtr;
    return propertyPtr;
}

void
BrowserFreeProperty(
    X11WasmProperty *propertyPtr)
{
    if (propertyPtr == NULL) {
	return;
    }
    if (propertyPtr->data != NULL) {
	ckfree(propertyPtr->data);
    }
    ckfree(propertyPtr);
}

void
BrowserFreePropertyList(
    X11WasmResource *resourcePtr)
{
    X11WasmProperty *propertyPtr;

    if (resourcePtr == NULL) {
	return;
    }
    propertyPtr = resourcePtr->propertyList;
    while (propertyPtr != NULL) {
	X11WasmProperty *nextPtr = propertyPtr->nextPtr;

	BrowserFreeProperty(propertyPtr);
	propertyPtr = nextPtr;
    }
    resourcePtr->propertyList = NULL;
}

void
BrowserResetAtomsAndProperties(void)
{
    Display *display = &x11wasm_browserDisplay.display;
    for (int i = 0; i < display->nscreens; i++)
        BrowserFreePropertyList(BrowserWindowResource(RootWindow(display, i)));
    while (x11wasm_atomList != NULL) {
        X11WasmAtomName *atom = x11wasm_atomList;
        x11wasm_atomList = atom->nextPtr;
        ckfree(atom->name);
        ckfree(atom);
    }
    x11wasm_nextAtom = XA_LAST_PREDEFINED;
}

int
BrowserDeleteProperty(
    X11WasmResource *resourcePtr,
    Atom atom)
{
    X11WasmProperty **linkPtr;

    if (resourcePtr == NULL) {
	return 0;
    }
    linkPtr = &resourcePtr->propertyList;
    while (*linkPtr != NULL) {
	X11WasmProperty *propertyPtr = *linkPtr;

	if (propertyPtr->atom == atom) {
	    *linkPtr = propertyPtr->nextPtr;
	    BrowserFreeProperty(propertyPtr);
	    return 1;
	}
	linkPtr = &propertyPtr->nextPtr;
    }
    return 0;
}

void
BrowserNotifyProperty(
    X11WasmResource *resourcePtr,
    Atom atom,
    int state)
{
    XEvent event;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)
	    || !BrowserResourceWantsEvent(resourcePtr, PropertyChangeMask)) {
	return;
    }
    BrowserSetCommonEventFields(&event, PropertyNotify,
	    (Window)resourcePtr->id, CurrentTime);
    event.xproperty.window = (Window)resourcePtr->id;
    event.xproperty.atom = atom;
    event.xproperty.time = x11wasm_eventTime;
    event.xproperty.state = state;
    (void)BrowserQueueEvent(&event);
}

int
BrowserSetProperty(
    X11WasmResource *resourcePtr,
    Atom atom,
    Atom type,
    int format,
    int mode,
    _Xconst unsigned char *data,
    int nelements)
{
    X11WasmProperty *propertyPtr;
    unsigned char *newData;
    int newLength = BrowserPropertyByteLength(format, nelements);
    int oldLength;

    if ((resourcePtr == NULL) || (atom == None)
	    || (BrowserPropertyElementBytes(format) == 0) || (nelements < 0)
	    || (newLength < 0)
	    || ((mode != PropModeReplace) && (mode != PropModePrepend)
		&& (mode != PropModeAppend))) {
	return 0;
    }
    if ((newLength > 0) && (data == NULL)) {
	return 0;
    }
    propertyPtr = BrowserCreateProperty(resourcePtr, atom);
    if (propertyPtr == NULL) {
	return 0;
    }
    if ((propertyPtr->data != NULL)
	    && ((mode == PropModeAppend) || (mode == PropModePrepend))
	    && ((propertyPtr->type != type) || (propertyPtr->format != format))) {
	mode = PropModeReplace;
    }

    oldLength = (mode == PropModeReplace) ? 0 : propertyPtr->dataLength;
    if (oldLength > (INT_MAX - newLength)) {
	return 0;
    }
    newData = (unsigned char *)ckalloc((size_t)oldLength + (size_t)newLength + 1U);
    if (mode == PropModePrepend) {
	if (newLength > 0) {
	    memcpy(newData, data, (size_t)newLength);
	}
	if (oldLength > 0) {
	    memcpy(newData + newLength, propertyPtr->data, (size_t)oldLength);
	}
    } else {
	if (oldLength > 0) {
	    memcpy(newData, propertyPtr->data, (size_t)oldLength);
	}
	if (newLength > 0) {
	    memcpy(newData + oldLength, data, (size_t)newLength);
	}
    }
    newData[oldLength + newLength] = '\0';
    if (propertyPtr->data != NULL) {
	ckfree(propertyPtr->data);
    }
    propertyPtr->type = type;
    propertyPtr->format = format;
    propertyPtr->data = newData;
    propertyPtr->dataLength = oldLength + newLength;
    propertyPtr->nitems = (unsigned long)(propertyPtr->dataLength
	    / BrowserPropertyElementBytes(format));
    BrowserNotifyProperty(resourcePtr, atom, PropertyNewValue);
    return 1;
}

int
BrowserPropertyIsTextEncoding(
    Atom type)
{
    return (type == XA_STRING) || (type == BrowserUtf8StringAtom())
	    || (type == BrowserCompoundTextAtom());
}
