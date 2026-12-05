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

int BrowserEffectiveBellPercent(int basePercent, int percent);

#ifndef c_class
#define c_class class
#endif
#ifndef UCHAR
#define UCHAR(c) ((unsigned char)(c))
#endif

#define X11_WASM_EVENT_QUEUE_INITIAL_CAPACITY 256
#define X11_WASM_UNICODE_KEYSYM_BASE 0x01000000U
#define X11_WASM_COMPOSITION_START 1
#define X11_WASM_COMPOSITION_UPDATE 2
#define X11_WASM_COMPOSITION_END 3
#define X11_WASM_IME_CONTROL_STATE	((unsigned int)0x80000000U)
#define X11_WASM_MIN_KEYCODE 8
#define X11_WASM_MAX_KEYCODE 255
#define X11_WASM_SYNTHETIC_KEYCODE_START 128
#define X11_WASM_KEYSYMS_PER_KEYCODE 2
#define X11_WASM_DEFAULT_SCREEN_WIDTH 1024
#define X11_WASM_DEFAULT_SCREEN_HEIGHT 768
#define X11_WASM_DEFAULT_SCREEN_SAVER_TIMEOUT 600
#define X11_WASM_DEFAULT_SCREEN_SAVER_INTERVAL 600
#define X11_WASM_ROOT_WINDOW 4
#define X11_WASM_KEYCODE_SHIFT 16
#define X11_WASM_KEYCODE_CONTROL 17
#define X11_WASM_KEYCODE_ALT 18
#define X11_WASM_KEYCODE_CAPS_LOCK 20
#define X11_WASM_KEYCODE_META 91
#define X11_WASM_KEYCODE_META_RIGHT 92
#define X11_WASM_KEYCODE_NUM_LOCK 144
#define X11_WASM_KEYCODE_SHIFT_RIGHT 161
#define X11_WASM_KEYCODE_CONTROL_RIGHT 163
#define X11_WASM_KEYCODE_ALT_RIGHT 165
#define X11_WASM_KEYCODE_SEMICOLON 186
#define X11_WASM_KEYCODE_EQUAL 187
#define X11_WASM_KEYCODE_COMMA 188
#define X11_WASM_KEYCODE_MINUS 189
#define X11_WASM_KEYCODE_PERIOD 190
#define X11_WASM_KEYCODE_SLASH 191
#define X11_WASM_KEYCODE_GRAVE 192
#define X11_WASM_KEYCODE_BRACKET_LEFT 219
#define X11_WASM_KEYCODE_BACKSLASH 220
#define X11_WASM_KEYCODE_BRACKET_RIGHT 221
#define X11_WASM_KEYCODE_APOSTROPHE 222
#define X11_WASM_KEYCODE_MODE_SWITCH 225
#define X11_WASM_NESTED_LIST_MARKER 0x544b4e4cU
#define X11_WASM_XREQ_CREATE_WINDOW 1
#define X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES 2
#define X11_WASM_XREQ_GET_WINDOW_ATTRIBUTES 3
#define X11_WASM_XREQ_DESTROY_WINDOW 4
#define X11_WASM_XREQ_DESTROY_SUBWINDOWS 5
#define X11_WASM_XREQ_CHANGE_SAVE_SET 6
#define X11_WASM_XREQ_REPARENT_WINDOW 7
#define X11_WASM_XREQ_MAP_WINDOW 8
#define X11_WASM_XREQ_MAP_SUBWINDOWS 9
#define X11_WASM_XREQ_UNMAP_WINDOW 10
#define X11_WASM_XREQ_UNMAP_SUBWINDOWS 11
#define X11_WASM_XREQ_CONFIGURE_WINDOW 12
#define X11_WASM_XREQ_CIRCULATE_WINDOW 13
#define X11_WASM_XREQ_GET_GEOMETRY 14
#define X11_WASM_XREQ_QUERY_TREE 15
#define X11_WASM_XREQ_INTERN_ATOM 16
#define X11_WASM_XREQ_GET_ATOM_NAME 17
#define X11_WASM_XREQ_CHANGE_PROPERTY 18
#define X11_WASM_XREQ_DELETE_PROPERTY 19
#define X11_WASM_XREQ_GET_PROPERTY 20
#define X11_WASM_XREQ_LIST_PROPERTIES 21
#define X11_WASM_XREQ_SET_SELECTION_OWNER 22
#define X11_WASM_XREQ_GET_SELECTION_OWNER 23
#define X11_WASM_XREQ_CONVERT_SELECTION 24
#define X11_WASM_XREQ_SEND_EVENT 25
#define X11_WASM_XREQ_GRAB_POINTER 26
#define X11_WASM_XREQ_UNGRAB_POINTER 27
#define X11_WASM_XREQ_GRAB_BUTTON 28
#define X11_WASM_XREQ_UNGRAB_BUTTON 29
#define X11_WASM_XREQ_CHANGE_ACTIVE_POINTER_GRAB 30
#define X11_WASM_XREQ_GRAB_KEYBOARD 31
#define X11_WASM_XREQ_UNGRAB_KEYBOARD 32
#define X11_WASM_XREQ_GRAB_KEY 33
#define X11_WASM_XREQ_UNGRAB_KEY 34
#define X11_WASM_XREQ_ALLOW_EVENTS 35
#define X11_WASM_XREQ_QUERY_POINTER 38
#define X11_WASM_XREQ_GET_MOTION_EVENTS 39
#define X11_WASM_XREQ_TRANSLATE_COORDINATES 40
#define X11_WASM_XREQ_WARP_POINTER 41
#define X11_WASM_XREQ_SET_INPUT_FOCUS 42
#define X11_WASM_XREQ_QUERY_KEYMAP 44
#define X11_WASM_XREQ_OPEN_FONT 45
#define X11_WASM_XREQ_CLOSE_FONT 46
#define X11_WASM_XREQ_QUERY_FONT 47
#define X11_WASM_XREQ_QUERY_TEXT_EXTENTS 48
#define X11_WASM_XREQ_LIST_FONTS 49
#define X11_WASM_XREQ_LIST_FONTS_WITH_INFO 50
#define X11_WASM_XREQ_SET_FONT_PATH 51
#define X11_WASM_XREQ_GET_FONT_PATH 52
#define X11_WASM_XREQ_CREATE_PIXMAP 53
#define X11_WASM_XREQ_FREE_PIXMAP 54
#define X11_WASM_XREQ_CREATE_GC 55
#define X11_WASM_XREQ_CHANGE_GC 56
#define X11_WASM_XREQ_COPY_GC 57
#define X11_WASM_XREQ_SET_DASHES 58
#define X11_WASM_XREQ_SET_CLIP_RECTANGLES 59
#define X11_WASM_XREQ_FREE_GC 60
#define X11_WASM_XREQ_CLEAR_AREA 61
#define X11_WASM_XREQ_COPY_AREA 62
#define X11_WASM_XREQ_COPY_PLANE 63
#define X11_WASM_XREQ_POLY_POINT 64
#define X11_WASM_XREQ_POLY_LINE 65
#define X11_WASM_XREQ_POLY_SEGMENT 66
#define X11_WASM_XREQ_POLY_RECTANGLE 67
#define X11_WASM_XREQ_POLY_ARC 68
#define X11_WASM_XREQ_FILL_POLY 69
#define X11_WASM_XREQ_POLY_FILL_RECTANGLE 70
#define X11_WASM_XREQ_POLY_FILL_ARC 71
#define X11_WASM_XREQ_PUT_IMAGE 72
#define X11_WASM_XREQ_GET_IMAGE 73
#define X11_WASM_XREQ_POLY_TEXT_8 74
#define X11_WASM_XREQ_POLY_TEXT_16 75
#define X11_WASM_XREQ_IMAGE_TEXT_8 76
#define X11_WASM_XREQ_IMAGE_TEXT_16 77
#define X11_WASM_XREQ_CREATE_COLORMAP 78
#define X11_WASM_XREQ_FREE_COLORMAP 79
#define X11_WASM_XREQ_COPY_COLORMAP_AND_FREE 80
#define X11_WASM_XREQ_INSTALL_COLORMAP 81
#define X11_WASM_XREQ_UNINSTALL_COLORMAP 82
#define X11_WASM_XREQ_LIST_INSTALLED_COLORMAPS 83
#define X11_WASM_XREQ_ALLOC_COLOR 84
#define X11_WASM_XREQ_ALLOC_NAMED_COLOR 85
#define X11_WASM_XREQ_ALLOC_COLOR_CELLS 86
#define X11_WASM_XREQ_ALLOC_COLOR_PLANES 87
#define X11_WASM_XREQ_FREE_COLORS 88
#define X11_WASM_XREQ_STORE_COLORS 89
#define X11_WASM_XREQ_STORE_NAMED_COLOR 90
#define X11_WASM_XREQ_QUERY_COLORS 91
#define X11_WASM_XREQ_LOOKUP_COLOR 92
#define X11_WASM_XREQ_CREATE_CURSOR 93
#define X11_WASM_XREQ_CREATE_GLYPH_CURSOR 94
#define X11_WASM_XREQ_FREE_CURSOR 95
#define X11_WASM_XREQ_RECOLOR_CURSOR 96
#define X11_WASM_XREQ_QUERY_BEST_SIZE 97
#define X11_WASM_XREQ_CHANGE_KEYBOARD_MAPPING 100
#define X11_WASM_XREQ_GET_KEYBOARD_MAPPING 101
#define X11_WASM_XREQ_CHANGE_KEYBOARD_CONTROL 102
#define X11_WASM_XREQ_GET_KEYBOARD_CONTROL 103
#define X11_WASM_XREQ_BELL 104
#define X11_WASM_XREQ_CHANGE_POINTER_CONTROL 105
#define X11_WASM_XREQ_GET_POINTER_CONTROL 106
#define X11_WASM_XREQ_SET_SCREEN_SAVER 107
#define X11_WASM_XREQ_GET_SCREEN_SAVER 108
#define X11_WASM_XREQ_CHANGE_HOSTS 109
#define X11_WASM_XREQ_LIST_HOSTS 110
#define X11_WASM_XREQ_SET_ACCESS_CONTROL 111
#define X11_WASM_XREQ_SET_CLOSE_DOWN_MODE 112
#define X11_WASM_XREQ_KILL_CLIENT 113
#define X11_WASM_XREQ_ROTATE_PROPERTIES 114
#define X11_WASM_XREQ_FORCE_SCREEN_SAVER 115
#define X11_WASM_XREQ_SET_POINTER_MAPPING 116
#define X11_WASM_XREQ_GET_POINTER_MAPPING 117
#define X11_WASM_XREQ_SET_MODIFIER_MAPPING 118
#define X11_WASM_XREQ_GET_MODIFIER_MAPPING 119
#define X11_WASM_EXTENSION_NAME "X11-WASM"
#define X11_WASM_EXTENSION_MAJOR_OPCODE 128
#define X11_WASM_SCREENSAVER_MAJOR_OPCODE 129
#define X11_WASM_BIG_REQUESTS_EXTENSION_NAME "BIG-REQUESTS"
#define X11_WASM_BIG_REQUESTS_MAJOR_OPCODE 130
#define X11_WASM_XTEST_MAJOR_OPCODE 133
#define X11_WASM_EXTENDED_MAX_REQUEST_SIZE 4194303L
#define X11_WASM_SCREENSAVER_EVENT_BASE 80
#define X11_WASM_SCREENSAVER_SELECT_INPUT_MINOR_OPCODE 2
#define X11_WASM_SHAPE_MAJOR_OPCODE 131
#define X11_WASM_SHAPE_EVENT_BASE 81
#define X11_WASM_INPUT_ONLY_WINDOW_ATTR_MASK \
	(CWWinGravity | CWEventMask | CWDontPropagate | CWOverrideRedirect \
	| CWCursor)
