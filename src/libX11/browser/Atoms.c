#include "XlibInt.h"

/* name has a trailing NUL for Xlib callers and can contain embedded NULs. */
Atom
BrowserInternAtomBytes(Display *display, const char *name, size_t length, Bool onlyIfExists)
{
    X11WasmAtomName *atomPtr;
    Atom predefined;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    if (!BrowserWaitForServer(display)) return None;
    if (!BrowserValidateBool(&display, onlyIfExists,
	    X11_WASM_XREQ_INTERN_ATOM)) {
	return None;
    }
    if (name == NULL) {
	return None;
    }
    predefined = strlen(name) == length ? BrowserPredefinedAtom(name) : None;
    if (predefined != None) {
	return predefined;
    }
    for (atomPtr = x11wasm_atomList; atomPtr != NULL; atomPtr = atomPtr->nextPtr) {
	if (atomPtr->length == length && memcmp(atomPtr->name, name, length) == 0) {
	    return atomPtr->atom;
	}
    }
    if (onlyIfExists) {
	return None;
    }
    atomPtr = (X11WasmAtomName *)ckalloc(sizeof(X11WasmAtomName));
    atomPtr->atom = ++x11wasm_nextAtom;
    atomPtr->length = length;
    atomPtr->name = ckalloc(length + 1);
    memcpy(atomPtr->name, name, length);
    atomPtr->nextPtr = x11wasm_atomList;
    x11wasm_atomList = atomPtr;
    return atomPtr->atom;
}

const char *
BrowserAtomNameBytes(Display *display, Atom atom, size_t *length)
{
    BrowserFlushPixmapRequests(display);
    X11WasmAtomName *atomPtr;
    const char *predefined;

    predefined = BrowserPredefinedAtomName(atom);
    if (predefined != NULL) {
	*length = strlen(predefined);
        return predefined;
    }
    for (atomPtr = x11wasm_atomList; atomPtr != NULL; atomPtr = atomPtr->nextPtr) {
	if (atomPtr->atom == atom) {
	    *length = atomPtr->length;
            return atomPtr->name;
	}
    }
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    (void)BrowserReportXError(display, BadAtom, (XID)atom,
	    X11_WASM_XREQ_GET_ATOM_NAME, 0);
    return NULL;
}

