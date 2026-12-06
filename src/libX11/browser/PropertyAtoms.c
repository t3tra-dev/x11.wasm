#include "XlibInt.h"

Atom
BrowserWindowOpacityAtom(void)
{
    return XInternAtom(X11WasmGetDisplay(NULL), "_NET_WM_WINDOW_OPACITY",
	    True);
}

Atom
BrowserUtf8StringAtom(void)
{
    return XInternAtom(X11WasmGetDisplay(NULL), "UTF8_STRING", False);
}

Atom
BrowserTextAtom(void)
{
    return XInternAtom(X11WasmGetDisplay(NULL), "TEXT", False);
}

Atom
BrowserCompoundTextAtom(void)
{
    return XInternAtom(X11WasmGetDisplay(NULL), "COMPOUND_TEXT", False);
}

Atom
BrowserMultipleAtom(void)
{
    return XInternAtom(X11WasmGetDisplay(NULL), "MULTIPLE", False);
}

Atom
BrowserAtomPairAtom(void)
{
    return XInternAtom(X11WasmGetDisplay(NULL), "ATOM_PAIR", False);
}

Atom
BrowserTargetsAtom(void)
{
    return XInternAtom(X11WasmGetDisplay(NULL), "TARGETS", False);
}

Atom
BrowserLengthAtom(void)
{
    return XInternAtom(X11WasmGetDisplay(NULL), "LENGTH", False);
}

Atom
BrowserTimestampAtom(void)
{
    return XInternAtom(X11WasmGetDisplay(NULL), "TIMESTAMP", False);
}

Atom
BrowserClipboardSelectionAtom(void)
{
    return XInternAtom(X11WasmGetDisplay(NULL), "CLIPBOARD", False);
}

Atom
BrowserNetWmIconAtom(void)
{
    return XInternAtom(X11WasmGetDisplay(NULL), "_NET_WM_ICON", True);
}

Atom
BrowserNetWmStateAtom(void)
{
    return XInternAtom(X11WasmGetDisplay(NULL), "_NET_WM_STATE", False);
}

Atom
BrowserWmProtocolsAtom(void)
{
    return XInternAtom(X11WasmGetDisplay(NULL), "WM_PROTOCOLS", False);
}

Atom
BrowserWmColormapWindowsAtom(void)
{
    return XInternAtom(X11WasmGetDisplay(NULL), "WM_COLORMAP_WINDOWS",
	    False);
}