#define X11_WASM_WINDOW_ATTR_MASK \
	(CWBackPixmap | CWBackPixel | CWBorderPixmap | CWBorderPixel \
	| CWBitGravity | CWWinGravity | CWBackingStore | CWBackingPlanes \
	| CWBackingPixel | CWOverrideRedirect | CWSaveUnder | CWEventMask \
	| CWDontPropagate | CWColormap | CWCursor)
#define X11_WASM_CORE_WINDOW_EVENT_MASK \
	(KeyPressMask | KeyReleaseMask | ButtonPressMask | ButtonReleaseMask \
	| EnterWindowMask | LeaveWindowMask | PointerMotionMask \
	| PointerMotionHintMask | Button1MotionMask | Button2MotionMask \
	| Button3MotionMask | Button4MotionMask | Button5MotionMask \
	| ButtonMotionMask | KeymapStateMask | ExposureMask \
	| VisibilityChangeMask | StructureNotifyMask | ResizeRedirectMask \
	| SubstructureNotifyMask | SubstructureRedirectMask | FocusChangeMask \
	| PropertyChangeMask | ColormapChangeMask | OwnerGrabButtonMask)
#define X11_WASM_DO_NOT_PROPAGATE_EVENT_MASK \
	(KeyPressMask | KeyReleaseMask | ButtonPressMask | ButtonReleaseMask \
	| PointerMotionMask | Button1MotionMask | Button2MotionMask \
	| Button3MotionMask | Button4MotionMask | Button5MotionMask \
	| ButtonMotionMask)
#define X11_WASM_VISIBILITY_NOT_VIEWABLE -1

typedef struct X11WasmQueuedEvent {
    XEvent event;
    uint64_t queueSerial;
    unsigned long requestorId;
    int internal;
} X11WasmQueuedEvent;

/* The server owns the XID namespace and window tree. Each client has
 * its own Display, input queue and subscriptions on that tree. */
typedef struct BrowserSavedWindow {
    Window window;
    struct BrowserSavedWindow *next;
} BrowserSavedWindow;

typedef struct BrowserClient {
    Display *display;
    unsigned long id;
    struct X11WasmWire *wire;
    XID requestedId;
    int closeMode;
    int closing;
    Bool closePending;
    BrowserSavedWindow *saveSet;
    X11WasmQueuedEvent *queue;
    uint64_t lastQueueSerial;
    int head;
    int capacity;
    XAfterFunction afterFunction;
    int runningAfterFunction;
    unsigned xiOpenDevices;
    unsigned long screenSaverMask;
    int saverSuspensions;
    Bool imperviousToServerGrabs;
    int lockDepth;
    int synchronize;
    struct BrowserClient *next;
} BrowserClient;

typedef struct BrowserSubscription {
    BrowserClient *client;
    long mask;
    struct BrowserSubscription *next;
} BrowserSubscription;

extern BrowserClient x11wasm_primaryClient;
BrowserClient *BrowserClientForDisplay(Display *display);
BrowserClient *BrowserClientForId(unsigned long id);
Display *BrowserOpenAdditionalConnection(void);
Display *BrowserOpenConnection(const char *name);
void BrowserSaveWindow(BrowserClient *client, Window window, int insert);
int BrowserIsLastConnection(BrowserClient *client);
void BrowserCloseConnection(BrowserClient *client);
int BrowserCloseClientDisplay(BrowserClient *client);
int BrowserServerGrabBlocks(Display *display);
void BrowserResizeClientScreens(int screen);
int BrowserResizeScreen(int screen, unsigned int width, unsigned int height, int queueEvents);
int BrowserDisplayScreenNumber(const char *name);
Window BrowserRootForWindow(Window window);
Window BrowserPointerRoot(void);
Bool BrowserPointerCoordinates(Window window, int rootX, int rootY, int *x, int *y);
int BrowserIsRoot(const X11WasmResource *resource);
int BrowserColormapScreen(Colormap colormap);
Colormap *BrowserScreenInstalledColormap(int screen);
int BrowserRedirectsRequest(Display *display, X11WasmResource *window, long mask);
long BrowserClientMask(X11WasmResource *window, BrowserClient *client);
int BrowserSelectMask(Display *display, X11WasmResource *window, long mask);
void BrowserFreeSubscriptions(X11WasmResource *window);
int BrowserDeliverEvent(XEvent *event, Window target, long mask, int internal);
int BrowserEnqueue(BrowserClient *client, const XEvent *event, int internal, int prepend);
void BrowserClearClientQueue(BrowserClient *client);
void BrowserForgetClientSelections(BrowserClient *client);
void BrowserForgetContexts(Display *display);

typedef struct X11WasmCompositionPayload {
    unsigned long clientId;
    unsigned long id;
    char *utf8;
    int utf8Length;
    struct X11WasmCompositionPayload *nextPtr;
} X11WasmCompositionPayload;

typedef struct X11WasmAtomName {
    size_t length;
    Atom atom;
    char *name;
    struct X11WasmAtomName *nextPtr;
} X11WasmAtomName;

typedef struct X11WasmKeySymName {
    const char *name;
    KeySym keySym;
} X11WasmKeySymName;

typedef struct X11WasmNamedColor {
    const char *name;
    unsigned short red;
    unsigned short green;
    unsigned short blue;
} X11WasmNamedColor;

typedef struct X11WasmExtensionInfo {
    const char *name;
    int majorOpcode;
    int firstEvent;
    int firstError;
    Bool wire;
} X11WasmExtensionInfo;

typedef struct BrowserPolygonIntersection {
    int x;
    int winding;
} BrowserPolygonIntersection;

struct X11WasmProperty {
    Atom atom;
    Atom type;
    int format;
    unsigned long nitems;
    unsigned char *data;
    int dataLength;
    X11WasmProperty *nextPtr;
};

typedef struct X11WasmSelectionOwner {
    BrowserClient *client;
    Atom selection;
    Window owner;
    Time time;
    struct X11WasmSelectionOwner *nextPtr;
} X11WasmSelectionOwner;

typedef struct X11WasmGCClip {
    GC gc;
    int enabled;
    XRectangle rect;
    int rectCount;
    XRectangle *rects;
    struct X11WasmGCClip *nextPtr;
} X11WasmGCClip;

typedef struct X11WasmGCDashes {
    GC gc;
    int count;
    unsigned char *pattern;
    struct X11WasmGCDashes *nextPtr;
} X11WasmGCDashes;

typedef struct X11WasmTrackedGC {
    GC gc;
    GContext gcontext;
    unsigned int depth;
    int screen;
    unsigned long clientSerial;
    int retained;
    int temporary;
    struct X11WasmTrackedGC *nextPtr;
} X11WasmTrackedGC;

typedef struct X11WasmKeyBinding {
    KeySym keySym;
    unsigned int state;
    unsigned char *string;
    int length;
    struct X11WasmKeyBinding *nextPtr;
} X11WasmKeyBinding;

typedef int (*X11WasmQueuedEventPredicate)(
    Display *display,
    XEvent *eventPtr,
    XPointer arg);

typedef struct BrowserVisibilityRect {
    int x1;
    int y1;
    int x2;
    int y2;
} BrowserVisibilityRect;

typedef struct BrowserVisibilitySnapshotEntry {
    Window window;
    Region visible;
    struct BrowserVisibilitySnapshotEntry *nextPtr;
} BrowserVisibilitySnapshotEntry;

typedef struct BrowserVisibilitySnapshot {
    BrowserVisibilitySnapshotEntry *firstEntryPtr;
} BrowserVisibilitySnapshot;

typedef struct X11WasmIMInstantiateCallback {
    Display *display;
    XIDProc callback;
    XPointer clientData;
    struct X11WasmIMInstantiateCallback *nextPtr;
} X11WasmIMInstantiateCallback;

typedef struct X11WasmICAttributeSet {
    int hasArea;
    XRectangle area;
    int hasAreaNeeded;
    XRectangle areaNeeded;
    int hasSpotLocation;
    XPoint spotLocation;
    int hasForeground;
    unsigned long foreground;
    int hasBackground;
    unsigned long background;
    int hasFontSet;
    XFontSet fontSet;
    int hasLineSpace;
    int lineSpace;
    int hasCursor;
    Cursor cursor;
    Colormap colormap;
    Atom stdColormap;
    Pixmap backgroundPixmap;
} X11WasmICAttributeSet;

typedef struct X11WasmIMArg {
    char *name;
    XPointer value;
} X11WasmIMArg;

typedef struct X11WasmNestedList {
    unsigned int marker;
    size_t count;
    X11WasmIMArg args[];
} X11WasmNestedList;

struct _XIM {
    Display *display;
    char *localeName;
    unsigned short styleCount;
    XIMStyle styles[2];
    int hasDestroyCallback;
    XIMCallback destroyCallback;
};

struct _XIC {
    XIM inputMethod;
    Window clientWindow;
    Window focusWindow;
    XIMStyle inputStyle;
    long filterEvents;
    char *resourceName;
    char *resourceClass;
    XIMCallback geometryCallback;
    X11WasmICAttributeSet preedit;
    X11WasmICAttributeSet status;
    int focused;
    char *preeditText;
    int preeditTextLength;
};

struct _XOC {
    Display *display;
    char *baseFontNameList;
    char *localeName;
    char *fontName;
    XFontStruct *fontStruct;
    int fontCount;
    XFontStruct **fontStructList;
    char **fontNameList;
    XFontSetExtents extents;
};

