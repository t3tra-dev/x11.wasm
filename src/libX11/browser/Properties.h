/* Atoms, selections, property conversion and window manager conventions. */

#ifndef X11WASM_LIBX11_BROWSER_PROPERTIES_H
#define X11WASM_LIBX11_BROWSER_PROPERTIES_H

#include "Server.h"

/* Queue requests blocked by a server grab; replay the server-side operation on release. */
Bool BrowserDeferChangeProperty(Display *, Window, Atom, Atom, int, int, const unsigned char *, int);
Bool BrowserDeferDeleteProperty(Display *, Window, Atom);
Bool BrowserDeferRotateProperties(Display *, Window, Atom *, int, int);
int BrowserChangeProperty(Display *, Window, Atom, Atom, int, int, const unsigned char *, int);
int BrowserDeleteWindowProperty(Display *, Window, Atom);
int BrowserRotateWindowProperties(Display *, Window, Atom *, int, int);

typedef struct X11WasmAtomName {
    size_t length;
    Atom atom;
    char *name;
    struct X11WasmAtomName *nextPtr;
} X11WasmAtomName;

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

extern X11WasmAtomName *x11wasm_atomList;
extern X11WasmSelectionOwner *x11wasm_selectionOwnerList;
extern char *x11wasm_externalClipboardText;
extern int x11wasm_externalClipboardAvailable;
extern Time x11wasm_externalClipboardTime;
extern Atom x11wasm_nextAtom;

/* Atoms and stored properties. */
void BrowserApplyNetWmStateAtom(
    Window window,
    X11WasmResource *resourcePtr,
    Atom netWmStateAtom,
    long action,
    Atom stateAtom);
int BrowserAtomIsValid(
    Atom atom);
Atom BrowserAtomPairAtom(void);
Atom BrowserClipboardSelectionAtom(void);
Atom BrowserCompoundTextAtom(void);
Atom BrowserLengthAtom(void);
Atom BrowserMultipleAtom(void);
X11WasmProperty *BrowserCreateProperty(
    X11WasmResource *resourcePtr,
    Atom atom);
int BrowserDeleteProperty(
    X11WasmResource *resourcePtr,
    Atom atom);
X11WasmProperty *BrowserFindProperty(
    X11WasmResource *resourcePtr,
    Atom atom);
void BrowserFreeProperty(
    X11WasmProperty *propertyPtr);
void BrowserResetAtomsAndProperties(void);
void BrowserFreePropertyList(
    X11WasmResource *resourcePtr);
Atom BrowserNetWmIconAtom(void);
Atom BrowserNetWmStateAtom(void);
void BrowserNotifyProperty(
    X11WasmResource *resourcePtr,
    Atom atom,
    int state);
int BrowserOptionalPropertyAtomOrError(
    Display **displayPtr,
    Atom atom,
    unsigned char requestCode);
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
int BrowserPropertyValueOrError(
    Display **displayPtr,
    XID resourceId,
    unsigned char requestCode);
int BrowserSetProperty(
    X11WasmResource *resourcePtr,
    Atom atom,
    Atom type,
    int format,
    int mode,
    _Xconst unsigned char *data,
    int nelements);
Atom BrowserTargetsAtom(void);
Atom BrowserTextAtom(void);
Atom BrowserTimestampAtom(void);
Atom BrowserUtf8StringAtom(void);
int BrowserWindowHasStateAtom(
    X11WasmProperty *propertyPtr,
    Atom stateAtom);
Atom BrowserWindowOpacityAtom(void);
Atom BrowserWmColormapWindowsAtom(void);
Atom BrowserWmProtocolsAtom(void);

/* Selections and clipboard transfers. */
void BrowserForgetClientSelections(BrowserClient *client);
void BrowserClearExternalClipboardText(void);
int BrowserConvertExternalClipboardSelection(
    BrowserClient *client,
    Window requestor,
    Atom selection,
    Atom target,
    Atom property,
    Time time);
X11WasmSelectionOwner *BrowserCreateSelectionOwner(
    Atom selection);
void BrowserDeleteSelectionOwner(
    Atom selection);
void BrowserDeleteSelectionOwnersForWindow(
    Window window);
int BrowserExternalClipboardTextProperty(
    Atom target,
    XTextProperty *textPropPtr);
void BrowserFailQueuedSelectionRequestsForOwner(
    Window owner, Atom selection);
X11WasmSelectionOwner *BrowserFindSelectionOwner(
    Atom selection);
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
Time BrowserSelectionEventTime(
    Time time);
Window BrowserSelectionOwnerWindow(
    Atom selection);
int BrowserSelectionTargetIsText(
    Atom target);
void BrowserSetExternalClipboardText(
    const char *utf8,
    int utf8Length);

/* Text property conversion. */
int BrowserConvertUtf8ListToEncoding(
    char **list,
    int count,
    Atom encoding,
    char ***convertedListPtr);
Status BrowserFetchTextPropertyString(
    Display *display,
    Window window,
    Atom property,
    char **stringReturn);
char *BrowserCopyStringProperty(X11WasmResource *resource, Atom atom);
void BrowserFreeTemporaryStringList(
    char **list,
    int count);
int BrowserRawTextListToTextProperty(
    char **list,
    int count,
    Atom encoding,
    XTextProperty *textPropReturn);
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
int BrowserUtf8ListFitsLatin1(
    char **list,
    int count);
int BrowserUtf8StringFitsLatin1(
    const char *string);

/* Window manager properties and protocols. */
void BrowserApplyNetWmStateClientMessage(
    XClientMessageEvent *eventPtr);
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
int BrowserDecodeSizeHintsProperty(
    const unsigned char *data,
    unsigned long nitems,
    XSizeHints *hintsReturn,
    long *suppliedReturn);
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
int BrowserInitialWmStateForMap(
    Display *display,
    Window window);
int BrowserPropertyIsTextEncoding(
    Atom type);
int BrowserResourceSupportsProtocol(
    X11WasmResource *resourcePtr,
    Atom protocolAtom);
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
unsigned int BrowserStandardColormapXId(
    XID xid);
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
int BrowserWindowSupportsProtocol(
    X11WasmResource *resourcePtr,
    Atom protocolAtom);

#endif /* X11WASM_LIBX11_BROWSER_PROPERTIES_H */
