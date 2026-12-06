/* Client connections, server state, request processing and access control. */

#ifndef X11WASM_LIBX11_BROWSER_SERVER_H
#define X11WASM_LIBX11_BROWSER_SERVER_H

#include <X11Wasm/Browser.h>

#define X11_WASM_DEFAULT_SCREEN_WIDTH 1024
#define X11_WASM_DEFAULT_SCREEN_HEIGHT 768
#define X11_WASM_DEFAULT_SCREEN_SAVER_TIMEOUT 600
#define X11_WASM_DEFAULT_SCREEN_SAVER_INTERVAL 600
#define X11_WASM_ROOT_WINDOW 4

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
    struct BrowserPixmapBuffer *pixmapBuffer;
    struct BrowserPixmapBuffer *submittedPixmaps;
    int closeMode;
    int closing;
    Bool closePending;
    Bool waitingForServer;
    struct BrowserDeferredProperty *firstProperty, *lastProperty;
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

typedef struct X11WasmExtensionInfo {
    const char *name;
    int majorOpcode;
    int firstEvent;
    int firstError;
    Bool wire;
} X11WasmExtensionInfo;

extern BrowserClient x11wasm_primaryClient;
extern X11WasmDisplayState x11wasm_browserDisplay;
extern int x11wasm_browserDisplayInitialized;
extern XErrorHandler x11wasm_errorHandler;
extern XIOErrorHandler x11wasm_ioErrorHandler;
extern const X11WasmExtensionInfo x11wasm_browserExtensions[];
extern const size_t x11wasm_browserExtensionCount;

/* Displays, clients and resource lifetime. */
BrowserClient *BrowserClientForDisplay(Display *display);
X11WasmResource *BrowserFindServerResource(XID id);
Bool BrowserFlushPixmapById(Pixmap id);
void BrowserFlushPixmapRequests(Display *display);
Bool BrowserDiscardPixmapRequests(Display *display);
X11WasmResource *BrowserCreateResourceWithId(Display *display, X11WasmResourceType type, XID id);
BrowserClient *BrowserClientForId(unsigned long id);
Display *BrowserOpenAdditionalConnection(void);
Display *BrowserOpenConnection(const char *name);
void BrowserSaveWindow(BrowserClient *client, Window window, int insert);
int BrowserIsLastConnection(BrowserClient *client);
void BrowserCloseConnection(BrowserClient *client);
int BrowserCloseClientDisplay(BrowserClient *client);
int BrowserServerGrabBlocks(Display *display);
Bool BrowserWaitForServer(Display *display);
void BrowserProcessDeferredProperty(BrowserClient *client);
void BrowserDiscardDeferredProperties(BrowserClient *client);
void BrowserResizeClientScreens(int screen);
int BrowserDisplayScreenNumber(const char *name);
void BrowserForgetContexts(Display *display);
void BrowserFreeReferencedResource(X11WasmResource *resource);
void BrowserDeleteRetainedResources(Bool temporaryOnly);
void BrowserRestoreRetainedSaveSets(unsigned long owner, Bool temporaryOnly);
void BrowserForgetSavedWindow(Window window);
char *BrowserDisplayName(
    const char *displayName);
void BrowserInitDisplay(void);
void WireServiceConnections(void);
int BrowserValidateScreenSaverAllowExposures(
    Display **displayPtr,
    int value,
    unsigned char requestCode);
int BrowserValidateScreenSaverPreferBlanking(
    Display **displayPtr,
    int value,
    unsigned char requestCode);

/* Screens and extensions. */
int BrowserResizeScreen(int screen, unsigned int width, unsigned int height, int queueEvents);
const X11WasmExtensionInfo *BrowserFindExtension(
    const char *name);
int BrowserResizeRoot(
    unsigned int width,
    unsigned int height,
    int queueEvents);
int BrowserScreenMillimeters(
    int pixels);
int BrowserScreenOrError(
    Display *display,
    int screen,
    int requestCode);

/* Host access control. */
void BrowserClearHostAccessList(void);
int BrowserFindHostAddress(
    const XHostAddress *hostPtr);
void BrowserForgetHostAddress(
    const XHostAddress *hostPtr);
int BrowserHostAddressMatches(
    const X11WasmHostEntry *entryPtr,
    const XHostAddress *hostPtr);
int BrowserHostFamilyIsValid(
    int family);
void BrowserRememberHostAddress(
    const XHostAddress *hostPtr);
void BrowserResetHostAccessControl(void);
int BrowserValidateHostAddress(
    Display **displayPtr,
    XHostAddress *hostPtr,
    unsigned char requestCode);

/* Request completion and error reporting. */
int BrowserCompleteRequest(
    Display *display,
    int flush);
int BrowserDefaultErrorHandler(
    Display *display,
    XErrorEvent *eventPtr);
int BrowserDefaultIOErrorHandler(
    Display *display);
void BrowserApplyCloseDownMode(unsigned long clientId, int mode);
int BrowserErrorCodeForName(
    const char *name,
    int *codePtr);
const char *BrowserErrorText(
    int code);
int BrowserInvokeAfterFunction(
    Display *display);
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
int BrowserSynchronizedAfterFunction(
    Display *display);

#endif /* X11WASM_LIBX11_BROWSER_SERVER_H */