extern X11WasmDisplayState x11wasm_browserDisplay;
extern int x11wasm_browserDisplayInitialized;
extern X11WasmAtomName *x11wasm_atomList;
extern X11WasmSelectionOwner *x11wasm_selectionOwnerList;
extern X11WasmGCClip *x11wasm_gcClipList;
extern X11WasmGCDashes *x11wasm_gcDashList;
extern X11WasmTrackedGC *x11wasm_gcList;
extern X11WasmKeyBinding *x11wasm_keyBindingList;
extern X11WasmIMInstantiateCallback *x11wasm_imInstantiateCallbackList;
extern XIC x11wasm_focusedInputContext;
extern char *x11wasm_localeModifiers;
extern char *x11wasm_externalClipboardText;
extern int x11wasm_externalClipboardAvailable;
extern Time x11wasm_externalClipboardTime;
extern Atom x11wasm_nextAtom;
extern XErrorHandler x11wasm_errorHandler;
extern XIOErrorHandler x11wasm_ioErrorHandler;
extern X11WasmCompositionPayload *x11wasm_compositionPayloadList;
extern unsigned long x11wasm_nextCompositionPayloadId;
extern unsigned long x11wasm_eventSerial;
extern unsigned long x11wasm_damageSerial;
extern Time x11wasm_eventTime;
extern int x11wasm_browserTestXErrorCount;
extern int x11wasm_browserTestXIOErrorCount;
extern int x11wasm_browserTestIMInstantiateCount;
extern Display *x11wasm_browserTestIMInstantiateDisplay;
extern XPointer x11wasm_browserTestIMInstantiateClientData;
extern XPointer x11wasm_browserTestIMInstantiateCallData;
extern int x11wasm_browserTestIMDestroyCount;
extern XIM x11wasm_browserTestIMDestroyMethod;
extern XPointer x11wasm_browserTestIMDestroyClientData;
extern XPointer x11wasm_browserTestIMDestroyCallData;
extern unsigned char x11wasm_browserTestLastErrorCode;
extern unsigned char x11wasm_browserTestLastRequestCode;
extern XID x11wasm_browserTestLastResourceId;
extern unsigned long x11wasm_browserTestLastSerial;
extern unsigned int x11wasm_browserTestRequestCodeSum;
extern unsigned long long x11wasm_browserTestRequestCodeMask;

extern const X11WasmKeySymName x11wasm_browserKeySymNames[];
extern const size_t x11wasm_browserKeySymNameCount;
extern const X11WasmExtensionInfo x11wasm_browserExtensions[];
extern const size_t x11wasm_browserExtensionCount;
extern const X11WasmNamedColor x11wasm_browserNamedColors[];
extern const size_t x11wasm_browserNamedColorCount;
extern const char *const x11wasm_browserFontFallbackFamilies[];

int X11WasmQueueTextEventFields(
    int type, unsigned int window, unsigned int codepoint,
    unsigned int state, unsigned int time);
int X11WasmQueueCrossingEvent(
    int type, unsigned int window, unsigned int state,
    int x, int y, unsigned int time);
int X11WasmQueueTextEventFieldsAtWindow(
    int type, unsigned int window, unsigned int codepoint,
    unsigned int state, unsigned int time);
int X11WasmCancelPointerInput(void);
int X11WasmQueuePointerEvent(
    int type,
    unsigned int window,
    unsigned int button,
    unsigned int state,
    int x,
    int y,
    unsigned int time);
int X11WasmQueueCompositionEvent(
    int phase,
    unsigned int window,
    const char *utf8,
    int utf8Length);
int X11WasmQueueFullscreenState(
    unsigned int window,
    int fullscreen,
    unsigned int time);
char *X11WasmTakeCompositionText(
    XEvent *eventPtr,
    int *utf8LengthReturn);
int BrowserQueuePointerEventFields(
    int type,
    unsigned int window,
    unsigned int button,
    unsigned int state,
    int x,
    int y,
    unsigned int time,
    int resetScreenSaver);
unsigned int BrowserPhysicalInputState(void);
int BrowserKeycodeIsDown(KeyCode, const char down[32]);
void BrowserApplyTestModifier(KeyCode);
int BrowserPhysicalPointerPosition(int *x, int *y);
void BrowserQueuePointerWarp(Window root, int x, int y);
typedef enum { BrowserPointerDevice, BrowserKeyboardDevice } BrowserGrabDevice;
typedef struct {
    int type;
    Window window;
    int detail;
    unsigned int state;
    int rootX, rootY;
    Time time;
    KeySym keysym;
    int ime, pinned, testInput;
    uint64_t order;
} BrowserGrabInput;
int BrowserHoldGrabInput(BrowserGrabDevice, BrowserGrabInput *);
void BrowserGrabInputDelivered(BrowserGrabDevice, const BrowserGrabInput *, int);
void BrowserResetGrabStep(BrowserGrabDevice);
int BrowserQueueTestKeyInput(int, Window, KeyCode, int, int, Time);
int BrowserQueueTestPointerInput(int, unsigned, unsigned, unsigned, int, int, Time);
void BrowserResumeGrabbedInput(void);
void BrowserHoldInputProcessing(void);
void BrowserReleaseInputProcessing(void);
int BrowserCoreFrozenBy(Display *, int keyboard);
void BrowserCoreThawForXI(Display *, int pointer, int keyboard);
void BrowserAllowGrabbedInput(Display *, int);
int BrowserReplaySkipsGrab(Window);
void BrowserDeactivateKeyboardGrab(void);
void BrowserQueueGrabCrossing(Window from, Window to, Time time, int mode);
int BrowserQueuePointerCrossingEvents(
    unsigned int state,
    int rootX,
    int rootY,
    unsigned int time);
void BrowserResetScreenSaverForInput(void);
int X11WasmQueueWheelEvent(
    unsigned int window,
    int delta,
    unsigned int state,
    int x,
    int y,
    unsigned int time);
void BrowserAppendPolygonSpan(
    XRectangle **rectsPtr,
    int *countPtr,
    int left,
    int right,
    int y);
void BrowserAppendRectangle(
    XRectangle **rectsPtr,
    int *countPtr,
    const XRectangle *rectPtr);
void BrowserApplyChildWinGravity(
    X11WasmResource *parentPtr,
    unsigned int oldWidth,
    unsigned int oldHeight,
    int deltaX,
    int deltaY);
void BrowserApplyGCClip(
    GC gc,
    Drawable drawable);
void BrowserApplyGCClipAt(GC gc, Drawable drawable, int offsetX, int offsetY);
X11WasmResource *BrowserPointDrawable(X11WasmResource *window, int *x, int *y);
X11WasmResource *BrowserDrawableRectangle(X11WasmResource *window, int *x, int *y,
        int *width, int *height);
void BrowserApplyGCStyleAt(GC gc, int offsetX, int offsetY);
void BrowserPaintStyledRectangle(X11WasmResource *resource, GC gc, GC style, unsigned long pixel,
        int x, int y, unsigned int width, unsigned int height);
void BrowserStrokeArcs(X11WasmResource *resource, GC gc, XArc *arcs, int count);
void BrowserPaintFilledRectangle(X11WasmResource *resource, GC gc, unsigned long pixel,
        int x, int y, unsigned int width, unsigned int height);
void BrowserApplyGCStyle(
    GC gc);
void BrowserReplaceGCReference(X11WasmResource **slot, X11WasmResource *resource);
void BrowserFreeReferencedResource(X11WasmResource *resource);
void BrowserReleaseGCResources(GC gc);
void BrowserApplyGCValues(
    GC gc,
    unsigned long mask,
    XGCValues *values);
char *BrowserApplyICAttributes(
    X11WasmICAttributeSet *attributesPtr,
    XVaNestedList list,
    char *name);
void BrowserApplyNetWmStateAtom(
    Window window,
    X11WasmResource *resourcePtr,
    Atom netWmStateAtom,
    long action,
    Atom stateAtom);
void BrowserApplyNetWmStateClientMessage(
    XClientMessageEvent *eventPtr);
unsigned long BrowserApplyRasterFunction(
    int function,
    unsigned long source,
    unsigned long dest,
    unsigned int depth);
unsigned long BrowserApplyPlaneMaskedRasterFunction(
    int function,
    unsigned long source,
    unsigned long dest,
    unsigned int depth,
    unsigned long planeMask);
void BrowserApplyWindowAttributes(
    X11WasmResource *resourcePtr,
    unsigned long mask,
    XSetWindowAttributes *atts);
void BrowserApplyWindowColormapWindowsProperty(
    Window window,
    X11WasmProperty *propertyPtr);
void BrowserApplyWindowIconProperty(
    Window window,
    Atom property,
    Atom type,
    int format,
    _Xconst unsigned char *data,
    int nelements);
void BrowserApplyWindowMetadataProperty(
    Window window,
    Atom property,
    X11WasmProperty *propertyPtr);
void BrowserApplyWindowOpacityProperty(
    Window window,
    Atom property,
    Atom type,
    int format,
    _Xconst unsigned char *data,
    int nelements);
void BrowserApplyWindowProtocolsProperty(
    Window window,
    X11WasmProperty *propertyPtr);
void BrowserApplyWindowStandardColormapProperty(
    Window window,
    Atom property,
    X11WasmProperty *propertyPtr);
void BrowserApplyWindowStateProperty(
    Window window,
    X11WasmProperty *propertyPtr);
unsigned int BrowserAsciiKeycodeFromKeySym(
    KeySym keySym);
int BrowserAtomIsValid(
    Atom atom);
int BrowserBadMatchOrError(
    Display **displayPtr,
    XID resource,
    unsigned char requestCode);
KeySym BrowserBaseAsciiKeySymForKeycode(
    unsigned int keycode);
int BrowserBitmapBytesPerLine(
    unsigned int width);
int BrowserBitmapGetPixel(
    X11WasmResource *resourcePtr,
    unsigned int x,
    unsigned int y);
void BrowserBitmapPutPixel(
    X11WasmResource *resourcePtr,
    unsigned int x,
    unsigned int y,
    int bit);
int BrowserVisibilityVisibleRect(X11WasmResource *resourcePtr, BrowserVisibilityRect *rectPtr, Bool includeBorder);
void BrowserDeactivatePointerGrab(void);
void BrowserClampPointerToGrabConfine(
    int *rootXPtr,
    int *rootYPtr);
unsigned short BrowserClampUShort(
    unsigned int value);
short BrowserClampShort(
    int value);
void BrowserClearEventQueue(void);
void BrowserClearExternalClipboardText(void);
void BrowserClearFontPath(void);
void BrowserClearHostAccessList(void);
void BrowserClearCompositionPayloads(unsigned long clientId);
void BrowserClearInputContext(
    void);
