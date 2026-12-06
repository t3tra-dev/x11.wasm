#include "XlibInt.h"

int
XGetWindowProperty(
    Display *display,
    Window window,
    Atom property,
    long offset,
    long length,
    Bool deleteProperty,
    Atom reqType,
    Atom *actualTypeReturn,
    int *actualFormatReturn,
    unsigned long *nitemsReturn,
    unsigned long *bytesAfterReturn,
    unsigned char **propReturn)
{
    X11WasmResource *resourcePtr;
    X11WasmProperty *propertyPtr;
    unsigned char *data;
    int elementBytes;
    int copyBytes = 0;
    int startBytes = 0;
    unsigned long bytesAfter = 0;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    if (actualTypeReturn) *actualTypeReturn = None;
    if (actualFormatReturn) *actualFormatReturn = 0;
    if (nitemsReturn) *nitemsReturn = 0;
    if (bytesAfterReturn) *bytesAfterReturn = 0;
    if (propReturn) {
	*propReturn = NULL;
    }

    if (!BrowserWaitForServer(display)) return BadImplementation;
    resourcePtr = BrowserWindowResourceOrError(&display, window,
	    X11_WASM_XREQ_GET_PROPERTY);
    if (resourcePtr == NULL) {
	return BadWindow;
    }
    if (!BrowserPropertyAtomOrError(&display, property,
	    X11_WASM_XREQ_GET_PROPERTY)
	    || ((reqType != AnyPropertyType)
		    && !BrowserPropertyAtomOrError(&display, reqType,
			    X11_WASM_XREQ_GET_PROPERTY))) {
	return BadAtom;
    }
    if (offset < 0) {
	(void)BrowserPropertyValueOrError(&display, (XID)offset,
		X11_WASM_XREQ_GET_PROPERTY);
	return BadValue;
    }
    if (!BrowserValidateBool(&display, deleteProperty,
	    X11_WASM_XREQ_GET_PROPERTY)) {
	return BadValue;
    }
    propertyPtr = BrowserFindProperty(resourcePtr, property);
    if (propReturn) {
	*propReturn = (unsigned char *)ckalloc(1);
	(*propReturn)[0] = '\0';
    }

    if (propertyPtr == NULL) {
	return Success;
    }

    if (actualTypeReturn) *actualTypeReturn = propertyPtr->type;
    if (actualFormatReturn) *actualFormatReturn = propertyPtr->format;
    if ((reqType != AnyPropertyType) && (reqType != propertyPtr->type)) {
	if (bytesAfterReturn) {
	    *bytesAfterReturn = (unsigned long)propertyPtr->dataLength;
	}
	return Success;
    }
    if (offset > (long)(propertyPtr->dataLength / 4)) {
	if (propReturn && (*propReturn != NULL)) {
	    ckfree(*propReturn);
	    *propReturn = NULL;
	}
	(void)BrowserPropertyValueOrError(&display, (XID)offset,
		X11_WASM_XREQ_GET_PROPERTY);
	return BadValue;
    }

    elementBytes = BrowserPropertyElementBytes(propertyPtr->format);
    startBytes = (int)(offset * 4L);
    if (startBytes < propertyPtr->dataLength) {
	/* long_length is encoded as a CARD32 on the wire. */
	uint64_t requestedBytes = (uint64_t)(uint32_t)length * 4;
	int availableBytes = propertyPtr->dataLength - startBytes;
	copyBytes = requestedBytes < (unsigned)availableBytes
		? (int)requestedBytes : availableBytes;
	if (elementBytes > 0) {
	    copyBytes -= copyBytes % elementBytes;
	}
    }
    bytesAfter = (unsigned long)(propertyPtr->dataLength - startBytes
	    - copyBytes);
    if (bytesAfterReturn) {
	*bytesAfterReturn = bytesAfter;
    }
    if (nitemsReturn && (elementBytes > 0)) {
	*nitemsReturn = (unsigned long)(copyBytes / elementBytes);
    }
    if (propReturn) {
	ckfree(*propReturn);
	data = (unsigned char *)ckalloc((size_t)copyBytes + 1U);
	if (copyBytes > 0) {
	    memcpy(data, propertyPtr->data + startBytes, (size_t)copyBytes);
	}
	data[copyBytes] = '\0';
	*propReturn = data;
    }
    if (deleteProperty && (bytesAfter == 0UL)) {
	if (BrowserDeleteProperty(resourcePtr, property)) {
	    BrowserNotifyProperty(resourcePtr, property, PropertyDelete);
	    BrowserApplyWindowMetadataProperty(window, property, NULL);
	}
    }
    return Success;
}