Atom
BrowserPredefinedAtom(
    const char *name)
{
    if (strcmp(name, "PRIMARY") == 0) return XA_PRIMARY;
    if (strcmp(name, "SECONDARY") == 0) return XA_SECONDARY;
    if (strcmp(name, "ARC") == 0) return XA_ARC;
    if (strcmp(name, "ATOM") == 0) return XA_ATOM;
    if (strcmp(name, "BITMAP") == 0) return XA_BITMAP;
    if (strcmp(name, "CARDINAL") == 0) return XA_CARDINAL;
    if (strcmp(name, "COLORMAP") == 0) return XA_COLORMAP;
    if (strcmp(name, "CURSOR") == 0) return XA_CURSOR;
    if (strcmp(name, "CUT_BUFFER0") == 0) return XA_CUT_BUFFER0;
    if (strcmp(name, "CUT_BUFFER1") == 0) return XA_CUT_BUFFER1;
    if (strcmp(name, "CUT_BUFFER2") == 0) return XA_CUT_BUFFER2;
    if (strcmp(name, "CUT_BUFFER3") == 0) return XA_CUT_BUFFER3;
    if (strcmp(name, "CUT_BUFFER4") == 0) return XA_CUT_BUFFER4;
    if (strcmp(name, "CUT_BUFFER5") == 0) return XA_CUT_BUFFER5;
    if (strcmp(name, "CUT_BUFFER6") == 0) return XA_CUT_BUFFER6;
    if (strcmp(name, "CUT_BUFFER7") == 0) return XA_CUT_BUFFER7;
    if (strcmp(name, "DRAWABLE") == 0) return XA_DRAWABLE;
    if (strcmp(name, "FONT") == 0) return XA_FONT;
    if (strcmp(name, "INTEGER") == 0) return XA_INTEGER;
    if (strcmp(name, "PIXMAP") == 0) return XA_PIXMAP;
    if (strcmp(name, "POINT") == 0) return XA_POINT;
    if (strcmp(name, "RECTANGLE") == 0) return XA_RECTANGLE;
    if (strcmp(name, "RESOURCE_MANAGER") == 0) return XA_RESOURCE_MANAGER;
    if (strcmp(name, "RGB_COLOR_MAP") == 0) return XA_RGB_COLOR_MAP;
    if (strcmp(name, "RGB_BEST_MAP") == 0) return XA_RGB_BEST_MAP;
    if (strcmp(name, "RGB_BLUE_MAP") == 0) return XA_RGB_BLUE_MAP;
    if (strcmp(name, "RGB_DEFAULT_MAP") == 0) return XA_RGB_DEFAULT_MAP;
    if (strcmp(name, "RGB_GRAY_MAP") == 0) return XA_RGB_GRAY_MAP;
    if (strcmp(name, "RGB_GREEN_MAP") == 0) return XA_RGB_GREEN_MAP;
    if (strcmp(name, "RGB_RED_MAP") == 0) return XA_RGB_RED_MAP;
    if (strcmp(name, "STRING") == 0) return XA_STRING;
    if (strcmp(name, "VISUALID") == 0) return XA_VISUALID;
    if (strcmp(name, "WINDOW") == 0) return XA_WINDOW;
    if (strcmp(name, "WM_COMMAND") == 0) return XA_WM_COMMAND;
    if (strcmp(name, "WM_HINTS") == 0) return XA_WM_HINTS;
    if (strcmp(name, "WM_CLIENT_MACHINE") == 0) return XA_WM_CLIENT_MACHINE;
    if (strcmp(name, "WM_ICON_NAME") == 0) return XA_WM_ICON_NAME;
    if (strcmp(name, "WM_ICON_SIZE") == 0) return XA_WM_ICON_SIZE;
    if (strcmp(name, "WM_NAME") == 0) return XA_WM_NAME;
    if (strcmp(name, "WM_NORMAL_HINTS") == 0) return XA_WM_NORMAL_HINTS;
    if (strcmp(name, "WM_SIZE_HINTS") == 0) return XA_WM_SIZE_HINTS;
    if (strcmp(name, "WM_ZOOM_HINTS") == 0) return XA_WM_ZOOM_HINTS;
    if (strcmp(name, "MIN_SPACE") == 0) return XA_MIN_SPACE;
    if (strcmp(name, "NORM_SPACE") == 0) return XA_NORM_SPACE;
    if (strcmp(name, "MAX_SPACE") == 0) return XA_MAX_SPACE;
    if (strcmp(name, "END_SPACE") == 0) return XA_END_SPACE;
    if (strcmp(name, "SUPERSCRIPT_X") == 0) return XA_SUPERSCRIPT_X;
    if (strcmp(name, "SUPERSCRIPT_Y") == 0) return XA_SUPERSCRIPT_Y;
    if (strcmp(name, "SUBSCRIPT_X") == 0) return XA_SUBSCRIPT_X;
    if (strcmp(name, "SUBSCRIPT_Y") == 0) return XA_SUBSCRIPT_Y;
    if (strcmp(name, "UNDERLINE_POSITION") == 0) return XA_UNDERLINE_POSITION;
    if (strcmp(name, "UNDERLINE_THICKNESS") == 0) return XA_UNDERLINE_THICKNESS;
    if (strcmp(name, "STRIKEOUT_ASCENT") == 0) return XA_STRIKEOUT_ASCENT;
    if (strcmp(name, "STRIKEOUT_DESCENT") == 0) return XA_STRIKEOUT_DESCENT;
    if (strcmp(name, "ITALIC_ANGLE") == 0) return XA_ITALIC_ANGLE;
    if (strcmp(name, "X_HEIGHT") == 0) return XA_X_HEIGHT;
    if (strcmp(name, "QUAD_WIDTH") == 0) return XA_QUAD_WIDTH;
    if (strcmp(name, "WEIGHT") == 0) return XA_WEIGHT;
    if (strcmp(name, "POINT_SIZE") == 0) return XA_POINT_SIZE;
    if (strcmp(name, "RESOLUTION") == 0) return XA_RESOLUTION;
    if (strcmp(name, "COPYRIGHT") == 0) return XA_COPYRIGHT;
    if (strcmp(name, "NOTICE") == 0) return XA_NOTICE;
    if (strcmp(name, "FONT_NAME") == 0) return XA_FONT_NAME;
    if (strcmp(name, "FAMILY_NAME") == 0) return XA_FAMILY_NAME;
    if (strcmp(name, "FULL_NAME") == 0) return XA_FULL_NAME;
    if (strcmp(name, "CAP_HEIGHT") == 0) return XA_CAP_HEIGHT;
    if (strcmp(name, "WM_CLASS") == 0) return XA_WM_CLASS;
    if (strcmp(name, "WM_TRANSIENT_FOR") == 0) return XA_WM_TRANSIENT_FOR;
    return None;
}