void BrowserClearICPreeditText(
    XIC inputContext);
void BrowserClearKeycodeRange(
    unsigned int firstKeycode,
    unsigned int count);
void BrowserClearRectangle(
    XRectangle *rectPtr);
X11WasmResource *BrowserCirculateSubwindow(
    X11WasmResource *parentPtr,
    int direction,
    int *placePtr);
X11WasmResource *BrowserFindCirculateSubwindow(
    X11WasmResource *parentPtr,
    int direction,
    int *placePtr);
Atom BrowserAtomPairAtom(void);
Atom BrowserClipboardSelectionAtom(void);
int BrowserCollectVisualInfos(
    Display *display,
    long mask,
    const XVisualInfo *templatePtr,
    XVisualInfo *infoList);
int BrowserColormapOrError(
    Display **displayPtr,
    Colormap colormap,
    unsigned char requestCode,
    int allowNone);
X11WasmResource *BrowserColormapResource(
    Colormap colormap);
void BrowserInitDefaultColorCells(X11WasmResource *map, const Screen *screen);
void BrowserInitColormapCells(X11WasmResource *map, unsigned long client);
int BrowserColorSlotFree(X11WasmResource *map, int bank, unsigned long key);
void BrowserCreateWritableCell(X11WasmResource *map, int bank, unsigned long key, unsigned long owner);
void BrowserShareColorComponent(X11WasmResource *map, unsigned long pixel, unsigned long source, int channel);
void BrowserMoveColormapColors(X11WasmResource *from, X11WasmResource *to, unsigned long client);
void BrowserCloseColorAllocations(unsigned long client, int mode, Bool temporaryOnly);
int BrowserCompleteRequest(
    Display *display,
    int flush);
const char *BrowserCompositionEventName(
    int phase);
Atom BrowserCompoundTextAtom(void);
Atom BrowserLengthAtom(void);
Atom BrowserMultipleAtom(void);
int BrowserConvertExternalClipboardSelection(
    BrowserClient *client,
    Window requestor,
    Atom selection,
    Atom target,
    Atom property,
    Time time);
int BrowserConvertUtf8ListToEncoding(
    char **list,
    int count,
    Atom encoding,
    char ***convertedListPtr);
XImage *BrowserConvertImageForPut(
    X11WasmResource *resourcePtr,
    GC gc,
    XImage *image,
    int srcX,
    int srcY,
    unsigned int width,
    unsigned int height);
int BrowserCopyDestinationRectangle(
    X11WasmResource *sourcePtr,
    X11WasmResource *targetPtr,
    int srcX,
    int srcY,
    unsigned int width,
    unsigned int height,
    int destX,
    int destY,
    XRectangle *rectPtr);
void BrowserCopyGCComponents(
    GC src,
    GC dest,
    unsigned long mask);
void BrowserCopyGCValueFields(
    GC src,
    XGCValues *dest,
    unsigned long mask);
XRectangle *BrowserCopyRectangleList(
    const XRectangle *rects,
    int count,
    int *countPtr,
    XRectangle *extentsPtr);
void BrowserCopyString(
    char *buffer,
    int length,
    const char *string);
int BrowserCopyTargetContains(
    GC gc,
    int x,
    int y);
Region BrowserCopyWindowShape(X11WasmResource *window, GC gc);
int BrowserCopyWithInferiors(Display *display, X11WasmResource *source, X11WasmResource *target,
        GC gc, int sx, int sy, unsigned int width, unsigned int height, int dx, int dy,
        unsigned long plane);
int BrowserCopyTargetRectangle(
    X11WasmResource *targetPtr,
    unsigned int width,
    unsigned int height,
    int destX,
    int destY,
    XRectangle *rectPtr);
int BrowserCreateGlyphCursorImage(
    X11WasmResource *cursorPtr,
    unsigned int sourceChar,
    unsigned int maskChar,
    XColor _Xconst *foreground,
    XColor _Xconst *background);
int BrowserCreatePixmapCursorImage(
    X11WasmResource *cursorPtr,
    Pixmap source,
    Pixmap mask,
    XColor *foreground,
    XColor *background,
    unsigned int hotX,
    unsigned int hotY);
void BrowserFreeCursorSnapshot(
    X11WasmResource *resourcePtr);
int BrowserRecreateCursorImage(
    X11WasmResource *cursorPtr);
X11WasmProperty *BrowserCreateProperty(
    X11WasmResource *resourcePtr,
    Atom atom);
X11WasmSelectionOwner *BrowserCreateSelectionOwner(
    Atom selection);
unsigned char BrowserCursorColorByte(
    unsigned short value);
int BrowserCursorColorIsDefaultBlack(
    const XColor *colorPtr);
int BrowserCursorColorIsDefaultWhite(
    const XColor *colorPtr);
int BrowserCursorFontResource(
    X11WasmResource *resourcePtr);
X11WasmResource *BrowserCursorResourceOrError(
    Display **displayPtr,
    Cursor cursor,
    unsigned char requestCode);
unsigned int BrowserCursorShape(
    Cursor cursor);
void BrowserRetainCursor(
    Cursor cursor);
void BrowserReleaseCursor(
    Cursor cursor);
void BrowserSetPointerGrabCursor(
    Cursor cursor);
void BrowserSetWindowCursor(
    X11WasmResource *resourcePtr,
    Cursor cursor);
void BrowserDStringAppendHexByte(
    X11WasmDString *dsPtr,
    unsigned char byte);
int BrowserDefaultErrorHandler(
    Display *display,
    XErrorEvent *eventPtr);
int BrowserDefaultIOErrorHandler(
    Display *display);
void BrowserDeleteGCClip(
    GC gc);
void BrowserDeleteGCDashes(
    GC gc);
int BrowserDeleteProperty(
    X11WasmResource *resourcePtr,
    Atom atom);
void BrowserApplyCloseDownMode(unsigned long clientId, int mode);
void BrowserDeleteRetainedResources(Bool temporaryOnly);
void BrowserRestoreRetainedSaveSets(unsigned long owner, Bool temporaryOnly);
void BrowserForgetSavedWindow(Window window);
void BrowserDeleteSelectionOwner(
    Atom selection);
void BrowserDeleteSelectionOwnersForWindow(
    Window window);
unsigned long BrowserDepthPlaneMask(
    unsigned int depth);
int BrowserDestroyWindowResource(
    X11WasmResource *resourcePtr);
char *BrowserDisplayName(
    const char *displayName);
void BrowserDrawUtf8ImageText(
    Display *display,
    Drawable drawable,
    XFontSet fontSet,
    GC gc,
    int x,
    int y,
    const char *utf8,
    int length);
int BrowserDrawUtf8Text(
    Display *display,
    Drawable drawable,
    GC gc,
    int x,
    int y,
    const char *utf8,
    int length,
    unsigned char requestCode);
int BrowserResolveDrawableGC(
    Display **displayPtr,
    X11WasmResource *resourcePtr,
    Drawable drawable,
    GC *gcPtr,
    unsigned char requestCode);
int BrowserActivatePassiveButtonGrab(
    Window eventWindow,
    unsigned int button,
    unsigned int state,
    Time time);
int BrowserActivatePassiveKeyGrab(
    Window eventWindow,
    unsigned int keycode,
    unsigned int state,
    Time time);
void BrowserForgetClientGrabs(Display *display);
void BrowserDeletePassiveGrabsForWindow(
    Window window);
X11WasmResource *BrowserDrawableResourceOrError(
    Display **displayPtr,
    Drawable drawable,
    unsigned char requestCode);
char *BrowserDupCountedString(
    const unsigned char *string,
    int maxLength);
char *BrowserDupString(
    const char *string);
int BrowserEnsureBitmapStorage(
    X11WasmResource *resourcePtr);
int BrowserEnsurePixmapBacking(
    X11WasmResource *resourcePtr);
int BrowserErrorCodeForName(
    const char *name,
    int *codePtr);
const char *BrowserErrorText(
    int code);
long BrowserEventMask(
    const XEvent *eventPtr);
int BrowserEventMatchesFocusedIC(
    XEvent *eventPtr,
    Window window);
int BrowserEventMatchesWindowMask(
    const XEvent *eventPtr,
    Window window,
    long mask);
Window BrowserEventWindow(
    const XEvent *eventPtr);
int BrowserDecodeSizeHintsProperty(
    const unsigned char *data,
    unsigned long nitems,
    XSizeHints *hintsReturn,
    long *suppliedReturn);
int BrowserExternalClipboardTextProperty(
    Atom target,
    XTextProperty *textPropPtr);
void BrowserFailQueuedSelectionRequestsForOwner(
    Window owner, Atom selection);
Status BrowserFetchTextPropertyString(
    Display *display,
    Window window,
    Atom property,
    char **stringReturn);
Visual *BrowserFindVisual(Screen *screen, VisualID id, int *depthReturn);
void BrowserFillVisualInfo(
    XVisualInfo *infoPtr,
    Visual *visualPtr,
    int screen,
    int depth);
int BrowserFilterEventForIM(
    XEvent *eventPtr,
    Window window);
const X11WasmExtensionInfo *BrowserFindExtension(
    const char *name);
X11WasmGCClip *BrowserFindGCClip(
    GC gc,
    int create);
X11WasmGCDashes *BrowserFindGCDashes(
    GC gc,
    int create);
int BrowserFindHostAddress(
    const XHostAddress *hostPtr);
char *BrowserCopyStringProperty(X11WasmResource *resource, Atom atom);
X11WasmProperty *BrowserFindProperty(
    X11WasmResource *resourcePtr,
    Atom atom);
X11WasmSelectionOwner *BrowserFindSelectionOwner(
    Atom selection);
X11WasmResource *BrowserFindTopVisibleChildAt(
    X11WasmResource *parentPtr,
    int x,
    int y);
char *BrowserFirstFontName(
    const char *nameList);
int BrowserFlushToJs(
    Display *display);
int BrowserFontCharWidth(
    const XFontStruct *fontPtr);
char *BrowserFontFamilyFromName(
    const char *name);
int BrowserFontField(
    const char *name,
    int field,
    const char **startPtr,
    size_t *lengthPtr);
int BrowserFontFieldInt(
    const char *name,
    int field);
void BrowserFontMetricsForPixelSize(
    int pixelSize,
    int *charWidthPtr,
    int *ascentPtr,
    int *descentPtr);
void BrowserFontMetricsFromName(
    const char *name,
    int *pixelSizePtr,
    int *charWidthPtr,
    int *ascentPtr,
    int *descentPtr);
