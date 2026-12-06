#include "XlibInt.h"

char *
BrowserCopyStringProperty(X11WasmResource *resource, Atom atom)
{
    X11WasmProperty *propertyPtr = BrowserFindProperty(resource, atom);
    char *copy;

    if (propertyPtr == NULL || propertyPtr->type != XA_STRING
	    || propertyPtr->format != 8 || propertyPtr->data == NULL) {
	return NULL;
    }
    copy = (char *)ckalloc((size_t)propertyPtr->dataLength + 1U);
    memcpy(copy, propertyPtr->data, (size_t)propertyPtr->dataLength);
    copy[propertyPtr->dataLength] = '\0';
    return copy;
}
