/* Core input devices, grabs, keyboard mappings and input methods. */

#ifndef X11WASM_LIBX11_BROWSER_INPUT_H
#define X11WASM_LIBX11_BROWSER_INPUT_H

#include <X11Wasm/Browser.h>
#include <stdarg.h>

#define X11_WASM_UNICODE_KEYSYM_BASE 0x01000000U
#define X11_WASM_COMPOSITION_START 1
#define X11_WASM_COMPOSITION_UPDATE 2
#define X11_WASM_COMPOSITION_END 3
#define X11_WASM_IME_CONTROL_STATE	((unsigned int)0x80000000U)
#define X11_WASM_MIN_KEYCODE 8
#define X11_WASM_MAX_KEYCODE 255
#define X11_WASM_SYNTHETIC_KEYCODE_START 128
#define X11_WASM_KEYSYMS_PER_KEYCODE 2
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

typedef struct X11WasmCompositionPayload {
    unsigned long clientId;
    unsigned long id;
    char *utf8;
    int utf8Length;
    struct X11WasmCompositionPayload *nextPtr;
} X11WasmCompositionPayload;

typedef struct X11WasmKeySymName {
    const char *name;
    KeySym keySym;
} X11WasmKeySymName;

typedef struct X11WasmKeyBinding {
    KeySym keySym;
    unsigned int state;
    unsigned char *string;
    int length;
    struct X11WasmKeyBinding *nextPtr;
} X11WasmKeyBinding;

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

extern X11WasmKeyBinding *x11wasm_keyBindingList;
extern X11WasmIMInstantiateCallback *x11wasm_imInstantiateCallbackList;
extern XIC x11wasm_focusedInputContext;
extern char *x11wasm_localeModifiers;
extern X11WasmCompositionPayload *x11wasm_compositionPayloadList;
extern unsigned long x11wasm_nextCompositionPayloadId;
extern const X11WasmKeySymName x11wasm_browserKeySymNames[];
extern const size_t x11wasm_browserKeySymNameCount;

/* Keycodes, keysyms and modifiers. */
int BrowserKeycodeIsDown(KeyCode, const char down[32]);
unsigned int BrowserAsciiKeycodeFromKeySym(
    KeySym keySym);
KeySym BrowserBaseAsciiKeySymForKeycode(
    unsigned int keycode);
void BrowserClearKeycodeRange(
    unsigned int firstKeycode,
    unsigned int count);
void BrowserInitKeyboardMap(
    X11WasmDisplayState *state);
void BrowserInitModifierMap(
    X11WasmDisplayState *state);
int BrowserIsAlgorithmicUnicodeCodepoint(
    unsigned int codepoint);
int BrowserIsUnicodeKeySym(
    KeySym keySym);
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
unsigned int BrowserNextSyntheticKeycode(void);
unsigned int BrowserNormalizeKeycode(
    unsigned int keycode,
    KeySym keySym);
int BrowserParseKeySymHex(
    const char *string,
    size_t minDigits,
    size_t maxDigits,
    unsigned long *valuePtr);
void BrowserRememberKeycode(
    unsigned int keycode,
    KeySym keySym);
int BrowserSetKeycodeMapping(
    unsigned int keycode,
    const KeySym *keysyms,
    int keysymsPerKeycode);
void BrowserFillDefaultModifierMap(KeyCode *map);
KeySym BrowserShiftedAsciiKeySym(
    KeySym baseKeySym);
KeySym BrowserUnshiftedAsciiKeySym(
    KeySym keySym);
void BrowserApplyTestModifier(KeyCode);
int BrowserIsSyntheticKeyEvent(
    XKeyPressedEvent *event);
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
Window BrowserResolveKeyEventWindow(
    Window window);

/* Input contexts and text composition. */
char *BrowserApplyICAttributes(
    X11WasmICAttributeSet *attributesPtr,
    XVaNestedList list,
    char *name);
void BrowserClearCompositionPayloads(unsigned long clientId);
void BrowserClearInputContext(
    void);
void BrowserClearICPreeditText(
    XIC inputContext);
const char *BrowserCompositionEventName(
    int phase);
void BrowserForgetCompositionPayload(
    unsigned long payloadId);
void BrowserForgetIMInstantiateCallbacks(
    Display *display);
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
Window BrowserInputContextWindow(
    XIC inputContext);
int BrowserLocaleModifiersDisableIM(void);
Status BrowserLookupStatus(
    int length,
    KeySym keySym);
int BrowserLookupUtf8String(
    XKeyPressedEvent *event,
    char *buffer,
    int bytes,
    KeySym *keySymReturn,
    Status *statusReturn);
X11WasmNestedList *BrowserNestedListFromXVa(
    XVaNestedList list);
void BrowserNotifyIMInstantiateCallbacks(void);
char *BrowserReadICAttributes(
    X11WasmICAttributeSet *attributesPtr,
    XVaNestedList list,
    char *name);
void BrowserDiscardICCompositionEvents(
    XIC inputContext);
unsigned long BrowserStoreCompositionPayload(
    unsigned long clientId,
    const char *utf8,
    int utf8Length);
int BrowserEventMatchesFocusedIC(
    XEvent *eventPtr,
    Window window);
int BrowserFilterEventForIM(
    XEvent *eventPtr,
    Window window);

/* Pointer, focus and device grabs. */
int BrowserEffectiveBellPercent(int basePercent, int percent);
Window BrowserPointerRoot(void);
Bool BrowserPointerCoordinates(Window window, int rootX, int rootY, int *x, int *y);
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
int BrowserPhysicalPointerPosition(int *x, int *y);
void BrowserQueuePointerWarp(Window root, int x, int y);
int BrowserQueueCorePointerInput(int, unsigned, unsigned, unsigned, int, int, unsigned);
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
void BrowserDeactivatePointerGrab(void);
void BrowserClampPointerToGrabConfine(
    int *rootXPtr,
    int *rootYPtr);
void BrowserSetPointerGrabCursor(
    Cursor cursor);
void BrowserActivateAutomaticPointerGrab(Window window, Time time);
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
Window BrowserGetFocusWindow(void);
Window BrowserGetGrabWindow(void);
int BrowserGrabModeIsValid(
    int mode);
int BrowserPointerGrabAllowsEvent(
    const XEvent *eventPtr);
int BrowserPointerGrabEventMaskIsValid(
    unsigned int eventMask);
unsigned int BrowserPointerButtonMask(
    unsigned int button);
int BrowserFocusEndpointDetail(
    int type,
    Window oldTarget,
    Window nextTarget);
void BrowserRecordFocusChangeTime(
    Time time);
void BrowserReleaseInputForUnviewableWindow(
    X11WasmResource *resourcePtr);
void BrowserReleasePassiveKeyboardGrabIfIdle(void);
void BrowserReleasePassivePointerGrabIfIdle(
    unsigned int state);
void BrowserRecordPointerMotion(
    int rootX,
    int rootY,
    Time time);
Window BrowserResolvePointerEventWindow(
    Window window,
    int *xPtr,
    int *yPtr);
void BrowserRevertInputFocusForUnviewableWindow(
    X11WasmResource *resourcePtr);
void BrowserUpdatePointerState(
    Window window,
    int rootX,
    int rootY,
    unsigned int state);

#endif /* X11WASM_LIBX11_BROWSER_INPUT_H */