int BrowserFontNameListCount(
    const char *nameList);
int BrowserFontPatternHasWildcards(
    const char *pattern,
    size_t patternLength);
int BrowserFontPatternIsWildcard(
    const char *pattern,
    size_t patternLength);
int BrowserFindBdfFonts(Display *display, const char *pattern, char **names, int limit,
        XFontStruct **metrics);
void BrowserLoadBdfFont(Display *display, const char *name, X11WasmResource *font);
void BrowserFreeBdfBitmaps(struct BrowserBdfBitmaps *bitmaps);
typedef enum { FontSetMb, FontSetWc, FontSetUtf8 } BrowserFontEncoding;
Bool BrowserBdfDrawFontSet(XFontSet fs, BrowserFontEncoding encoding, const void *text,
        int count, Display *display, Drawable drawable, GC gc, int x, int y, Bool image);
Bool BrowserBdfExtents(XFontSet fs, BrowserFontEncoding encoding, const void *text, int count,
        int *width, int *chars, XRectangle *ink, XRectangle *logical, int capacity,
        XRectangle *inkBuffer, XRectangle *logicalBuffer);
int BrowserUtf8DecodeOneCounted(const unsigned char *bytes, int length, unsigned int *codepoint);
GC BrowserImageTextStyle(GC gc, X11WasmGC *effective);
int BrowserBdfGlyphRun(const X11WasmResource *font, X11WasmResource *target, GC gc, GC style,
        int x, int y, const unsigned char *text, int count, int twoByte);
int BrowserBdfFontHasGlyph(const XFontStruct *metrics, unsigned int code);
XFontStruct *BrowserCopyFontMetrics(const XFontStruct *source, Font fid);
int BrowserFontPatternMatches(
    const char *pattern,
    size_t patternLength,
    const char *string);
int BrowserFontPixelSize(
    const char *name);
int BrowserFontPointSize(
    const char *name,
    int pixelSize);
X11WasmResource *BrowserFontResourceOrError(
    Display **displayPtr,
    Font font,
    unsigned char requestCode);
int BrowserFontResourceTextWidth(
    X11WasmResource *resourcePtr,
    int fallbackCharWidth,
    const char *utf8,
    int length);
void BrowserFontSetMetrics(
    XFontSet fontSet,
    int *ascentPtr,
    int *descentPtr);
int BrowserFontSetTextEscapement(
    XFontSet fontSet,
    const char *utf8,
    int byteCount);
int BrowserFontSetTextExtents(
    XFontSet fontSet,
    const char *utf8,
    int byteCount,
    XRectangle *overallInkReturn,
    XRectangle *overallLogicalReturn);
Status BrowserFontSetTextPerCharExtents(
    XFontSet fontSet,
    const char *utf8,
    int byteCount,
    XRectangle *inkExtentsBuffer,
    XRectangle *logicalExtentsBuffer,
    int bufferSize,
    int *numChars,
    XRectangle *overallInkReturn,
    XRectangle *overallLogicalReturn);
int BrowserFontTextWidth(
    const XFontStruct *fontPtr,
    const char *utf8,
    int length);
int BrowserFontUnderlinePosition(
    const XFontStruct *fontPtr);
int BrowserFontUnderlineThickness(
    const XFontStruct *fontPtr);
char *BrowserFontXLFD(
    const char *name,
    int scalable);
X11WasmResource *BrowserFontableResourceOrError(
    Display **displayPtr,
    XID fontable,
    unsigned char requestCode,
    XID *resolvedId);
void BrowserForgetCompositionPayload(
    unsigned long payloadId);
void BrowserForgetHostAddress(
    const XHostAddress *hostPtr);
void BrowserForgetIMInstantiateCallbacks(
    Display *display);
void BrowserFreeColorList(
    X11WasmResource *resourcePtr);
void BrowserFreePixmapBacking(
    X11WasmResource *resourcePtr);
void BrowserFreeProperty(
    X11WasmProperty *propertyPtr);
void BrowserResetAtomsAndProperties(void);
void BrowserFreePropertyList(
    X11WasmResource *resourcePtr);
void BrowserFreeTemporaryStringList(
    char **list,
    int count);
int BrowserGCChangeValueMaskIsValid(
    unsigned long mask);
int BrowserGCClipContains(
    GC gc,
    int x,
    int y);
int BrowserGCClipMaskContains(
    GC gc,
    int x,
    int y);
int BrowserGCScreen(GC gc);
unsigned int BrowserGCDepth(
    GC gc);
GContext BrowserGCContext(
    GC gc);
int BrowserGCDepthsMatchOrError(
    Display **displayPtr,
    GC src,
    GC dest,
    unsigned char requestCode);
int BrowserGCGetValueMaskIsValid(
    unsigned long mask);
unsigned int BrowserGCLineWidth(
    GC gc);
GC BrowserGCOrError(
    Display **displayPtr,
    GC gc,
    unsigned char requestCode);
unsigned long BrowserGCPixel(
    GC gc);
int BrowserGCValueMaskOrError(
    Display **displayPtr,
    unsigned long mask,
    unsigned char requestCode);
int BrowserGetGCDashes(
    GC gc,
    const unsigned char **patternPtr,
    int *countPtr);
int BrowserGetImageDrawableMatches(
    Display **displayPtr,
    X11WasmResource *resourcePtr,
    Drawable drawable,
    int x,
    int y,
    unsigned int width,
    unsigned int height);
Window BrowserGetFocusWindow(void);
Window BrowserGetGrabWindow(void);
int BrowserGrabModeIsValid(
    int mode);
int BrowserHasCasePrefix(
    const char *string,
    const char *prefix);
int BrowserHexDigit(
    int ch);
Window BrowserHitTestRoot(
    int rootX,
    int rootY,
    int *xPtr,
    int *yPtr);
int BrowserHostAddressMatches(
    const X11WasmHostEntry *entryPtr,
    const XHostAddress *hostPtr);
int BrowserHostFamilyIsValid(
    int family);
int BrowserICAllowsLookup(
    XIC inputContext,
    XKeyPressedEvent *event);
void BrowserUpdateFocusedICPreedit(
    Window target,
    int phase,
    const char *utf8,
    int utf8Length);
int BrowserIMInstantiateCallbackExists(
    Display *display,
    XIDProc callback,
    XPointer clientData);
int BrowserIMSupportsStyle(
    XIM inputMethod,
    XIMStyle style);
int BrowserIconDimensionMatches(
    unsigned int value,
    int minValue,
    int maxValue,
    int increment);
int BrowserIconMatchesAnySizeHint(
    unsigned int width,
    unsigned int height,
    const XIconSize *hints,
    int hintCount,
    unsigned long long *penaltyPtr);
int BrowserIconMatchesSizeHint(
    unsigned int width,
    unsigned int height,
    const XIconSize *hintPtr,
    unsigned long long *penaltyPtr);
unsigned int BrowserIconPropertyCardinal(
    const unsigned char *data,
    int index);
int BrowserImageAddPixel(
    XImage *image,
    long value);
void BrowserImageApplyPlaneMask(
    XImage *image,
    unsigned long planeMask);
int BrowserImageBitsPerPixel(
    unsigned int depth);
int BrowserImageBytesPerLine(
    unsigned int width,
    int bitsPerPixel,
    int bitmapPad);
int BrowserImageDataLength(
    XImage *image);
int BrowserImageDestroy(
    XImage *image);
int BrowserImageFormatIsValid(
    int format);
int BrowserImageStorageLength(
    XImage *image);
unsigned long BrowserImageGetPixel(
    XImage *image,
    int x,
    int y);
int BrowserImagePutPixel(
    XImage *image,
    int x,
    int y,
    unsigned long pixel);
XImage *BrowserImageSubImage(
    XImage *image,
    int x,
    int y,
    unsigned int width,
    unsigned int height);
void BrowserInitDisplay(void);
void BrowserInitGC(Display *display, X11WasmGC *state);
void BrowserInitImageFuncs(
    XImage *image);
void BrowserInitKeyboardMap(
    X11WasmDisplayState *state);
void BrowserInitModifierMap(
    X11WasmDisplayState *state);
int BrowserInitPixmapBackingImage(
    X11WasmResource *resourcePtr,
    XImage *imagePtr);
int BrowserInitialWmStateForMap(
    Display *display,
    Window window);
Window BrowserInputContextWindow(
    XIC inputContext);
int BrowserIntersectRectangles(
    const XRectangle *aPtr,
    const XRectangle *bPtr,
    XRectangle *destPtr);
int BrowserInvokeAfterFunction(
    Display *display);
int BrowserIsAlgorithmicUnicodeCodepoint(
    unsigned int codepoint);
int BrowserIsKnownGC(
    GC gc);
int BrowserIsSyntheticKeyEvent(
    XKeyPressedEvent *event);
int BrowserIsUnicodeKeySym(
    KeySym keySym);
unsigned int BrowserJsXId(
    XID xid);
KeySym BrowserLookupDeviceKeySym(unsigned int keycode, int index, int width,
    const KeySym base[256][2], const unsigned char explicitMap[256],
    const KeySym (*extra)[256]);
int BrowserModifierMappingIsBusy(const XModifierKeymap *, int oldMaxKeyPerMod,
    const KeyCode *oldMap, const char down[32]);
KeySym BrowserKeySymForKeycodeLevel(
    unsigned int keycode,
    int index);
KeySym BrowserKeySymFromCodepoint(
    unsigned int codepoint);
unsigned int BrowserKeycodeFromKeySym(
    KeySym keySym);
KeySym BrowserKnownKeySymForKeycode(
    unsigned int keycode);
unsigned int BrowserKnownKeycodeForKeySym(
    KeySym keySym);
int BrowserLatin1FromKeySym(
    KeySym keySym,
    unsigned char *bytePtr);
unsigned char BrowserApplyControlModifier(
    unsigned char byte);
int BrowserLookupReboundKeySym(
    KeySym keySym,
    unsigned int state,
    char *buffer,
    int bytes);
void BrowserLinkChildAfter(
    X11WasmResource *resourcePtr,
    X11WasmResource *parentPtr,
    X11WasmResource *siblingPtr);
void BrowserLinkChildAtBottom(
    X11WasmResource *resourcePtr,
    Window parent);
void BrowserLinkChildAtTop(
    X11WasmResource *resourcePtr,
    Window parent);
void BrowserLinkChildBefore(
    X11WasmResource *resourcePtr,
    X11WasmResource *parentPtr,
    X11WasmResource *siblingPtr);
int BrowserLocaleModifiersDisableIM(void);
int BrowserLookupColorEntry(
    Colormap colormap,
    unsigned long pixel,
    XColor *colorPtr);
