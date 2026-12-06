#include "XlibInt.h"

typedef struct BrowserPropertySnapshot {
    Atom type;
    int format;
    unsigned long nitems;
    int dataLength;
    unsigned char *data;
} BrowserPropertySnapshot;

static void
BrowserFreePropertySnapshots(
    BrowserPropertySnapshot *snapshots,
    int count)
{
    int i;

    if (snapshots == NULL) {
	return;
    }
    for (i = 0; i < count; i++) {
	if (snapshots[i].data != NULL) {
	    ckfree(snapshots[i].data);
	}
    }
    ckfree(snapshots);
}

static void
BrowserSnapshotProperty(
    X11WasmProperty *propertyPtr,
    BrowserPropertySnapshot *snapshotPtr)
{
    int dataLength = propertyPtr->dataLength;

    memset(snapshotPtr, 0, sizeof(BrowserPropertySnapshot));
    snapshotPtr->type = propertyPtr->type;
    snapshotPtr->format = propertyPtr->format;
    snapshotPtr->nitems = propertyPtr->nitems;
    snapshotPtr->dataLength = dataLength;
    snapshotPtr->data = (unsigned char *)ckalloc((size_t)dataLength + 1U);
    if (dataLength > 0) {
	memcpy(snapshotPtr->data, propertyPtr->data, (size_t)dataLength);
    }
    snapshotPtr->data[dataLength] = '\0';
}

static void
BrowserAssignPropertySnapshot(
    X11WasmProperty *propertyPtr,
    BrowserPropertySnapshot *snapshotPtr)
{
    if (propertyPtr->data != NULL) {
	ckfree(propertyPtr->data);
    }
    propertyPtr->type = snapshotPtr->type;
    propertyPtr->format = snapshotPtr->format;
    propertyPtr->nitems = snapshotPtr->nitems;
    propertyPtr->dataLength = snapshotPtr->dataLength;
    propertyPtr->data = snapshotPtr->data;
    snapshotPtr->data = NULL;
}

int
BrowserRotateWindowProperties(
    Display *display,
    Window window,
    Atom *properties,
    int numProperties,
    int npositions)
{
    X11WasmResource *resourcePtr;
    BrowserPropertySnapshot *snapshots;
    int i;
    int j;
    int shift;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    resourcePtr = BrowserWindowResourceOrError(&display, window,
	    X11_WASM_XREQ_ROTATE_PROPERTIES);
    if (resourcePtr == NULL) {
	return Success;
    }
    if (numProperties < 0) {
	(void)BrowserPropertyValueOrError(&display, (XID)numProperties,
		X11_WASM_XREQ_ROTATE_PROPERTIES);
	return Success;
    }
    if (numProperties == 0) {
	return Success;
    }
    if (properties == NULL) {
	(void)BrowserPropertyValueOrError(&display, 0,
		X11_WASM_XREQ_ROTATE_PROPERTIES);
	return Success;
    }
    for (i = 0; i < numProperties; i++) {
	if (!BrowserPropertyAtomOrError(&display, properties[i],
		X11_WASM_XREQ_ROTATE_PROPERTIES)) {
	    return Success;
	}
	for (j = 0; j < i; j++) {
	    if (properties[j] == properties[i]) {
		(void)BrowserBadMatchOrError(&display, (XID)properties[i],
			X11_WASM_XREQ_ROTATE_PROPERTIES);
		return Success;
	    }
	}
	if (BrowserFindProperty(resourcePtr, properties[i]) == NULL) {
	    (void)BrowserBadMatchOrError(&display, (XID)properties[i],
		    X11_WASM_XREQ_ROTATE_PROPERTIES);
	    return Success;
	}
    }

    shift = npositions % numProperties;
    if (shift < 0) {
	shift += numProperties;
    }
    if (shift == 0) {
	return Success;
    }

    snapshots = (BrowserPropertySnapshot *)ckalloc(
	    (size_t)numProperties * sizeof(BrowserPropertySnapshot));
    memset(snapshots, 0,
	    (size_t)numProperties * sizeof(BrowserPropertySnapshot));
    for (i = 0; i < numProperties; i++) {
	BrowserSnapshotProperty(BrowserFindProperty(resourcePtr,
		properties[i]), snapshots + i);
    }
    for (i = 0; i < numProperties; i++) {
	int target = (i + shift) % numProperties;
	X11WasmProperty *targetPtr = BrowserFindProperty(resourcePtr,
		properties[target]);

	BrowserAssignPropertySnapshot(targetPtr, snapshots + i);
    }
    BrowserFreePropertySnapshots(snapshots, numProperties);

    for (i = 0; i < numProperties; i++) {
	X11WasmProperty *propertyPtr = BrowserFindProperty(resourcePtr,
		properties[i]);

	BrowserNotifyProperty(resourcePtr, properties[i], PropertyNewValue);
	BrowserApplyWindowMetadataProperty(window, properties[i], propertyPtr);
	BrowserSyncClipboardProperty(properties[i], propertyPtr);
    }
    return Success;
}

int
XRotateWindowProperties(Display *display, Window window, Atom *properties, int count, int positions)
{
    if (BrowserDeferRotateProperties(display, window, properties, count, positions)) return Success;
    return BrowserRotateWindowProperties(display, window, properties, count, positions);
}
