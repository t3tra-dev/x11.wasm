#include "XlibInt.h"

#define X11_WASM_CUT_BUFFER_COUNT 8

static Atom
BrowserCutBufferAtom(
    int buffer)
{
    return (buffer >= 0 && buffer < X11_WASM_CUT_BUFFER_COUNT)
	    ? (Atom)(XA_CUT_BUFFER0 + buffer) : None;
}

static int
BrowserCutBufferIndexIsValid(
    int buffer)
{
    return BrowserCutBufferAtom(buffer) != None;
}

int
XStoreBuffer(
    Display *display,
    _Xconst char *bytes,
    int nbytes,
    int buffer)
{
    Atom property;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    property = BrowserCutBufferAtom(buffer);
    if (property == None) {
	return Success;
    }
    return XChangeProperty(display,
	    RootWindow(display, DefaultScreen(display)), property, XA_STRING, 8,
	    PropModeReplace, (_Xconst unsigned char *)bytes, nbytes);
}

int
XStoreBytes(
    Display *display,
    _Xconst char *bytes,
    int nbytes)
{
    return XStoreBuffer(display, bytes, nbytes, 0);
}

char *
XFetchBuffer(
    Display *display,
    int *nbytesReturn,
    int buffer)
{
    Atom property = BrowserCutBufferAtom(buffer);
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *data = NULL;
    int result;

    if (nbytesReturn != NULL) {
	*nbytesReturn = 0;
    }
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    if (!BrowserCutBufferIndexIsValid(buffer)) {
	return NULL;
    }
    result = XGetWindowProperty(display,
	    RootWindow(display, DefaultScreen(display)), property, 0, LONG_MAX,
	    False, XA_STRING, &actualType, &actualFormat, &nitems,
	    &bytesAfter, &data);
    if ((result != Success) || (actualType != XA_STRING)
	    || (actualFormat != 8) || (nitems == 0) || (data == NULL)) {
	if (data != NULL) {
	    XFree(data);
	}
	return NULL;
    }
    if (nbytesReturn != NULL) {
	*nbytesReturn = (nitems > (unsigned long)INT_MAX)
		? INT_MAX : (int)nitems;
    }
    return (char *)data;
}

char *
XFetchBytes(
    Display *display,
    int *nbytesReturn)
{
    return XFetchBuffer(display, nbytesReturn, 0);
}

int
XRotateBuffers(
    Display *display,
    int rotate)
{
    Atom properties[X11_WASM_CUT_BUFFER_COUNT];
    int i;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    for (i = 0; i < X11_WASM_CUT_BUFFER_COUNT; i++) {
	properties[i] = BrowserCutBufferAtom(i);
    }
    return XRotateWindowProperties(display,
	    RootWindow(display, DefaultScreen(display)), properties,
	    X11_WASM_CUT_BUFFER_COUNT, rotate);
}