Status BrowserLookupStatus(
    int length,
    KeySym keySym);
int BrowserLookupUtf8String(
    XKeyPressedEvent *event,
    char *buffer,
    int bytes,
    KeySym *keySymReturn,
    Status *statusReturn);
void BrowserMarkResourceDamage(
    X11WasmResource *resourcePtr,
    int x,
    int y,
    unsigned int width,
    unsigned int height);
X11WasmNestedList *BrowserNestedListFromXVa(
    XVaNestedList list);
Atom BrowserNetWmIconAtom(void);
Atom BrowserNetWmStateAtom(void);
char *BrowserNextFontName(
    const char **cursorPtr);
unsigned int BrowserNextSyntheticKeycode(void);
int BrowserNormalizeCopyArea(
    X11WasmResource *sourcePtr,
    X11WasmResource *targetPtr,
    int *srcXPtr,
    int *srcYPtr,
    unsigned int *widthPtr,
    unsigned int *heightPtr,
    int *destXPtr,
    int *destYPtr);
unsigned int BrowserNormalizeKeycode(
    unsigned int keycode,
    KeySym keySym);
void BrowserNotifyIMInstantiateCallbacks(void);
void BrowserNotifyProperty(
    X11WasmResource *resourcePtr,
    Atom atom,
    int state);
void BrowserCaptureVisibilitySnapshot(
    X11WasmResource *resourcePtr,
    BrowserVisibilitySnapshot *snapshotPtr);
int BrowserMaintainsBacking(X11WasmResource *window);
void BrowserUpdateWindowBacking(X11WasmResource *window);
void BrowserWindowShapeChanged(X11WasmResource *window, int kind);
void BrowserSyncWindowShapeTree(X11WasmResource *window);
void BrowserFreeVisibilitySnapshot(
    BrowserVisibilitySnapshot *snapshotPtr);
void BrowserQueueNewlyVisibleExposes(
    X11WasmResource *resourcePtr,
    BrowserVisibilitySnapshot *snapshotPtr,
    Window excludeSubtree);
void BrowserRefreshVisibilityTree(
    X11WasmResource *resourcePtr);
void BrowserReleaseColormap(Colormap colormap);
void BrowserNotifyWindowColormap(
    X11WasmResource *resourcePtr,
    Colormap oldColormap);
int BrowserOptionalGCOrError(
    Display **displayPtr,
    GC gc,
    unsigned char requestCode);
int BrowserOptionalPropertyAtomOrError(
    Display **displayPtr,
    Atom atom,
    unsigned char requestCode);
int BrowserParseColor(
    const char *name,
    XColor *colorPtr);
int BrowserParseHexComponent(
    const char *string,
    size_t digits,
    unsigned int *valuePtr);
int BrowserParseKeySymHex(
    const char *string,
    size_t minDigits,
    size_t maxDigits,
    unsigned long *valuePtr);
int BrowserParseRgbHexSpec(
    const char *string,
    unsigned int *redPtr,
    unsigned int *greenPtr,
    unsigned int *bluePtr);
int BrowserParseRgbiComponent(
    const char **cursorPtr,
    unsigned int *valuePtr);
int BrowserParseRgbiSpec(
    const char *string,
    unsigned int *redPtr,
    unsigned int *greenPtr,
    unsigned int *bluePtr);
X11WasmResource *BrowserPixmapResourceOrError(
    Display **displayPtr,
    Pixmap pixmap,
    unsigned char requestCode);
int BrowserPointerGrabAllowsEvent(
    const XEvent *eventPtr);
int BrowserPointerGrabEventMaskIsValid(
    unsigned int eventMask);
unsigned int BrowserPointerButtonMask(
    unsigned int button);
int BrowserPopEvent(
    XEvent *eventPtr,
    int *internalPtr);
int BrowserPopMatchingEvent(
    Window window,
    long mask,
    XEvent *eventPtr);
int BrowserTakeQueuedEvent(
    Display *display,
    X11WasmQueuedEventPredicate predicate,
    XPointer arg,
    int remove,
    XEvent *eventPtr,
    int *internalPtr,
    uint64_t *checkedThrough);
int BrowserWindowMaskQueuedEvent(
    Display *display,
    XEvent *eventPtr,
    XPointer arg);
Atom BrowserInternAtomBytes(Display *, const char *, size_t, Bool);
const char *BrowserAtomNameBytes(Display *, Atom, size_t *);
Atom BrowserPredefinedAtom(
    const char *name);
const char *BrowserPredefinedAtomName(
    Atom atom);
Atom BrowserPropertyAtomAt(
    const unsigned char *data,
    unsigned long index);
int BrowserPropertyAtomOrError(
    Display **displayPtr,
    Atom atom,
    unsigned char requestCode);
int BrowserPropertyByteLength(
    int format,
    int nelements);
int BrowserPropertyChangeOrError(
    Display **displayPtr,
    X11WasmProperty *propertyPtr,
    Atom property,
    Atom type,
    int format,
    int mode,
    unsigned char requestCode);
int BrowserPropertyElementBytes(
    int format);
int BrowserPropertyIsTextEncoding(
    Atom type);
int BrowserPropertyValueOrError(
    Display **displayPtr,
    XID resourceId,
    unsigned char requestCode);
int BrowserPutImageDrawableMatches(
    Display **displayPtr,
    X11WasmResource *resourcePtr,
    Drawable drawable,
    XImage *image);
int BrowserQueueColormapNotify(
    X11WasmResource *resourcePtr,
    Colormap colormap,
    Bool isNew,
    int state);
int BrowserQueueConfigureNotify(
    X11WasmResource *resourcePtr,
    Window above);
int BrowserQueueConfigureRequest(
    X11WasmResource *resourcePtr,
    unsigned int valueMask,
    XWindowChanges *changes);
int BrowserQueueResizeRequest(
    X11WasmResource *resourcePtr,
    unsigned int valueMask,
    XWindowChanges *changes);
int BrowserQueueCirculateNotify(
    X11WasmResource *resourcePtr,
    int place);
int BrowserQueueCirculateRequest(
    X11WasmResource *resourcePtr,
    int place);
int BrowserFinishCopyExposure(
    Display *display,
    X11WasmResource *sourcePtr,
    X11WasmResource *targetPtr,
    Drawable drawable,
    GC gc,
    int srcX,
    int srcY,
    unsigned int width,
    unsigned int height,
    int destX,
    int destY,
    unsigned char requestCode);
int BrowserQueueCreateNotify(
    X11WasmResource *resourcePtr);
int BrowserQueueDestroyNotify(
    X11WasmResource *resourcePtr);
int BrowserQueueTransitionEvent(XEvent *event);
int BrowserQueueEvent(
    XEvent *eventPtr);
int BrowserQueueEventInternal(
    XEvent *eventPtr,
    int internal);
int BrowserQueueEventWhenIdle(
    const XEvent *eventPtr);
int BrowserQueueMappingNotify(
    int request,
    int firstKeycode,
    int count);
int BrowserQueueExpose(
    X11WasmResource *resourcePtr,
    int x,
    int y,
    unsigned int width,
    unsigned int height);
void BrowserQueueViewableExposeTree(
    X11WasmResource *resourcePtr);
int BrowserQueueGraphicsExposeEvent(
    Display *display,
    Drawable drawable,
    const XRectangle *rectPtr,
    int count,
    unsigned char requestCode);
int BrowserQueueGravityNotify(
    X11WasmResource *resourcePtr);
int BrowserQueueMapNotify(
    X11WasmResource *resourcePtr);
int BrowserQueueMapRequest(
    X11WasmResource *resourcePtr);
int BrowserQueueKeyEventFields(
    int type,
    unsigned int window,
    unsigned int keycode,
    unsigned int keySym,
    unsigned int state,
    int x,
    int y,
    unsigned int time,
    int imeControl);
int BrowserQueueKeyEventFieldsAtWindow(
    int type,
    unsigned int window,
    unsigned int keycode,
    unsigned int keySym,
    unsigned int state,
    int x,
    int y,
    unsigned int time,
    int imeControl);
int BrowserQueueNoExposeEvent(
    Display *display,
    Drawable drawable,
    unsigned char requestCode);
int BrowserQueueReparentNotify(
    X11WasmResource *resourcePtr,
    Window oldParent,
    Window newParent,
    int x,
    int y);
int BrowserQueueUnmapNotify(
    X11WasmResource *resourcePtr,
    Bool fromConfigure);
int BrowserQueueRawFocusEvent(
    Window window,
    int type,
    Time time);
int BrowserFocusEndpointDetail(
    int type,
    Window oldTarget,
    Window nextTarget);
int BrowserQueueSelectionClear(
    BrowserClient *client,
    Window owner,
    Atom selection,
    Time time,
    unsigned long serial);
int BrowserQueueSelectionNotify(
    BrowserClient *client,
    Window requestor,
    Atom selection,
    Atom target,
    Atom property,
    Time time);
int BrowserQueueSelectionRequest(
    BrowserClient *client,
    Window owner,
    Window requestor,
    Atom selection,
    Atom target,
    Atom property,
    Time time);
int BrowserQueueVisibilityNotify(
    X11WasmResource *resourcePtr,
    int state);
int BrowserRawTextListToTextProperty(
    char **list,
    int count,
    Atom encoding,
    XTextProperty *textPropReturn);
char *BrowserReadICAttributes(
    X11WasmICAttributeSet *attributesPtr,
    XVaNestedList list,
    char *name);
int BrowserReadPixmapBacking(
    X11WasmResource *resourcePtr,
    XImage *destImage,
    int srcX,
    int srcY,
    unsigned int width,
    unsigned int height);
void BrowserRecordFocusChangeTime(
    Time time);
int BrowserRectangleCoveredByList(
    const XRectangle *rectPtr,
    const XRectangle *rects,
    int count);
int BrowserRectangleIsEmpty(
    const XRectangle *rectPtr);
void BrowserRegionAppendRectangle(
    X11WasmRegion *regionPtr,
    const XRectangle *rectPtr);
void BrowserRegionClear(
    X11WasmRegion *regionPtr);
void BrowserRegionSetRectangles(
    X11WasmRegion *regionPtr,
    const XRectangle *rects,
    int count);
void BrowserRegisterGC(
    Display *display,
    GC gc,
    GContext gcontext,
    const X11WasmResource *drawable);
int BrowserDeleteRegisteredGC(
    GC gc);
void BrowserRememberHostAddress(
    const XHostAddress *hostPtr);
void BrowserRememberKeycode(
    unsigned int keycode,
    KeySym keySym);