const char *
BrowserPredefinedAtomName(
    Atom atom)
{
    switch (atom) {
    case XA_PRIMARY: return "PRIMARY";
    case XA_SECONDARY: return "SECONDARY";
    case XA_ARC: return "ARC";
    case XA_ATOM: return "ATOM";
    case XA_BITMAP: return "BITMAP";
    case XA_CARDINAL: return "CARDINAL";
    case XA_COLORMAP: return "COLORMAP";
    case XA_CURSOR: return "CURSOR";
    case XA_CUT_BUFFER0: return "CUT_BUFFER0";
    case XA_CUT_BUFFER1: return "CUT_BUFFER1";
    case XA_CUT_BUFFER2: return "CUT_BUFFER2";
    case XA_CUT_BUFFER3: return "CUT_BUFFER3";
    case XA_CUT_BUFFER4: return "CUT_BUFFER4";
    case XA_CUT_BUFFER5: return "CUT_BUFFER5";
    case XA_CUT_BUFFER6: return "CUT_BUFFER6";
    case XA_CUT_BUFFER7: return "CUT_BUFFER7";
    case XA_DRAWABLE: return "DRAWABLE";
    case XA_FONT: return "FONT";
    case XA_INTEGER: return "INTEGER";
    case XA_PIXMAP: return "PIXMAP";
    case XA_POINT: return "POINT";
    case XA_RECTANGLE: return "RECTANGLE";
    case XA_RESOURCE_MANAGER: return "RESOURCE_MANAGER";
    case XA_RGB_COLOR_MAP: return "RGB_COLOR_MAP";
    case XA_RGB_BEST_MAP: return "RGB_BEST_MAP";
    case XA_RGB_BLUE_MAP: return "RGB_BLUE_MAP";
    case XA_RGB_DEFAULT_MAP: return "RGB_DEFAULT_MAP";
    case XA_RGB_GRAY_MAP: return "RGB_GRAY_MAP";
    case XA_RGB_GREEN_MAP: return "RGB_GREEN_MAP";
    case XA_RGB_RED_MAP: return "RGB_RED_MAP";
    case XA_STRING: return "STRING";
    case XA_VISUALID: return "VISUALID";
    case XA_WINDOW: return "WINDOW";
    case XA_WM_COMMAND: return "WM_COMMAND";
    case XA_WM_HINTS: return "WM_HINTS";
    case XA_WM_CLIENT_MACHINE: return "WM_CLIENT_MACHINE";
    case XA_WM_ICON_NAME: return "WM_ICON_NAME";
    case XA_WM_ICON_SIZE: return "WM_ICON_SIZE";
    case XA_WM_NAME: return "WM_NAME";
    case XA_WM_NORMAL_HINTS: return "WM_NORMAL_HINTS";
    case XA_WM_SIZE_HINTS: return "WM_SIZE_HINTS";
    case XA_WM_ZOOM_HINTS: return "WM_ZOOM_HINTS";
    case XA_MIN_SPACE: return "MIN_SPACE";
    case XA_NORM_SPACE: return "NORM_SPACE";
    case XA_MAX_SPACE: return "MAX_SPACE";
    case XA_END_SPACE: return "END_SPACE";
    case XA_SUPERSCRIPT_X: return "SUPERSCRIPT_X";
    case XA_SUPERSCRIPT_Y: return "SUPERSCRIPT_Y";
    case XA_SUBSCRIPT_X: return "SUBSCRIPT_X";
    case XA_SUBSCRIPT_Y: return "SUBSCRIPT_Y";
    case XA_UNDERLINE_POSITION: return "UNDERLINE_POSITION";
    case XA_UNDERLINE_THICKNESS: return "UNDERLINE_THICKNESS";
    case XA_STRIKEOUT_ASCENT: return "STRIKEOUT_ASCENT";
    case XA_STRIKEOUT_DESCENT: return "STRIKEOUT_DESCENT";
    case XA_ITALIC_ANGLE: return "ITALIC_ANGLE";
    case XA_X_HEIGHT: return "X_HEIGHT";
    case XA_QUAD_WIDTH: return "QUAD_WIDTH";
    case XA_WEIGHT: return "WEIGHT";
    case XA_POINT_SIZE: return "POINT_SIZE";
    case XA_RESOLUTION: return "RESOLUTION";
    case XA_COPYRIGHT: return "COPYRIGHT";
    case XA_NOTICE: return "NOTICE";
    case XA_FONT_NAME: return "FONT_NAME";
    case XA_FAMILY_NAME: return "FAMILY_NAME";
    case XA_FULL_NAME: return "FULL_NAME";
    case XA_CAP_HEIGHT: return "CAP_HEIGHT";
    case XA_WM_CLASS: return "WM_CLASS";
    case XA_WM_TRANSIENT_FOR: return "WM_TRANSIENT_FOR";
    default: return NULL;
    }
}