int BrowserSetKeycodeMapping(
    unsigned int keycode,
    const KeySym *keysyms,
    int keysymsPerKeycode);
int BrowserReportCurrentXError(Display *display, int code, XID resource,
    unsigned char request, unsigned char minor);
int BrowserReportXError(
    Display *display,
    int errorCode,
    XID resourceId,
    unsigned char requestCode,
    unsigned char minorCode);
Time BrowserRequestEffectiveTime(
    Time time);
int BrowserRequestTimeIsValid(
    Time time,
    Time lastChangeTime);
void BrowserReleaseInputForUnviewableWindow(
    X11WasmResource *resourcePtr);
void BrowserDiscardICCompositionEvents(
    XIC inputContext);
void BrowserReleasePassiveKeyboardGrabIfIdle(void);
void BrowserReleasePassivePointerGrabIfIdle(
    unsigned int state);
void BrowserRecordPointerMotion(
    int rootX,
    int rootY,
    Time time);
void BrowserResetHostAccessControl(void);
int BrowserResizeRoot(
    unsigned int width,
    unsigned int height,
    int queueEvents);
Window BrowserResolveEventWindow(
    Window window);
Window BrowserResolveKeyEventWindow(
    Window window);
Window BrowserResolvePointerEventWindow(
    Window window,
    int *xPtr,
    int *yPtr);
void BrowserResolveWindowBackgroundStyle(
    X11WasmResource *resourcePtr,
    int *hasPixelPtr,
    unsigned long *pixelPtr,
    Pixmap *pixmapPtr);
void BrowserResolveWindowBorderStyle(
    X11WasmResource *resourcePtr,
    int *hasPixelPtr,
    unsigned long *pixelPtr,
    Pixmap *pixmapPtr);
Cursor BrowserResolveWindowCursorStyle(
    X11WasmResource *resourcePtr);
int BrowserResourceIsVisible(
    X11WasmResource *resourcePtr);
int BrowserResourceSupportsProtocol(
    X11WasmResource *resourcePtr,
    Atom protocolAtom);
void BrowserRevertInputFocusForUnviewableWindow(
    X11WasmResource *resourcePtr);
int BrowserResourceWantsEvent(
    X11WasmResource *resourcePtr,
    long mask);
Window BrowserSelectedInputTarget(Window window, long mask, int propagate, Display *grabber);
Window BrowserSelectedEventTarget(
    Window window,
    long eventMask,
    int propagate);
void BrowserRestackWindow(
    X11WasmResource *resourcePtr,
    unsigned int valueMask,
    XWindowChanges *changes);
int BrowserScreenMillimeters(
    int pixels);
int BrowserScreenOrError(
    Display *display,
    int screen,
    int requestCode);
Time BrowserSelectionEventTime(
    Time time);
void BrowserSortPolygonIntersections(
    BrowserPolygonIntersection *intersections,
    int count);
Window BrowserSelectionOwnerWindow(
    Atom selection);
int BrowserSelectionTargetIsText(
    Atom target);
Window BrowserSendEventTarget(
    Window window, Bool propagate, long *mask);
void BrowserSetCommonEventFields(
    XEvent *eventPtr,
    int type,
    Window window,
    Time time);
void BrowserSetExternalClipboardText(
    const char *utf8,
    int utf8Length);
void BrowserSetFontProperty(
    XFontStruct *fontPtr,
    int *indexPtr,
    Atom name,
    unsigned long value);
void BrowserSetFontSetExtents(
    XFontSetExtents *extentsPtr,
    int charWidth,
    int ascent,
    int descent);
void BrowserSetGCClip(
    GC gc,
    int enabled,
    const XRectangle *rectPtr);
void BrowserSetGCClipRects(
    GC gc,
    int enabled,
    const XRectangle *rects,
    int count);
void BrowserSetGCDashes(
    GC gc,
    const char *dashList,
    int count);
void BrowserSetImageMasks(
    XImage *imagePtr);
void BrowserFillDefaultModifierMap(KeyCode *map);
int BrowserSetProperty(
    X11WasmResource *resourcePtr,
    Atom atom,
    Atom type,
    int format,
    int mode,
    _Xconst unsigned char *data,
    int nelements);
void BrowserSetRectangleBounds(
    XRectangle *rectPtr,
    int left,
    int top,
    int right,
    int bottom);
void BrowserSetWMPropertiesFromStrings(
    Display *display,
    Window window,
    const char *windowName,
    const char *iconName,
    char **argv,
    int argc,
    XSizeHints *normalHints,
    XWMHints *wmHints,
    XClassHint *classHints,
    XICCEncodingStyle style);
void BrowserSetWindowAlpha(
    Window window,
    double alpha);
void BrowserSetWindowClassData(
    Window window,
    const unsigned char *data,
    int length);
void BrowserSetWindowClassHint(
    Window window,
    const char *resName,
    const char *resClass);
void BrowserSetWindowClientMachine(
    Window window,
    const char *clientMachine,
    int clientMachineLength);
void BrowserSetWindowColormapWindows(
    Window window,
    const unsigned char *data,
    unsigned long windowCount);
void BrowserSetWindowCommand(
    Window window,
    char **argv,
    int argc);
void BrowserSetWindowCommandData(
    Window window,
    const unsigned char *data,
    int length);
void BrowserSetWindowIconName(
    Window window,
    const char *iconName);
void BrowserSetWindowIconPhoto(
    Window window,
    int imageCount,
    const char *sizes,
    int sizesLength,
    const unsigned char *rgba,
    int rgbaLength,
    int width,
    int height);
void BrowserSetWindowIconSizes(
    Window window,
    const XIconSize *sizeList,
    int count);
void BrowserSetWindowProtocols(
    Window window,
    const unsigned char *data,
    unsigned long atomCount);
void BrowserSetWindowSizeHints(
    Window window,
    XSizeHints *hints);
void BrowserSetWindowStandardColormaps(
    Window window,
    Atom property,
    const unsigned char *data,
    int count);
void BrowserSetWindowState(
    Window window,
    int topmost,
    int zoomed,
    int fullscreen);
void BrowserSetWindowTitle(
    Window window,
    const char *title,
    int updatesDocument);
void BrowserSetWindowTransientFor(
    Window window,
    Window transientFor);
void BrowserSetWindowWMHints(
    Window window,
    XWMHints *hints);
void BrowserSetWindowWmState(
    Window window,
    int state);
void BrowserSetWindowZoomHints(
    Window window,
    XSizeHints *hints);
KeySym BrowserShiftedAsciiKeySym(
    KeySym baseKeySym);
int BrowserSiblingPrecedes(
    X11WasmResource *resourcePtr,
    X11WasmResource *siblingPtr);
X11WasmResource *BrowserStackingResource(
    X11WasmResource *resourcePtr);
unsigned int BrowserStandardColormapXId(
    XID xid);
unsigned long BrowserStoreCompositionPayload(
    unsigned long clientId,
    const char *utf8,
    int utf8Length);
void BrowserStoreBitmapImage(
    X11WasmResource *resourcePtr,
    XImage *image,
    int srcX,
    int srcY,
    int destX,
    int destY,
    unsigned int width,
    unsigned int height);
void BrowserStorePixmapCopy(
    Display *display,
    Drawable source,
    X11WasmResource *sourcePtr,
    X11WasmResource *targetPtr,
    GC gc,
    int srcX,
    int srcY,
    unsigned int width,
    unsigned int height,
    int destX,
    int destY,
    int copyPlane,
    unsigned long plane,
    int transparentZero);
void BrowserStorePixmapCopyImage(
    X11WasmResource *targetPtr,
    GC gc,
    XImage *sourceImage,
    int destX,
    int destY,
    unsigned int width,
    unsigned int height,
    int copyPlane,
    unsigned long foreground,
    unsigned long background,
    unsigned long plane,
    int transparentZero);
void BrowserStorePixmapImage(
    X11WasmResource *resourcePtr,
    GC gc,
    XImage *image,
    int srcX,
    int srcY,
    int destX,
    int destY,
    unsigned int width,
    unsigned int height);
unsigned int BrowserStylePixmap(
    Pixmap pixmap);
void BrowserSubtractRectangle(
    const XRectangle *sourcePtr,
    const XRectangle *subtractPtr,
    XRectangle **rectsPtr,
    int *countPtr);
void BrowserSyncHostAccessControl(void);
void BrowserSyncInheritedChildStyles(
    X11WasmResource *resourcePtr);
void BrowserSyncInputContext(
    XIC inputContext);
void BrowserSyncCursorUsers(
    Cursor cursor);
void BrowserSyncKeyboardGrabState(void);
void BrowserSyncPointerGrabCursor(void);
void BrowserSyncPointerGrabState(void);
void BrowserSyncPointerState(void);
void BrowserSyncRequestState(
    Display *display);
void BrowserSyncClipboardProperty(
    Atom property,
    const X11WasmProperty *propertyPtr);
void BrowserSyncSelectionOwner(
    Atom selection,
    Window owner,
    Time time);
void BrowserSyncServerGrabState(void);
void WireServiceConnections(void);
void BrowserSyncSynchronizeState(
    Display *display);
void BrowserSyncTransientStacking(void);
void BrowserSyncWindowAttributes(
    X11WasmResource *resourcePtr);
void BrowserRefreshColormap(Colormap map);
void BrowserSyncWindowColormap(
    X11WasmResource *resourcePtr);
void BrowserSyncWindowEventMask(
    X11WasmResource *resourcePtr);
void BrowserSyncWindowStyle(
    X11WasmResource *resourcePtr);
int BrowserSynchronizedAfterFunction(
    Display *display);
Atom BrowserTargetsAtom(void);
int BrowserTestAtomListContains(
    const Atom *atoms,
    int count,
    Atom atom);
int BrowserTestExternalClipboardTarget(
    Atom target,
    Atom expectedType,
    const unsigned char *expectedBytes,
    unsigned long expectedByteCount,
    const char *expectedUtf8);
void BrowserTestIMDestroyCallback(
    XIM inputMethod,
    XPointer clientData,
    XPointer callData);
void BrowserTestIMInstantiateCallback(
    Display *display,
    XPointer clientData,
    XPointer callData);
int BrowserTestTextPropertyEquals(
    const XTextProperty *textProp,
    const char *value);
int BrowserTestXErrorHandler(
    Display *display,
    XErrorEvent *eventPtr);
int BrowserTestXIOErrorHandler(
    Display *display);
Atom BrowserTextAtom(void);
int BrowserTextByteCount(
    const char *text,
    int byteCount);
int BrowserTextListToTextProperty(
    Display *display,
    char **list,
    int count,
    XICCEncodingStyle style,
    XTextProperty *textPropReturn);
Atom BrowserTextPropertyEncodingForStyle(
    XICCEncodingStyle style,
    char **list,
    int count);
const char *BrowserTextPropertyEncodingName(
    Atom encoding);
Status BrowserTextPropertyToStringList(
    const XTextProperty *textProp,
    char ***listReturn,
    int *countReturn);
Status BrowserTextPropertyToUtf8StringList(
    const XTextProperty *textProp,
    char ***listReturn,
    int *countReturn);
Atom BrowserTimestampAtom(void);
X11WasmTrackedGC *BrowserTrackedGC(
    GC gc);
X11WasmTrackedGC *BrowserTrackedGCForGContext(
    GContext gcontext);
int BrowserTransientChainContains(
    X11WasmResource *resourcePtr,
    Window ancestor);
void BrowserTranslateWindowCoordinates(
    Window source,
    Window destination,
    int sourceX,
    int sourceY,
    int *destXPtr,
    int *destYPtr);
void BrowserUnionRectangle(
    XRectangle *destPtr,
    int *emptyPtr,
    const XRectangle *sourcePtr);
void BrowserUnlinkChild(
    X11WasmResource *resourcePtr);
int BrowserUnmapWindowResource(
    X11WasmResource *resourcePtr,
    Bool fromConfigure);
int BrowserUnregisterGC(
    GC gc);
KeySym BrowserUnshiftedAsciiKeySym(
    KeySym keySym);
void BrowserUpdatePointerState(
    Window window,
    int rootX,
    int rootY,
    unsigned int state);
int BrowserUtf8CharacterCount(
    const char *utf8,
    int length);
int BrowserUtf8CodepointLength(
    unsigned int codepoint);
unsigned int BrowserUtf8DecodeOne(
    const unsigned char **cursorPtr);
int BrowserUtf8FromCodepoint(
    unsigned int codepoint,
    char *buffer,
    int bufferLength);
char *BrowserUtf8FromLatin1String(
    const char *string,
    int count,
    int *lengthPtr);
char *BrowserUtf8FromLatin1OrUnicodeEscapes(
    const char *string,
    int count,
    int *lengthPtr);
char *BrowserUtf8FromWideString(
    const wchar_t *string);
char *BrowserUtf8FromWideStringCount(
    const wchar_t *string,
    int count,
    int *lengthPtr);
int BrowserWideCharCountFromUtf8(
    const char *utf8,
    int utf8Length);
int BrowserWideCharsFromUtf8(
    const char *utf8,
    int utf8Length,
    wchar_t *buffer,
    int wchars);
char *BrowserUtf8FromXChar2bString(
    const XChar2b *string,
    int count,
    int *lengthPtr);
int BrowserUtf8ListFitsLatin1(
    char **list,
    int count);
int BrowserUtf8SequenceLength(
    const char *text,
    int available);
Atom BrowserUtf8StringAtom(void);
int BrowserUtf8StringFitsLatin1(
    const char *string);
int BrowserValidateConfigureWindowValues(
    Display **displayPtr,
    X11WasmResource *resourcePtr,
    unsigned int valueMask,
    XWindowChanges *changes,
    unsigned char requestCode,
    int *badMatch);
int BrowserValidateCard16(
    Display **displayPtr,
    long value,
    int allowZero,
    unsigned char requestCode);
int BrowserValidateBool(
    Display **displayPtr,
    int value,
    unsigned char requestCode);
int BrowserValidateCoordMode(
    Display **displayPtr,
    int coordMode,
    unsigned char requestCode);
int BrowserValidateCountedList(
    Display **displayPtr,
    const void *items,
    int count,
    unsigned char requestCode);
int BrowserValidateGCArcMode(
    Display **displayPtr,
    int arcMode,
    unsigned char requestCode);
int BrowserValidateGCBool(
    Display **displayPtr,
    int value,
    unsigned char requestCode);
int BrowserValidateGCCapStyle(
    Display **displayPtr,
    int capStyle,
    unsigned char requestCode);
int BrowserValidateGCClipRectangles(
    Display **displayPtr,
    const XRectangle *rectangles,
    int count,
    int ordering,
    unsigned char requestCode);
int BrowserValidateGCDashList(
    Display **displayPtr,
    const char *dashList,
    int count,
    unsigned char requestCode);
int BrowserValidateGCFillRule(
    Display **displayPtr,
    int fillRule,
    unsigned char requestCode);
int BrowserValidateGCFillStyle(
    Display **displayPtr,
    int fillStyle,
    unsigned char requestCode);
int BrowserValidateGCFunction(
    Display **displayPtr,
    int function,
    unsigned char requestCode);
int BrowserValidateGCJoinStyle(
    Display **displayPtr,
    int joinStyle,
    unsigned char requestCode);
int BrowserValidateGCLineStyle(
    Display **displayPtr,
    int lineStyle,
    unsigned char requestCode);
int BrowserValidateGCPixmapDepth(
    Display **displayPtr,
    Pixmap pixmap,
    unsigned int expectedDepth,
    int screen,
    unsigned char requestCode,
    int allowNone);
int BrowserValidateGCSubwindowMode(
    Display **displayPtr,
    int subwindowMode,
    unsigned char requestCode);
int BrowserValidateGCValueEnums(
    Display **displayPtr,
    unsigned long mask,
    XGCValues *values,
    unsigned char requestCode);
int BrowserValidateGCValueReferences(
    Display **displayPtr,
    unsigned long mask,
    XGCValues *values,
    unsigned int gcDepth,
    int screen,
    unsigned char requestCode);
int BrowserValidateHostAddress(
    Display **displayPtr,
    XHostAddress *hostPtr,
    unsigned char requestCode);
int BrowserValidateInputOnlyChangeWindowAttributes(
    Display **displayPtr,
    X11WasmResource *resourcePtr,
    unsigned long valueMask,
    unsigned char requestCode);
int BrowserValidateInputOnlyCreateWindow(
    Display **displayPtr,
    Window parent,
    int depth,
    Visual *visual,
    unsigned int borderWidth,
    unsigned long valueMask,
    unsigned char requestCode);
int BrowserCheckParentPixmapDepth(Display **display, X11WasmResource *parent, unsigned depth,
        unsigned long mask, const XSetWindowAttributes *attributes, unsigned char request);
int BrowserValidatePolygonShape(
    Display **displayPtr,
    int shape,
    unsigned char requestCode);
int BrowserValidateScreenSaverAllowExposures(
    Display **displayPtr,
    int value,
    unsigned char requestCode);
int BrowserValidateScreenSaverPreferBlanking(
    Display **displayPtr,
    int value,
    unsigned char requestCode);
int BrowserResolveWindowColormap(
    Display **displayPtr,
    X11WasmResource *parentPtr,
    Visual *visual,
    Colormap requested,
    Colormap *resolved,
    unsigned char requestCode);
int BrowserValidateWindowAttributeValues(
    Display **displayPtr,
    unsigned int windowDepth,
    int screen,
    unsigned long mask,
    XSetWindowAttributes *atts,
    unsigned char requestCode);
int BrowserValidateWindowEventMask(
    Display **displayPtr,
    long eventMask,
    unsigned long validMask,
    unsigned char requestCode);
int BrowserValidateWindowPixmapAttribute(
    Display **displayPtr,
    unsigned int windowDepth,
    int screen,
    Pixmap pixmap,
    unsigned char requestCode,
    int isBackground);
int BrowserValueOrError(
    Display **displayPtr,
    long value,
    int valid,
    unsigned char requestCode);
int BrowserVisualInfoMatches(
    const XVisualInfo *infoPtr,
    long mask,
    const XVisualInfo *templatePtr);
wchar_t *BrowserWideStringFromUtf8(
    const char *utf8);
int BrowserWinGravityHorizontalOffset(
    int gravity,
    int deltaWidth);
int BrowserWinGravityVerticalOffset(
    int gravity,
    int deltaHeight);
int BrowserWindowCanReceiveEvents(
    Window window);
int BrowserWindowClassOrError(
    Display **displayPtr,
    unsigned int clazz,
    unsigned int parentClass,
    unsigned char requestCode,
    unsigned int *classPtr);
void BrowserWindowCoordinatesFromRoot(
    Window window,
    int rootX,
    int rootY,
    int *xPtr,
    int *yPtr);
int BrowserWindowHasStateAtom(
    X11WasmProperty *propertyPtr,
    Atom stateAtom);
X11WasmResource *BrowserWindowAncestorResource(
    X11WasmResource *resourcePtr,
    int levels);
X11WasmResource *BrowserWindowCommonAncestorResource(
    X11WasmResource *sourcePtr,
    X11WasmResource *destPtr,
    int *upLevelsPtr,
    int *downLevelsPtr);
int BrowserWindowInTree(
    Window window,
    Window ancestor);
int BrowserWindowInheritsStyle(
    X11WasmResource *resourcePtr);
int BrowserWindowIsRootToplevel(
    Window window);
void BrowserForgetWindowMetadataSource(
    Window window);
Window BrowserWindowMetadataTarget(
    Window window);
Window BrowserWindowStateSource(
    Window window);
X11WasmResource *BrowserManagerWindowResource(Window window,
    Window *metadataReturn);
Window BrowserWindowProtocolTarget(X11WasmResource *resourcePtr,
    Atom protocolAtom);
Atom BrowserWindowOpacityAtom(void);
X11WasmResource *BrowserWindowParentResource(
    X11WasmResource *resourcePtr);
X11WasmResource *BrowserWindowResource(
    Window window);
X11WasmResource *BrowserWindowResourceOrError(
    Display **displayPtr,
    Window window,
    unsigned char requestCode);
void BrowserWindowRootOffset(
    Window window,
    int *xPtr,
    int *yPtr);
int BrowserWindowSupportsProtocol(
    X11WasmResource *resourcePtr,
    Atom protocolAtom);
int BrowserWindowTreeDepth(
    X11WasmResource *resourcePtr);
Window BrowserWindowTransientFor(
    X11WasmResource *resourcePtr);
Atom BrowserWmColormapWindowsAtom(void);
Atom BrowserWmProtocolsAtom(void);
int BrowserXCursorGlyphBit(
    const unsigned char *data,
    unsigned int offset,
    unsigned int x,
    unsigned int y);
unsigned int BrowserXCursorGlyphHotspot(
    const unsigned char *data,
    unsigned int offset);

Region BrowserEffectiveShape(X11WasmResource *window, int kind);
void BrowserForgetShapeSelection(X11WasmResource *window, BrowserClient *client);
void BrowserFreeWindowShapes(X11WasmResource *window);

#endif /* X11WASM_LIBX11_XLIBINT_H */
