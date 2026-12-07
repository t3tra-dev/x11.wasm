#include "extensions/XiInt.h"
#include "callbacks.h"
#include <X11/extensions/XTest.h>
#include <poll.h>

static void WatchAuxiliaryFd(Display *display, XPointer data, int fd, Bool opening,
        XPointer *watchData)
{
    (void)display;
    if (opening) {
        *(int *)data += fd;
        *watchData = data;
    } else if (*watchData == data) {
        *(int *)data -= fd;
    }
}

static void ReadAuxiliaryFd(Display *display, int fd, XPointer data)
{
    (void)display;
    *(int *)data += fd;
}

EMSCRIPTEN_KEEPALIVE int X11WasmTestDisplayDescriptors(void)
{
    Display *first = XOpenDisplay(NULL), *second = XOpenDisplay(NULL);
    if (!first || !second) return __LINE__;
    struct pollfd fds[2] = {{X11WasmPollableConnectionNumber(first), POLLIN, 0},
            {X11WasmPollableConnectionNumber(second), POLLIN, 0}};
    if (fds[0].fd < 0 || fds[1].fd < 0 || fds[0].fd == fds[1].fd) return __LINE__;
    XSync(first, True);
    XSync(second, True);
    XEvent event = {.type = ClientMessage};
    XPutBackEvent(second, &event);
    if (poll(fds, 2, 0) != 1 || fds[0].revents != 0 || !(fds[1].revents & POLLIN)) return __LINE__;
    XNextEvent(second, &event);
    if (poll(fds, 2, 0) != 0) return __LINE__;

    int firstWatch = 0, secondWatch = 0, reads = 0;
    if (!XAddConnectionWatch(first, WatchAuxiliaryFd, (XPointer)&firstWatch) ||
            !_XRegisterInternalConnection(first, 7, ReadAuxiliaryFd, (XPointer)&reads) ||
            !XAddConnectionWatch(first, WatchAuxiliaryFd, (XPointer)&secondWatch) ||
            !_XRegisterInternalConnection(first, 9, ReadAuxiliaryFd, (XPointer)&reads)) return __LINE__;
    if (firstWatch != 16 || secondWatch != 16) return __LINE__;
    int count = -1, *aux = NULL;
    if (!XInternalConnectionNumbers(first, &aux, &count) || count != 2 ||
            aux[0] != 7 || aux[1] != 9) return __LINE__;
    XFree(aux);
    XProcessInternalConnection(second, 7);
    XProcessInternalConnection(first, 9);
    if (reads != 9) return __LINE__;
    XRemoveConnectionWatch(first, WatchAuxiliaryFd, (XPointer)&firstWatch);
    _XUnregisterInternalConnection(first, 7);
    if (firstWatch != 16 || secondWatch != 9) return __LINE__;
    XCloseDisplay(first);
    if (firstWatch != 16 || secondWatch != 0 || poll(fds, 2, 0) != 1 ||
            !(fds[0].revents & POLLNVAL)) return __LINE__;
    XCloseDisplay(second);
    return 0;
}

static int browserTestAfterFunctionCount;

static int
BrowserTestAfterFunction(
    Display *display)
{
    if (display == &x11wasm_browserDisplay.display) {
	browserTestAfterFunctionCount++;
    }
    return Success;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestXlibApis(void)
{
    char buffer[64];
    int majorOpcode = -1;
    int firstEvent = -1;
    int firstError = -1;
    int extensionCount = -1;
    char **extensionList = NULL;
    int hostCount = -1;
    int screenSaverTimeout = -1;
    int screenSaverInterval = -1;
    int screenSaverPreferBlanking = -1;
    int screenSaverAllowExposures = -1;
    int screenSaverMajor = -1;
    int screenSaverMinor = -1;
    XScreenSaverInfo *screenSaverInfo = NULL;
    int screen;
    Screen *displayScreen = NULL;
    Screen *defaultDisplayScreen = NULL;
    unsigned int bestWidth = 0;
    unsigned int bestHeight = 0;
    XErrorHandler oldErrorHandler;
    unsigned long accessorSerial = 0;
    int result = 0;
    int queryBestBadDrawableOk = 0;
    int queryBestBadShapeOk = 0;
    int queryBestInputOnlyTileOk = 0;
    int queryBestInputOnlyStippleOk = 0;
    int queryBestBadWidthOk = 0;
    int queryBestBadHeightOk = 0;
    Bool hostAccessEnabled = False;
    XHostAddress hostAddresses[2];
    XHostAddress *hostList = NULL;
    XSetWindowAttributes attributes;
    Colormap firstColormap = None;
    Colormap secondColormap = None;
    Window window = None;
    Window notifyWindow = None;
    Window destroyedWindow = None;
    Window selectionInitialOwner = None;
    Window selectionAfterStaleTime = None;
    Window selectionAfterFutureTime = None;
    Window selectionAfterCurrentTime = None;
    Window focusInitialWindow = None;
    Window focusAfterStaleTime = None;
    Window focusAfterFutureTime = None;
    Window focusAfterCurrentTime = None;
    Window focusAfterNoneWindow = None;
    Window focusAfterPointerRootWindow = None;
    Window effectivePointerRootFocus = None;
    Window destroyParentWindow = None;
    Window destroyChildWindow = None;
    Window destroyGrandchildWindow = None;
    Window destroyedParentWindow = None;
    Window destroyedChildWindow = None;
    Window destroyedGrandchildWindow = None;
    Window simpleWindow = None;
    Window inputOnlyWindow = None;
    Window cursorWindow = None;
    Window invalidInputOnlyWindow = None;
    Window gravityParentWindow = None;
    Window gravitySouthEastWindow = None;
    Window gravityCenterWindow = None;
    Window gravityUnmapWindow = None;
    Window mapSubParentWindow = None;
    Window mapSubBottomWindow = None;
    Window mapSubMiddleWindow = None;
    Window mapSubTopWindow = None;
    Window reparentOldParentWindow = None;
    Window reparentNewParentWindow = None;
    Window reparentChildWindow = None;
    Window reparentRootReturn = None;
    Window reparentParentReturn = None;
    Window *reparentChildrenReturn = NULL;
    Window expectedSubwindowOrder[3];
    unsigned int reparentChildCount = 0;
    Pixmap pixmap = None;
    Pixmap copyExposurePixmap = None;
    Pixmap widePixmap = None;
    Pixmap textPixmap = None;
    XIM inputMethod = NULL;
    XIC inputContext = NULL;
    XVaNestedList preeditAttributes = NULL;
    XVaNestedList statusAttributes = NULL;
    XIMCallback destroyCallback;
    XIMCallback destroyCallbackReturn;
    X11WasmResource *pixmapPtr = NULL;
    X11WasmResource *simpleResourcePtr = NULL;
    XTextProperty listProp;
    XTextProperty titleProp;
    XTextProperty iconProp;
    XTextProperty machineProp;
    XTextProperty customProp;
    XTextProperty mbProp;
    XTextProperty utf8Prop;
    XTextProperty stdProp;
    XTextProperty wideProp;
    XTextProperty readProp;
    char *listValues[2];
    char *emptyListValues[3];
    char *titleValues[1];
    char *iconValues[1];
    char *machineValues[1];
    char *customValues[1];
    char *mbValues[1];
    char *utf8Values[1];
    char *stdValues[1];
    wchar_t wideValue[7];
    wchar_t astralWideValue[2];
    wchar_t *wideValues[1];
    wchar_t fontWideText[3] = {'O', 'K', 0};
    wchar_t fontDrawWideText[2] = {'W', 0};
    wchar_t fontDrawWideSpace[2] = {' ', 0};
    wchar_t **wideList = NULL;
    int wideCount = -1;
    char **stringList = NULL;
    int stringCount = -1;
    char **listedFontNames = NULL;
    int listedFontCount = -1;
    char **listedFontInfoNames = NULL;
    XFontStruct *listedFontInfo = NULL;
    int listedFontInfoCount = -1;
    char **fontPathList = NULL;
    int fontPathCount = -1;
    char *customFontPath[2] = {
	(char *)"/browser/fonts",
	(char *)"/tmp"
    };
    XFontSet fontSet = NULL;
    char **missingCharsets = NULL;
    int missingCharsetCount = -1;
    char *defaultString = NULL;
    XFontSetExtents *fontSetExtents = NULL;
    XFontStruct **fontStructList = NULL;
    char **fontNameList = NULL;
    int fontSetFontCount = 0;
    int fontUtf8Width = 0;
    int fontWideWidth = 0;
    int fontLongWidth = 0;
    int fontCharCount = 0;
    unsigned short fontLongClampedWidth = 0;
    XRectangle fontInkExtent;
    XRectangle fontLogicalExtent;
    XRectangle fontOverallInkExtent;
    XRectangle fontOverallLogicalExtent;
    XRectangle fontPerCharInk[4];
    XRectangle fontPerCharLogical[4];
    XRectangle *fontLongPerCharLogical = NULL;
    Atom customTextAtom = None;
    Atom timestampSelection = None;
    XClassHint classHint;
    XClassHint classHintReturn;
    XSizeHints normalHints;
    XSizeHints normalHintsReturn;
    XSizeHints customHints;
    XSizeHints customHintsReturn;
    unsigned int oldSizeHints[15];
    unsigned int malformedPropertyData[4];
    XWMHints wmHints;
    XWMHints *wmHintsReturn = NULL;
    XWindowAttributes inputOnlyAttributesReturn;
    XWindowAttributes gravityAttributesReturn;
    XWindowAttributes subwindowAttributesReturn;
    XWindowAttributes simpleAttributesReturn;
    XWindowAttributes reparentAttributesReturn;
    Window colormapWindowList[2];
    Window *colormapWindowsReturn = NULL;
    int colormapWindowCount = -1;
    Window transientForReturn = None;
    Atom transientForActualType = None;
    int transientForActualFormat = 0;
    unsigned long transientForItemCount = 0;
    unsigned long transientForBytesAfter = 0;
    unsigned char *transientForData = NULL;
    Atom protocolAtoms[2];
    Atom *protocolAtomsReturn = NULL;
    int protocolAtomCount = -1;
    long suppliedHints = 0;
    long oldSizeHintsSupplied = USPosition | USSize | PAllHints;
    long allSizeHintsSupplied = oldSizeHintsSupplied | PBaseSize
	    | PWinGravity;
    long oldSizeHintsFlags = 0;
    Atom customHintsAtom = None;
    XIconSize iconSizes[2];
    XIconSize *iconSizesReturn = NULL;
    XIconSize *allocatedIconSize = NULL;
    XStandardColormap *allocatedStandardColormap = NULL;
    XStandardColormap standardColormaps[2];
    XStandardColormap standardColormapReturn;
    XStandardColormap *standardColormapsReturn = NULL;
    int iconSizeCount = -1;
    int standardColormapCount = -1;
    XPixmapFormatValues *pixmapFormats = NULL;
    int pixmapFormatCount = -1;
    int *depthList = NULL;
    int depthCount = -1;
    int focusInitialRevert = 0;
    int focusAfterStaleRevert = 0;
    int focusAfterFutureRevert = 0;
    int focusAfterCurrentRevert = 0;
    int focusAfterNoneRevert = 0;
    int focusAfterPointerRootRevert = 0;
    int focusPointerRootX = 0;
    int focusPointerRootY = 0;
    KeyCode passiveGrabKeycode = 0;
    int inheritedBackgroundHasPixel = 0;
    int inheritedBorderHasPixel = 0;
    unsigned long inheritedBackgroundPixel = 0;
    unsigned long inheritedBorderPixel = 0;
    Pixmap inheritedBackgroundPixmap = None;
    Pixmap inheritedBorderPixmap = None;
    XVisualInfo visualTemplate;
    XVisualInfo *visualInfoList = NULL;
    int visualInfoCount = -1;
    XVisualInfo matchedVisualInfo;
    Atom *propertyAtoms = NULL;
    int propertyAtomCount = -1;
    Atom rotatePropertyAtoms[3];
    Atom rotateActualType = None;
    int rotateActualFormat = 0;
    unsigned long rotateNitems = 0;
    unsigned long rotateBytesAfter = 0;
    unsigned char *rotatePropertyData = NULL;
    char *fetchedCutBuffer = NULL;
    int cutBufferLength = -1;
    int cutBufferIndex;
    char cutBufferValues[8] = {'0', '1', '2', '3', '4', '5', '6', '7'};
    Atom standardColormapAtom = None;
    X11WasmProperty *netWmStateProperty = NULL;
    X11WasmResource *stateWindowPtr = NULL;
    Atom netWmStateAtom = None;
    Atom maxVertAtom = None;
    Atom maxHorzAtom = None;
    char *batchAtomNames[3];
    Atom batchAtoms[3];
    char *batchAtomNameReturns[3];
    Atom missingBatchAtom = None;
    int atomNameIndex;
    int netWmStateAddResult = False;
    int netWmStateRemoveResult = False;
    char *fetchedName = NULL;
    char *fetchedIconName = NULL;
    char *fontAtomName = NULL;
    char longText[40000];
    Font queryFont = None;
    Font textItemFont = None;
    Font cursorFont = None;
    Font cursorMaskFont = None;
    XFontStruct *queryFontStruct = NULL;
    XFontStruct *queryFontInfo = NULL;
    XFontStruct *queryGCFontInfo = NULL;
    GC inputOnlyGC = NULL;
    GC queryGC = NULL;
    GC textGC = NULL;
    GContext queryGContext = None;
    Cursor testCursor = None;
    Cursor releasedCursor = None;
    XCharStruct textExtents;
    XTextItem textItems[3];
    XTextItem16 textItems16[2];
    XEvent exposureEvent;
    XColor parsedColor;
    XColor exactColor;
    XColor screenColor;
    XEvent structureEvent;
    XEvent visibilityEvent;
    XEvent colormapEvent;
    XEvent netWmStateEvent;
    int mapNotifyCount = 0;
    int unmapNotifyCount = 0;
    int subwindowEventCount = 0;
    unsigned long serialBeforeWait = 0;
    Time selectionOwnerTime = CurrentTime;
    Time focusChangeTime = CurrentTime;
    int textDirection = 0;
    int textAscent = 0;
    int textDescent = 0;
    XKeyPressedEvent lookupEvent;
    XMappingEvent mappingEvent;
    XEvent mappingNotifyEvent;
    XEvent filterEvent;
    KeySym lookupSym = NoSymbol;
    Status lookupStatus = 0;
    char lookupBuffer[8];
    int lookupLength = 0;
    X11WasmCodepoint utf8Codepoint = 0;
    int utf8CodepointLength = 0;
    long filterEventsReturn = 0;
    Window icClientWindowReturn = None;
    Window icFocusWindowReturn = None;
    XIMStyle icInputStyleReturn = 0;
    XPoint preeditSpot;
    XPoint *preeditSpotReturn = NULL;
    XRectangle preeditArea;
    XRectangle *preeditAreaReturn = NULL;
    XRectangle preeditAreaNeeded;
    XRectangle *preeditAreaNeededReturn = NULL;
    XRectangle statusArea;
    XRectangle *statusAreaReturn = NULL;
    XFontSet preeditFontSetReturn = NULL;
    unsigned long preeditForeground = 0x00112233UL;
    unsigned long preeditForegroundReturn = 0;
    unsigned long preeditBackground = 0x00445566UL;
    unsigned long preeditBackgroundReturn = 0;
    unsigned long statusBackground = 0x00010203UL;
    unsigned long statusBackgroundReturn = 0;
    int preeditLineSpace = 7;
    int preeditLineSpaceReturn = 0;
    Cursor preeditCursorReturn = None;
    KeyCode keyboardMappingKeycode = 0;
    KeyCode changedMappingKeycode = 230;
    KeyCode unicodeSnowmanKeycode = 0;
    KeySym *keyboardMapping = NULL;
    Visual visual16 = { .red_mask = 0xf800, .green_mask = 0x07e0, .blue_mask = 0x001f };
    XImage *image16 = NULL;
    XImage *invalidFormatImage = NULL;
    XImage *invalidDepthImage = NULL;
    XImage *invalidXYBitmapDepthImage = NULL;
    XImage *invalidOffsetImage = NULL;
    XImage *invalidBitmapPadImage = NULL;
    XImage *shortStrideImage = NULL;
    XImage *bitmapImage = NULL;
    XImage *subImage16 = NULL;
    XImage *subBitmapImage = NULL;
    XImage *xyPixmapImage = NULL;
    XImage *subXYPixmapImage = NULL;
    XImage *xyBitmapImage = NULL;
    XImage *xyBitmapReadback = NULL;
    XImage *xyPixmapReadback = NULL;
    XImage *xyPixmapWindowReadback = NULL;
    XImage *xyBitmapSubImage = NULL;
    XImage *bitmapDataReadback = NULL;
    XImage *stackImageReadback = NULL;
    XImage *textReadback = NULL;
    Window xyPixmapWindow = None;
    Pixmap xyBitmapPixmap = None;
    Pixmap bitmapDataPixmap = None;
    Pixmap stackImagePixmap = None;
    Pixmap cursorSourcePixmap = None;
    Pixmap cursorMaskPixmap = None;
    GC xyPixmapWindowGC = NULL;
    GC xyBitmapGC = NULL;
    unsigned char image16Data[8];
    unsigned char bitmapImageData[4];
    unsigned char nibbleData[2] = {0xab, 0xcd};
    XImage nibbleImage = {
        .width = 3, .height = 1, .depth = 4, .bits_per_pixel = 4,
        .bitmap_pad = 8, .format = ZPixmap, .byte_order = MSBFirst,
        .data = (char *)nibbleData
    };
    unsigned char xyPixmapData[3];
    unsigned char xyBitmapData[1];
    char cursorSourceData[1] = {1};
    char cursorMaskData[1] = {1};
    unsigned char xyBitmapSubImageData[16];
    unsigned char stackImageData[16];
    XImage stackImage;
    XImage invalidStackImage;
    XImage invalidBitsImage;
    int keysymsPerKeycode = -1;
    KeySym changedKeyboardMapping[2] = {XK_F13, XK_F14};
    KeySym unicodeSnowman =
	    (KeySym)(X11_WASM_UNICODE_KEYSYM_BASE | 0x2603U);
    KeySym lowerKeySym = NoSymbol;
    KeySym upperKeySym = NoSymbol;
    XModifierKeymap *modifierMap = NULL;
    int modifierIndex = 0;
    int modeSwitchFound = 0;
    int altModifierCount = 0;
    int metaModifierCount = 0;
    int shiftModifierCount = 0;
    unsigned long oldKeyboardMapSerial = 0;
    unsigned long oldModifierMapSerial = 0;
    int modifierBusyKeyPressed = 0;
    char *commandArgv[2];
    char **commandArgvReturn = NULL;
    int commandArgcReturn = -1;
    const char *contextDataOne = "context-one";
    const char *contextDataTwo = "context-two";
    XPointer contextDataReturn = NULL;
    XID contextRidOne = 0x01020304UL;
    XID contextRidTwo = 0x01020305UL;
    XContext contextOne = 101;
    XContext contextTwo = 102;
    XrmQuark quarkOne = NULLQUARK;
    XrmQuark quarkAgain = NULLQUARK;
    XrmQuark quarkTwo = NULLQUARK;
    XrmQuark uniqueQuarkOne = NULLQUARK;
    XrmQuark uniqueQuarkTwo = NULLQUARK;
    XContext stringContext = 0;
    XContext uniqueContext = 0;
    XSizeHints geometryHints;
    int geometryMask = 0;
    int geometryX = 0;
    int geometryY = 0;
    int geometryWidth = 0;
    int geometryHeight = 0;
    int geometryGravity = 0;
    unsigned int parsedWidth = 0;
    unsigned int parsedHeight = 0;
    XIOErrorHandler savedIOErrorHandler = x11wasm_ioErrorHandler;
    XAfterFunction oldAfterFunction = NULL;
    char *savedLocaleModifiers = NULL;
    char imAvailableToken = 0;
    char imCloseToken = 0;
    char imDelayedToken = 0;
    char imDestroyToken = 0;
    Region regionA = NULL;
    Region regionB = NULL;
    Region regionC = NULL;
    Region polygonRegion = NULL;
    XRectangle regionRect;
    XRectangle polygonExtents;
    XPoint polygonPoints[6];
    XGCValues copyGCValues;
    XGCValues stateGCValues;
    Atom pixelSizeAtom = None;
    unsigned long fontPropertyValue = 0;
    unsigned long oldFlushSerial = 0;
    unsigned long oldSyncSerial = 0;
    unsigned long oldCloseSerial = 0;
    const char latin1Text[4] = {'c', 'a', 'f', (char)0xe9};
    XChar2b latin1Text16[4] = {
	{0, 'c'}, {0, 'a'}, {0, 'f'}, {0, 0xe9}
    };
    int latin1TextWidth = 0;
    int latin1TextWidth16 = 0;
    XCharStruct latin1TextExtents;
    XCharStruct latin1TextExtents16;
    XCharStruct fontStructTextExtents;
    unsigned char hostAddressOne[4] = {127, 0, 0, 1};
    unsigned char hostAddressTwo[16] = {
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1
    };

    BrowserInitDisplay();
    BrowserResetHostAccessControl();
    result = 20;
    memset(&attributes, 0, sizeof(attributes));
    memset(hostAddresses, 0, sizeof(hostAddresses));
    memset(&listProp, 0, sizeof(listProp));
    memset(&titleProp, 0, sizeof(titleProp));
    memset(&iconProp, 0, sizeof(iconProp));
    memset(&machineProp, 0, sizeof(machineProp));
    memset(&customProp, 0, sizeof(customProp));
    memset(&mbProp, 0, sizeof(mbProp));
    memset(&utf8Prop, 0, sizeof(utf8Prop));
    memset(&stdProp, 0, sizeof(stdProp));
    memset(&wideProp, 0, sizeof(wideProp));
    memset(&readProp, 0, sizeof(readProp));
    memset(&classHint, 0, sizeof(classHint));
    memset(&classHintReturn, 0, sizeof(classHintReturn));
    memset(&normalHints, 0, sizeof(normalHints));
    memset(&normalHintsReturn, 0, sizeof(normalHintsReturn));
    memset(&customHints, 0, sizeof(customHints));
    memset(&customHintsReturn, 0, sizeof(customHintsReturn));
    memset(&wmHints, 0, sizeof(wmHints));
    memset(&destroyCallback, 0, sizeof(destroyCallback));
    memset(&destroyCallbackReturn, 0, sizeof(destroyCallbackReturn));
    memset(&inputOnlyAttributesReturn, 0, sizeof(inputOnlyAttributesReturn));
    memset(&gravityAttributesReturn, 0, sizeof(gravityAttributesReturn));
    memset(&subwindowAttributesReturn, 0, sizeof(subwindowAttributesReturn));
    memset(&textExtents, 0, sizeof(textExtents));
    memset(&latin1TextExtents, 0, sizeof(latin1TextExtents));
    memset(&fontInkExtent, 0, sizeof(fontInkExtent));
    memset(&fontLogicalExtent, 0, sizeof(fontLogicalExtent));
    memset(&fontOverallInkExtent, 0, sizeof(fontOverallInkExtent));
    memset(&fontOverallLogicalExtent, 0, sizeof(fontOverallLogicalExtent));
    memset(fontPerCharInk, 0, sizeof(fontPerCharInk));
    memset(fontPerCharLogical, 0, sizeof(fontPerCharLogical));
    memset(&exposureEvent, 0, sizeof(exposureEvent));
    memset(&parsedColor, 0, sizeof(parsedColor));
    memset(&exactColor, 0, sizeof(exactColor));
    memset(&screenColor, 0, sizeof(screenColor));
    memset(&structureEvent, 0, sizeof(structureEvent));
    memset(&visibilityEvent, 0, sizeof(visibilityEvent));
    memset(&colormapEvent, 0, sizeof(colormapEvent));
    memset(&netWmStateEvent, 0, sizeof(netWmStateEvent));
    memset(&lookupEvent, 0, sizeof(lookupEvent));
    memset(&mappingEvent, 0, sizeof(mappingEvent));
    memset(&filterEvent, 0, sizeof(filterEvent));
    memset(&matchedVisualInfo, 0, sizeof(matchedVisualInfo));
    memset(&preeditArea, 0, sizeof(preeditArea));
    memset(&preeditAreaNeeded, 0, sizeof(preeditAreaNeeded));
    memset(&statusArea, 0, sizeof(statusArea));
    memset(lookupBuffer, 0, sizeof(lookupBuffer));
    memset(image16Data, 0, sizeof(image16Data));
    memset(bitmapImageData, 0, sizeof(bitmapImageData));
    memset(xyBitmapData, 0, sizeof(xyBitmapData));
    memset(xyBitmapSubImageData, 0, sizeof(xyBitmapSubImageData));
    memset(iconSizes, 0, sizeof(iconSizes));
    memset(standardColormaps, 0, sizeof(standardColormaps));
    memset(batchAtoms, 0, sizeof(batchAtoms));
    memset(batchAtomNameReturns, 0, sizeof(batchAtomNameReturns));
    memset(&standardColormapReturn, 0, sizeof(standardColormapReturn));
    memset(&visualTemplate, 0, sizeof(visualTemplate));
    memset(&regionRect, 0, sizeof(regionRect));
    memset(&copyGCValues, 0, sizeof(copyGCValues));
    memset(&stateGCValues, 0, sizeof(stateGCValues));
    wideValue[0] = (wchar_t)'w';
    wideValue[1] = (wchar_t)'i';
    wideValue[2] = (wchar_t)'d';
    wideValue[3] = (wchar_t)'e';
    wideValue[4] = (wchar_t)' ';
    wideValue[5] = (wchar_t)0x2603U;
    wideValue[6] = 0;
    astralWideValue[0] = (wchar_t)0x1f600U;
    astralWideValue[1] = 0;
    hostAddresses[0].family = FamilyInternet;
    hostAddresses[0].length = (int)sizeof(hostAddressOne);
    hostAddresses[0].address = (char *)hostAddressOne;
    hostAddresses[1].family = FamilyInternet6;
    hostAddresses[1].length = (int)sizeof(hostAddressTwo);
    hostAddresses[1].address = (char *)hostAddressTwo;
    XrmInitialize();
    if ((strcmp(XDisplayName(NULL), "browser") != 0)
	    || (strcmp(XDisplayName("custom:1"), "custom:1") != 0)
	    || (strcmp(XDefaultString(), "") != 0)
	    || (XResourceManagerString(&x11wasm_browserDisplay.display) != NULL)
	    || (XGetDefault(&x11wasm_browserDisplay.display, "wish", "geometry")
		    != NULL)) {
	return 0;
    }
    screen = DefaultScreen(&x11wasm_browserDisplay.display);
    displayScreen = ScreenOfDisplay(&x11wasm_browserDisplay.display, screen);
    defaultDisplayScreen = DefaultScreenOfDisplay(&x11wasm_browserDisplay.display);
    accessorSerial = LastKnownRequestProcessed(&x11wasm_browserDisplay.display);
    if ((displayScreen == NULL) || (defaultDisplayScreen != displayScreen)) {
	return 0;
    }
    if ((XConnectionNumber(&x11wasm_browserDisplay.display)
		    != ConnectionNumber(&x11wasm_browserDisplay.display))
	    || (XConnectionNumber(NULL)
		    != ConnectionNumber(&x11wasm_browserDisplay.display))
	    || (XDefaultScreen(&x11wasm_browserDisplay.display) != screen)
	    || (XDefaultScreen(NULL) != screen)
	    || (XDefaultRootWindow(&x11wasm_browserDisplay.display)
		    != DefaultRootWindow(&x11wasm_browserDisplay.display))
	    || (XDefaultRootWindow(NULL)
		    != DefaultRootWindow(&x11wasm_browserDisplay.display))
	    || (XRootWindow(&x11wasm_browserDisplay.display, screen)
		    != RootWindow(&x11wasm_browserDisplay.display, screen))
	    || (XDefaultVisual(&x11wasm_browserDisplay.display, screen)
		    != DefaultVisual(&x11wasm_browserDisplay.display, screen))
	    || (XDefaultGC(&x11wasm_browserDisplay.display, screen)
		    != DefaultGC(&x11wasm_browserDisplay.display, screen))
	    || (XBlackPixel(&x11wasm_browserDisplay.display, screen)
		    != BlackPixel(&x11wasm_browserDisplay.display, screen))
	    || (XWhitePixel(&x11wasm_browserDisplay.display, screen)
		    != WhitePixel(&x11wasm_browserDisplay.display, screen))
	    || (XQLength(&x11wasm_browserDisplay.display)
		    != QLength(&x11wasm_browserDisplay.display))
	    || (XDisplayWidth(&x11wasm_browserDisplay.display, screen)
		    != DisplayWidth(&x11wasm_browserDisplay.display, screen))
	    || (XDisplayHeight(&x11wasm_browserDisplay.display, screen)
		    != DisplayHeight(&x11wasm_browserDisplay.display, screen))
	    || (XDisplayWidthMM(&x11wasm_browserDisplay.display, screen)
		    != DisplayWidthMM(&x11wasm_browserDisplay.display, screen))
	    || (XDisplayHeightMM(&x11wasm_browserDisplay.display, screen)
		    != DisplayHeightMM(&x11wasm_browserDisplay.display, screen))
	    || (XDisplayPlanes(&x11wasm_browserDisplay.display, screen)
		    != DisplayPlanes(&x11wasm_browserDisplay.display, screen))
	    || (XDisplayCells(&x11wasm_browserDisplay.display, screen)
		    != DisplayCells(&x11wasm_browserDisplay.display, screen))
	    || (XScreenCount(&x11wasm_browserDisplay.display)
		    != ScreenCount(&x11wasm_browserDisplay.display))
	    || (XServerVendor(&x11wasm_browserDisplay.display)
		    != ServerVendor(&x11wasm_browserDisplay.display))
	    || (XProtocolVersion(&x11wasm_browserDisplay.display)
		    != ProtocolVersion(&x11wasm_browserDisplay.display))
	    || (XProtocolRevision(&x11wasm_browserDisplay.display)
		    != ProtocolRevision(&x11wasm_browserDisplay.display))
	    || (XVendorRelease(&x11wasm_browserDisplay.display)
		    != VendorRelease(&x11wasm_browserDisplay.display))
	    || (XDisplayString(&x11wasm_browserDisplay.display)
		    != DisplayString(&x11wasm_browserDisplay.display))
	    || (XDefaultDepth(&x11wasm_browserDisplay.display, screen)
		    != DefaultDepth(&x11wasm_browserDisplay.display, screen))
	    || (XDefaultColormap(&x11wasm_browserDisplay.display, screen)
		    != DefaultColormap(&x11wasm_browserDisplay.display, screen))
	    || (XBitmapUnit(&x11wasm_browserDisplay.display)
		    != BitmapUnit(&x11wasm_browserDisplay.display))
	    || (XBitmapBitOrder(&x11wasm_browserDisplay.display)
		    != BitmapBitOrder(&x11wasm_browserDisplay.display))
	    || (XBitmapPad(&x11wasm_browserDisplay.display)
		    != BitmapPad(&x11wasm_browserDisplay.display))
	    || (XImageByteOrder(&x11wasm_browserDisplay.display)
		    != ImageByteOrder(&x11wasm_browserDisplay.display))
	    || (x11wasm_browserDisplay.display.max_request_size != 65535U)
	    || (XMaxRequestSize(&x11wasm_browserDisplay.display) != 65535L)
	    || (XMaxRequestSize(NULL) != 65535L)
	    || (XExtendedMaxRequestSize(&x11wasm_browserDisplay.display)
		    != X11_WASM_EXTENDED_MAX_REQUEST_SIZE)
	    || (XExtendedMaxRequestSize(NULL)
		    != X11_WASM_EXTENDED_MAX_REQUEST_SIZE)
	    || (XDisplayMotionBufferSize(&x11wasm_browserDisplay.display)
		    != X11_WASM_MOTION_BUFFER_SIZE)
	    || (XAllPlanes() != AllPlanes)
	    || (XNextRequest(&x11wasm_browserDisplay.display)
		    != NextRequest(&x11wasm_browserDisplay.display))
	    || (XLastKnownRequestProcessed(&x11wasm_browserDisplay.display)
		    != accessorSerial)) {
	return 0;
    }
    if ((XScreenOfDisplay(&x11wasm_browserDisplay.display, screen) != displayScreen)
	    || (XScreenOfDisplay(NULL, screen) != displayScreen)
	    || (XDefaultScreenOfDisplay(&x11wasm_browserDisplay.display)
		    != defaultDisplayScreen)
	    || (XDefaultScreenOfDisplay(NULL) != defaultDisplayScreen)
	    || (XDisplayOfScreen(displayScreen)
		    != DisplayOfScreen(displayScreen))
	    || (XRootWindowOfScreen(displayScreen)
		    != RootWindowOfScreen(displayScreen))
	    || (XBlackPixelOfScreen(displayScreen)
		    != BlackPixelOfScreen(displayScreen))
	    || (XWhitePixelOfScreen(displayScreen)
		    != WhitePixelOfScreen(displayScreen))
	    || (XDefaultColormapOfScreen(displayScreen)
		    != DefaultColormapOfScreen(displayScreen))
	    || (XDefaultDepthOfScreen(displayScreen)
		    != DefaultDepthOfScreen(displayScreen))
	    || (XDefaultGCOfScreen(displayScreen)
		    != DefaultGCOfScreen(displayScreen))
	    || (XDefaultVisualOfScreen(displayScreen)
		    != DefaultVisualOfScreen(displayScreen))
	    || (XWidthOfScreen(displayScreen) != WidthOfScreen(displayScreen))
	    || (XHeightOfScreen(displayScreen) != HeightOfScreen(displayScreen))
	    || (XWidthMMOfScreen(displayScreen)
		    != WidthMMOfScreen(displayScreen))
	    || (XHeightMMOfScreen(displayScreen)
		    != HeightMMOfScreen(displayScreen))
	    || (XPlanesOfScreen(displayScreen)
		    != PlanesOfScreen(displayScreen))
	    || (XCellsOfScreen(displayScreen) != CellsOfScreen(displayScreen))
	    || (XMinCmapsOfScreen(displayScreen)
		    != MinCmapsOfScreen(displayScreen))
	    || (XMaxCmapsOfScreen(displayScreen)
		    != MaxCmapsOfScreen(displayScreen))
	    || (XDoesSaveUnders(displayScreen)
		    != DoesSaveUnders(displayScreen))
	    || (XDoesBackingStore(displayScreen)
		    != DoesBackingStore(displayScreen))
	    || (XEventMaskOfScreen(displayScreen)
		    != EventMaskOfScreen(displayScreen))
	    || (XScreenNumberOfScreen(displayScreen) != screen)) {
	return 0;
    }
    if ((XQueryBestCursor(&x11wasm_browserDisplay.display,
		    (Drawable)x11wasm_browserDisplay.rootWindow, 17, 19, &bestWidth,
		    &bestHeight) != True)
	    || (bestWidth != 17U) || (bestHeight != 19U)
	    || (XQueryBestSize(&x11wasm_browserDisplay.display, TileShape,
		    (Drawable)x11wasm_browserDisplay.rootWindow, 23, 29, &bestWidth,
		    &bestHeight) != True)
	    || (bestWidth != 23U) || (bestHeight != 29U)
	    || (XQueryBestStipple(&x11wasm_browserDisplay.display,
		    (Drawable)x11wasm_browserDisplay.rootWindow, 31, 37, &bestWidth,
		    &bestHeight) != True)
	    || (bestWidth != 31U) || (bestHeight != 37U)
	    || (XQueryBestTile(&x11wasm_browserDisplay.display,
		    (Drawable)x11wasm_browserDisplay.rootWindow, 41, 43, NULL,
		    &bestHeight) != True)
	    || (bestHeight != 43U)
	    || (XQueryBestCursor(&x11wasm_browserDisplay.display,
		    (Drawable)x11wasm_browserDisplay.rootWindow, USHRT_MAX, USHRT_MAX,
		    &bestWidth, &bestHeight) != True)
	    || (bestWidth != (unsigned int)DisplayWidth(&x11wasm_browserDisplay.display,
		    screen))
	    || (bestHeight != (unsigned int)DisplayHeight(
		    &x11wasm_browserDisplay.display, screen))) {
	goto cleanup;
    }
    if ((XRootWindow(&x11wasm_browserDisplay.display, -1) != None)
	    || (XRootWindow(&x11wasm_browserDisplay.display,
		    XScreenCount(&x11wasm_browserDisplay.display)) != None)
	    || (XScreenOfDisplay(&x11wasm_browserDisplay.display, -1) != NULL)
	    || (XScreenOfDisplay(&x11wasm_browserDisplay.display,
		    XScreenCount(&x11wasm_browserDisplay.display)) != NULL)
	    || (XDefaultVisual(&x11wasm_browserDisplay.display,
		    XScreenCount(&x11wasm_browserDisplay.display)) != NULL)
	    || (XDefaultGC(&x11wasm_browserDisplay.display,
		    XScreenCount(&x11wasm_browserDisplay.display)) != NULL)
	    || (XDisplayWidth(&x11wasm_browserDisplay.display,
		    XScreenCount(&x11wasm_browserDisplay.display)) != 0)
	    || (XDefaultColormap(&x11wasm_browserDisplay.display,
		    XScreenCount(&x11wasm_browserDisplay.display)) != None)
	    || (XDisplayOfScreen(NULL) != NULL)
	    || (XRootWindowOfScreen(NULL) != None)
	    || (XDefaultVisualOfScreen(NULL) != NULL)
	    || (XDefaultGCOfScreen(NULL) != NULL)
	    || (XWidthOfScreen(NULL) != 0)
	    || (XCellsOfScreen(NULL) != 0)
	    || (XDoesSaveUnders(NULL) != False)
	    || (XDoesBackingStore(NULL) != NotUseful)
	    || (XEventMaskOfScreen(NULL) != 0L)
	    || (XScreenNumberOfScreen(NULL) != -1)) {
	return 0;
    }
    XFlushGC(&x11wasm_browserDisplay.display,
	    DefaultGC(&x11wasm_browserDisplay.display, screen));
    XFlushGC(NULL, NULL);
    if ((x11wasm_browserDisplay.threadsInitialized != 0)
	    || (x11wasm_primaryClient.lockDepth != 0)) {
	return 0;
    }
    if (XInitThreads() != True) {
	return 0;
    }
    if ((x11wasm_browserDisplay.threadsInitialized != 1)
	    || (x11wasm_primaryClient.lockDepth != 0)) {
	return 0;
    }
    XLockDisplay(&x11wasm_browserDisplay.display);
    XLockDisplay(&x11wasm_browserDisplay.display);
    if (x11wasm_primaryClient.lockDepth != 2) {
	return 0;
    }
    XUnlockDisplay(&x11wasm_browserDisplay.display);
    if (x11wasm_primaryClient.lockDepth != 1) {
	return 0;
    }
    XLockDisplay(NULL);
    if (x11wasm_primaryClient.lockDepth != 2) {
	return 0;
    }
    XUnlockDisplay(NULL);
    if (x11wasm_primaryClient.lockDepth != 1) {
	return 0;
    }
    XUnlockDisplay(&x11wasm_browserDisplay.display);
    XUnlockDisplay(&x11wasm_browserDisplay.display);
    if (x11wasm_primaryClient.lockDepth != 0) {
	return 0;
    }
    if ((XFreeThreads() != True)
	    || (x11wasm_browserDisplay.threadsInitialized != 0)
	    || (x11wasm_primaryClient.lockDepth != 0)
	    || (XSupportsLocale() != True)) {
	return 0;
    }
    if (LastKnownRequestProcessed(&x11wasm_browserDisplay.display) != accessorSerial) {
	return 0;
    }
    inputOnlyWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 1, 1, 0, CopyFromParent,
	    InputOnly, (Visual *)CopyFromParent, 0, NULL);
    if ((inputOnlyWindow == None)
	    || (XQueryBestCursor(&x11wasm_browserDisplay.display,
		    (Drawable)inputOnlyWindow, 9, 11, &bestWidth,
		    &bestHeight) != True)
	    || (bestWidth != 9U) || (bestHeight != 11U)) {
	goto cleanup;
    }
    oldErrorHandler = XSetErrorHandler(BrowserTestXErrorHandler);
    x11wasm_browserTestXErrorCount = 0;
    x11wasm_browserTestLastErrorCode = Success;
    x11wasm_browserTestLastRequestCode = 0;
    x11wasm_browserTestLastResourceId = None;
    if (XQueryBestCursor(&x11wasm_browserDisplay.display, (Drawable)0x7ffffffeUL,
	    1, 1, &bestWidth, &bestHeight) == False) {
	queryBestBadDrawableOk = (x11wasm_browserTestXErrorCount == 1)
		&& (x11wasm_browserTestLastErrorCode == BadDrawable)
		&& (x11wasm_browserTestLastRequestCode
			== X11_WASM_XREQ_QUERY_BEST_SIZE)
		&& (x11wasm_browserTestLastResourceId == (XID)0x7ffffffeUL);
    }
    if (XQueryBestSize(&x11wasm_browserDisplay.display, 99,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 1, 1, &bestWidth,
	    &bestHeight) == False) {
	queryBestBadShapeOk = (x11wasm_browserTestXErrorCount == 2)
		&& (x11wasm_browserTestLastErrorCode == BadValue)
		&& (x11wasm_browserTestLastRequestCode
			== X11_WASM_XREQ_QUERY_BEST_SIZE)
		&& (x11wasm_browserTestLastResourceId == (XID)99);
    }
    if (XQueryBestTile(&x11wasm_browserDisplay.display, (Drawable)inputOnlyWindow,
	    1, 1, &bestWidth, &bestHeight) == False) {
	queryBestInputOnlyTileOk = (x11wasm_browserTestXErrorCount == 3)
		&& (x11wasm_browserTestLastErrorCode == BadMatch)
		&& (x11wasm_browserTestLastRequestCode
			== X11_WASM_XREQ_QUERY_BEST_SIZE)
		&& (x11wasm_browserTestLastResourceId == (XID)inputOnlyWindow);
    }
    if (XQueryBestStipple(&x11wasm_browserDisplay.display, (Drawable)inputOnlyWindow,
	    1, 1, &bestWidth, &bestHeight) == False) {
	queryBestInputOnlyStippleOk = (x11wasm_browserTestXErrorCount == 4)
		&& (x11wasm_browserTestLastErrorCode == BadMatch)
		&& (x11wasm_browserTestLastRequestCode
			== X11_WASM_XREQ_QUERY_BEST_SIZE)
		&& (x11wasm_browserTestLastResourceId == (XID)inputOnlyWindow);
    }
    if (XQueryBestTile(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, (unsigned int)USHRT_MAX + 1U,
	    1, &bestWidth, &bestHeight) == False) {
	queryBestBadWidthOk = (x11wasm_browserTestXErrorCount == 5)
		&& (x11wasm_browserTestLastErrorCode == BadValue)
		&& (x11wasm_browserTestLastRequestCode
			== X11_WASM_XREQ_QUERY_BEST_SIZE)
		&& (x11wasm_browserTestLastResourceId == (XID)USHRT_MAX + 1U);
    }
    if (XQueryBestStipple(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 1,
	    (unsigned int)USHRT_MAX + 1U, &bestWidth,
	    &bestHeight) == False) {
	queryBestBadHeightOk = (x11wasm_browserTestXErrorCount == 6)
		&& (x11wasm_browserTestLastErrorCode == BadValue)
		&& (x11wasm_browserTestLastRequestCode
			== X11_WASM_XREQ_QUERY_BEST_SIZE)
		&& (x11wasm_browserTestLastResourceId == (XID)USHRT_MAX + 1U);
    }
    (void)XSetErrorHandler(oldErrorHandler);
    (void)XDestroyWindow(&x11wasm_browserDisplay.display, inputOnlyWindow);
    inputOnlyWindow = None;
    if (!queryBestBadDrawableOk || !queryBestBadShapeOk
	    || !queryBestInputOnlyTileOk || !queryBestInputOnlyStippleOk
	    || !queryBestBadWidthOk || !queryBestBadHeightOk) {
	return 0;
    }
    if ((XGetErrorText(&x11wasm_browserDisplay.display, BadWindow, buffer,
	    (int)sizeof(buffer)) != Success)
	    || (strcmp(buffer, "BadWindow") != 0)) {
	return 0;
    }
    if ((XGetErrorText(&x11wasm_browserDisplay.display, FirstExtensionError, buffer,
	    (int)sizeof(buffer)) != Success)
	    || (strcmp(buffer, "Extension error") != 0)) {
	return 0;
    }
    if ((XGetErrorDatabaseText(&x11wasm_browserDisplay.display, "XProtoError",
	    "missing", "fallback text", buffer, (int)sizeof(buffer))
	    != Success) || (strcmp(buffer, "fallback text") != 0)) {
	return 0;
    }
    if ((XGetErrorDatabaseText(&x11wasm_browserDisplay.display, "XProtoError",
	    "BadWindow", "fallback text", buffer, (int)sizeof(buffer))
	    != Success) || (strcmp(buffer, "BadWindow") != 0)) {
	return 0;
    }
    if ((XGetErrorDatabaseText(&x11wasm_browserDisplay.display, "XProtoError",
	    "3", "fallback text", buffer, (int)sizeof(buffer))
	    != Success) || (strcmp(buffer, "BadWindow") != 0)) {
	return 0;
    }
    if ((XGetErrorDatabaseText(&x11wasm_browserDisplay.display, "XProtoError",
	    "128", "fallback text", buffer, (int)sizeof(buffer))
	    != Success) || (strcmp(buffer, "Extension error") != 0)) {
	return 0;
    }
    if (XQueryExtension(&x11wasm_browserDisplay.display, "RENDER", &majorOpcode,
	    &firstEvent, &firstError) != False) {
	return 0;
    }
    if ((majorOpcode != 0) || (firstEvent != 0) || (firstError != 0)) {
	return 0;
    }
    majorOpcode = firstEvent = firstError = -1;
    if (XQueryExtension(&x11wasm_browserDisplay.display, X11_WASM_EXTENSION_NAME,
	    &majorOpcode, &firstEvent, &firstError) != True) {
	return 0;
    }
    if ((majorOpcode != X11_WASM_EXTENSION_MAJOR_OPCODE)
	    || (firstEvent != 0) || (firstError != 0)) {
	return 0;
    }
    majorOpcode = firstEvent = firstError = -1;
    if (XQueryExtension(&x11wasm_browserDisplay.display,
	    X11_WASM_BIG_REQUESTS_EXTENSION_NAME, &majorOpcode, &firstEvent,
	    &firstError) != True) {
	return 0;
    }
    if ((majorOpcode != X11_WASM_BIG_REQUESTS_MAJOR_OPCODE)
	    || (firstEvent != 0) || (firstError != 0)) {
	return 0;
    }
    majorOpcode = firstEvent = firstError = -1;
    if (XScreenSaverQueryExtension(&x11wasm_browserDisplay.display, &firstEvent,
	    &firstError) != True) {
	return 0;
    }
    if ((firstEvent != X11_WASM_SCREENSAVER_EVENT_BASE)
	    || (firstError != 0)) {
	return 0;
    }
    if (XQueryExtension(&x11wasm_browserDisplay.display, ScreenSaverName,
	    &majorOpcode, &firstEvent, &firstError) != True) {
	return 0;
    }
    if ((majorOpcode != X11_WASM_SCREENSAVER_MAJOR_OPCODE)
	    || (firstEvent != X11_WASM_SCREENSAVER_EVENT_BASE)
	    || (firstError != 0)) {
	return 0;
    }
    if ((XScreenSaverQueryVersion(&x11wasm_browserDisplay.display, &screenSaverMajor,
	    &screenSaverMinor) != True)
	    || (screenSaverMajor != ScreenSaverMajorVersion)
	    || (screenSaverMinor != ScreenSaverMinorVersion)) {
	return 0;
    }
    if (!XQueryExtension(&x11wasm_browserDisplay.display, INAME,
            &majorOpcode, &firstEvent, &firstError)
            || majorOpcode != BROWSER_XI_OPCODE || firstEvent != BROWSER_XI_EVENT
            || firstError != BROWSER_XI_ERROR) {
        goto cleanup;
    }
    XExtensionVersion *xiVersion = XGetExtensionVersion(&x11wasm_browserDisplay.display, INAME);
    int supportsXI13 = xiVersion && xiVersion->present
            && xiVersion->major_version == 1 && xiVersion->minor_version == 3;
    XFree(xiVersion);
    if (!supportsXI13) goto cleanup;
    static const struct { const char *name; int opcode; } expectedExtensions[] = {
        { X11_WASM_EXTENSION_NAME, X11_WASM_EXTENSION_MAJOR_OPCODE },
        { X11_WASM_BIG_REQUESTS_EXTENSION_NAME, X11_WASM_BIG_REQUESTS_MAJOR_OPCODE },
        { XTestExtensionName, X11_WASM_XTEST_MAJOR_OPCODE },
        { ScreenSaverName, X11_WASM_SCREENSAVER_MAJOR_OPCODE },
        { "SHAPE", X11_WASM_SHAPE_MAJOR_OPCODE },
        { INAME, BROWSER_XI_OPCODE },
    };
    extensionList = XListExtensions(&x11wasm_browserDisplay.display, &extensionCount);
    if (!XTestQueryExtension(&x11wasm_browserDisplay.display, &firstEvent,
            &firstError, &majorOpcode, &screenSaverMinor)
            || firstEvent || firstError || majorOpcode != XTestMajorVersion
            || screenSaverMinor != XTestMinorVersion || !extensionList
            || extensionCount != (int)(sizeof(expectedExtensions) / sizeof(expectedExtensions[0]))
            || extensionList[extensionCount] != NULL) goto cleanup;
    for (int i = 0; i < extensionCount; i++) {
        if (!extensionList[i] || strcmp(extensionList[i], expectedExtensions[i].name)
                || !XQueryExtension(&x11wasm_browserDisplay.display,
                extensionList[i], &majorOpcode, &firstEvent, &firstError)
                || majorOpcode != expectedExtensions[i].opcode)
            goto cleanup;
        for (int j = 0; j < i; j++) {
            if (!strcmp(extensionList[i], extensionList[j])) goto cleanup;
        }
    }
    XFreeExtensionList(extensionList);
    extensionList = NULL;
    if ((XListHosts(&x11wasm_browserDisplay.display, &hostCount, &hostAccessEnabled)
	    != NULL) || (hostCount != 0) || (hostAccessEnabled != True)) {
	return 0;
    }
    if ((XSetAccessControl(&x11wasm_browserDisplay.display, DisableAccess)
		    != Success)
	    || (XListHosts(&x11wasm_browserDisplay.display, &hostCount,
		    &hostAccessEnabled) != NULL)
	    || (hostCount != 0) || (hostAccessEnabled != False)) {
	goto cleanup;
    }
    if ((XSetAccessControl(&x11wasm_browserDisplay.display, EnableAccess)
		    != Success)
	    || (XListHosts(&x11wasm_browserDisplay.display, &hostCount,
		    &hostAccessEnabled) != NULL)
	    || (hostCount != 0) || (hostAccessEnabled != True)) {
	goto cleanup;
    }
    if ((XDisableAccessControl(&x11wasm_browserDisplay.display) != Success)
	    || (XListHosts(&x11wasm_browserDisplay.display, &hostCount,
		    &hostAccessEnabled) != NULL)
	    || (hostCount != 0) || (hostAccessEnabled != False)) {
	goto cleanup;
    }
    if ((XEnableAccessControl(&x11wasm_browserDisplay.display) != Success)
	    || (XListHosts(&x11wasm_browserDisplay.display, &hostCount,
		    &hostAccessEnabled) != NULL)
	    || (hostCount != 0) || (hostAccessEnabled != True)) {
	goto cleanup;
    }
    if (XAddHost(&x11wasm_browserDisplay.display, &hostAddresses[0]) != Success) {
	goto cleanup;
    }
    hostList = XListHosts(&x11wasm_browserDisplay.display, &hostCount,
	    &hostAccessEnabled);
    if ((hostList == NULL) || (hostCount != 1) || (hostAccessEnabled != True)
	    || (hostList[0].family != FamilyInternet)
	    || (hostList[0].length != (int)sizeof(hostAddressOne))
	    || (memcmp(hostList[0].address, hostAddressOne,
		    sizeof(hostAddressOne)) != 0)) {
	goto cleanup;
    }
    XFree(hostList);
    hostList = NULL;
    if (XAddHost(&x11wasm_browserDisplay.display, &hostAddresses[0]) != Success) {
	goto cleanup;
    }
    hostList = XListHosts(&x11wasm_browserDisplay.display, &hostCount,
	    &hostAccessEnabled);
    if ((hostList == NULL) || (hostCount != 1)) {
	goto cleanup;
    }
    XFree(hostList);
    hostList = NULL;
    if (XAddHosts(&x11wasm_browserDisplay.display, hostAddresses, 2) != Success) {
	goto cleanup;
    }
    hostList = XListHosts(&x11wasm_browserDisplay.display, &hostCount,
	    &hostAccessEnabled);
    if ((hostList == NULL) || (hostCount != 2)
	    || (hostList[1].family != FamilyInternet6)
	    || (hostList[1].length != (int)sizeof(hostAddressTwo))
	    || (memcmp(hostList[1].address, hostAddressTwo,
		    sizeof(hostAddressTwo)) != 0)) {
	goto cleanup;
    }
    XFree(hostList);
    hostList = NULL;
    if (XRemoveHost(&x11wasm_browserDisplay.display, &hostAddresses[0]) != Success) {
	goto cleanup;
    }
    hostList = XListHosts(&x11wasm_browserDisplay.display, &hostCount,
	    &hostAccessEnabled);
    if ((hostList == NULL) || (hostCount != 1)
	    || (hostList[0].family != FamilyInternet6)) {
	goto cleanup;
    }
    XFree(hostList);
    hostList = NULL;
    if ((XRemoveHosts(&x11wasm_browserDisplay.display, hostAddresses, 2) != Success)
	    || (XListHosts(&x11wasm_browserDisplay.display, &hostCount,
		    &hostAccessEnabled) != NULL)
	    || (hostCount != 0) || (hostAccessEnabled != True)) {
	goto cleanup;
    }
    quarkOne = XrmStringToQuark("x11.wasm.context");
    quarkAgain = XrmStringToQuark("x11.wasm.context");
    quarkTwo = XrmPermStringToQuark("x11.wasm.other");
    uniqueQuarkOne = XrmUniqueQuark();
    uniqueQuarkTwo = XrmUniqueQuark();
    stringContext = XStringToContext("x11.wasm.context");
    uniqueContext = XUniqueContext();
    if ((XrmStringToQuark(NULL) != NULLQUARK)
	    || (XrmPermStringToQuark(NULL) != NULLQUARK)
	    || (XrmQuarkToString(NULLQUARK) != NULLSTRING)
	    || (quarkOne == NULLQUARK)
	    || (quarkOne != quarkAgain)
	    || (quarkTwo == NULLQUARK)
	    || (quarkTwo == quarkOne)
	    || (strcmp(XrmQuarkToString(quarkOne), "x11.wasm.context") != 0)
	    || (strcmp(XrmQuarkToString(quarkTwo), "x11.wasm.other") != 0)
	    || (stringContext != (XContext)quarkOne)
	    || (uniqueQuarkOne == NULLQUARK)
	    || (uniqueQuarkTwo == NULLQUARK)
	    || (uniqueQuarkOne == uniqueQuarkTwo)
	    || (uniqueContext == (XContext)uniqueQuarkOne)
	    || (uniqueContext == (XContext)uniqueQuarkTwo)
	    || (XrmQuarkToString(uniqueQuarkOne) != NULLSTRING)
	    || (XrmQuarkToString(99999) != NULLSTRING)) {
	goto cleanup;
    }
    if ((XFindContext(&x11wasm_browserDisplay.display, contextRidOne, contextOne,
	    &contextDataReturn) != XCNOENT)
	    || (XDeleteContext(&x11wasm_browserDisplay.display, contextRidOne,
		    contextOne) != XCNOENT)
	    || (XSaveContext(&x11wasm_browserDisplay.display, contextRidOne,
		    contextOne, contextDataOne) != Success)) {
	goto cleanup;
    }
    contextDataReturn = NULL;
    if ((XFindContext(&x11wasm_browserDisplay.display, contextRidOne, contextOne,
	    &contextDataReturn) != Success)
	    || (contextDataReturn != (XPointer)contextDataOne)
	    || (XFindContext(&x11wasm_browserDisplay.display, contextRidOne, contextTwo,
		    NULL) != XCNOENT)
	    || (XFindContext(&x11wasm_browserDisplay.display, contextRidTwo, contextOne,
		    NULL) != XCNOENT)) {
	goto cleanup;
    }
    if ((XSaveContext(&x11wasm_browserDisplay.display, contextRidOne, contextOne,
	    contextDataTwo) != Success)
	    || (XSaveContext(&x11wasm_browserDisplay.display, contextRidOne,
		    contextTwo, contextDataOne) != Success)
	    || (XSaveContext(&x11wasm_browserDisplay.display, contextRidTwo,
		    contextOne, contextDataOne) != Success)) {
	goto cleanup;
    }
    contextDataReturn = NULL;
    if ((XFindContext(&x11wasm_browserDisplay.display, contextRidOne, contextOne,
	    &contextDataReturn) != Success)
	    || (contextDataReturn != (XPointer)contextDataTwo)
	    || (XFindContext(&x11wasm_browserDisplay.display, contextRidOne, contextTwo,
		    NULL) != Success)
	    || (XFindContext(&x11wasm_browserDisplay.display, contextRidTwo, contextOne,
		    NULL) != Success)
	    || (XDeleteContext(&x11wasm_browserDisplay.display, contextRidOne,
		    contextOne) != Success)
	    || (XFindContext(&x11wasm_browserDisplay.display, contextRidOne, contextOne,
		    NULL) != XCNOENT)
	    || (XDeleteContext(&x11wasm_browserDisplay.display, contextRidOne,
		    contextOne) != XCNOENT)) {
	goto cleanup;
    }
    contextDataReturn = NULL;
    if ((XSaveContext(&x11wasm_browserDisplay.display, contextRidOne, contextOne,
	    contextDataOne) != Success)
	    || (XFindContext(&x11wasm_browserDisplay.display, contextRidOne, contextOne,
		    &contextDataReturn) != Success)
	    || (contextDataReturn != (XPointer)contextDataOne)
	    || (XDeleteContext(&x11wasm_browserDisplay.display, contextRidOne,
		    contextOne) != Success)
	    || (XFindContext(&x11wasm_browserDisplay.display, contextRidOne, contextOne,
		    NULL) != XCNOENT)) {
	goto cleanup;
    }
    geometryX = 1;
    geometryY = 2;
    parsedWidth = 3;
    parsedHeight = 4;
    geometryMask = XParseGeometry("=80x24+300-49", &geometryX, &geometryY,
	    &parsedWidth, &parsedHeight);
    if ((geometryMask != (XValue | YValue | WidthValue | HeightValue
		    | YNegative))
	    || (geometryX != 300) || (geometryY != -49)
	    || (parsedWidth != 80) || (parsedHeight != 24)) {
	goto cleanup;
    }
    geometryMask = XParseGeometry("-0-0", &geometryX, &geometryY,
	    &parsedWidth, &parsedHeight);
    if ((geometryMask != (XValue | YValue | XNegative | YNegative))
	    || (geometryX != 0) || (geometryY != 0)
	    || (parsedWidth != 80) || (parsedHeight != 24)) {
	goto cleanup;
    }
    geometryX = 7;
    geometryY = 8;
    parsedWidth = 9;
    parsedHeight = 10;
    geometryMask = XParseGeometry("bad", &geometryX, &geometryY,
	    &parsedWidth, &parsedHeight);
    if ((geometryMask != NoValue) || (geometryX != 7) || (geometryY != 8)
	    || (parsedWidth != 9) || (parsedHeight != 10)) {
	goto cleanup;
    }
    geometryX = 11;
    geometryY = 12;
    parsedWidth = 13;
    parsedHeight = 14;
    geometryMask = XParseGeometry("5x-10", &geometryX, &geometryY,
	    &parsedWidth, &parsedHeight);
    if ((geometryMask != NoValue) || (geometryX != 11) || (geometryY != 12)
	    || (parsedWidth != 13) || (parsedHeight != 14)) {
	goto cleanup;
    }
    geometryMask = XParseGeometry("5x+10", &geometryX, &geometryY,
	    &parsedWidth, &parsedHeight);
    if ((geometryMask != NoValue) || (geometryX != 11) || (geometryY != 12)
	    || (parsedWidth != 13) || (parsedHeight != 14)) {
	goto cleanup;
    }

    memset(&geometryHints, 0, sizeof(geometryHints));
    geometryMask = XWMGeometry(&x11wasm_browserDisplay.display,
	    DefaultScreen(&x11wasm_browserDisplay.display), "80x24+10-20", NULL, 2,
	    &geometryHints, &geometryX, &geometryY, &geometryWidth,
	    &geometryHeight, &geometryGravity);
    if ((geometryMask != (XValue | YValue | WidthValue | HeightValue
		    | YNegative))
	    || (geometryX != 10)
	    || (geometryY != (DisplayHeight(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)) - 20 - 24 - 4))
	    || (geometryWidth != 80) || (geometryHeight != 24)
	    || (geometryGravity != SouthWestGravity)) {
	goto cleanup;
    }

    memset(&geometryHints, 0, sizeof(geometryHints));
    geometryHints.flags = PBaseSize | PResizeInc | PMinSize | PMaxSize;
    geometryHints.base_width = 10;
    geometryHints.base_height = 20;
    geometryHints.width_inc = 5;
    geometryHints.height_inc = 10;
    geometryHints.min_width = 15;
    geometryHints.min_height = 25;
    geometryHints.max_width = 70;
    geometryHints.max_height = 90;
    geometryMask = XWMGeometry(&x11wasm_browserDisplay.display,
	    DefaultScreen(&x11wasm_browserDisplay.display), "4x3-10+12",
	    "9x9+1-2", 1, &geometryHints, &geometryX, &geometryY,
	    &geometryWidth, &geometryHeight, &geometryGravity);
    if ((geometryMask != (XValue | YValue | WidthValue | HeightValue
		    | XNegative))
	    || (geometryX != (DisplayWidth(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)) - 10 - 30 - 2))
	    || (geometryY != 12) || (geometryWidth != 30)
	    || (geometryHeight != 50)
	    || (geometryGravity != NorthEastGravity)) {
	goto cleanup;
    }

    memset(&geometryHints, 0, sizeof(geometryHints));
    geometryHints.flags = PMinSize | PResizeInc;
    geometryHints.min_width = 20;
    geometryHints.min_height = 30;
    geometryHints.width_inc = 2;
    geometryHints.height_inc = 3;
    geometryMask = XWMGeometry(&x11wasm_browserDisplay.display,
	    DefaultScreen(&x11wasm_browserDisplay.display), NULL, "8x6-4-5", 3,
	    &geometryHints, &geometryX, &geometryY, &geometryWidth,
	    &geometryHeight, &geometryGravity);
    if ((geometryMask != (XNegative | YNegative))
	    || (geometryX != (DisplayWidth(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)) - 4 - 36 - 6))
	    || (geometryY != (DisplayHeight(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)) - 5 - 48 - 6))
	    || (geometryWidth != 36) || (geometryHeight != 48)
	    || (geometryGravity != SouthEastGravity)) {
	goto cleanup;
    }

    memset(&geometryHints, 0, sizeof(geometryHints));
    geometryHints.flags = PResizeInc | PMaxSize;
    geometryHints.width_inc = 10;
    geometryHints.height_inc = 10;
    geometryHints.max_width = 50;
    geometryHints.max_height = 60;
    geometryMask = XWMGeometry(&x11wasm_browserDisplay.display,
	    DefaultScreen(&x11wasm_browserDisplay.display), "9x9", NULL, 0,
	    &geometryHints, &geometryX, &geometryY, &geometryWidth,
	    &geometryHeight, &geometryGravity);
    if ((geometryMask != (WidthValue | HeightValue))
	    || (geometryX != 0) || (geometryY != 0)
	    || (geometryWidth != 50) || (geometryHeight != 60)
	    || (geometryGravity != NorthWestGravity)) {
	goto cleanup;
    }
    keyboardMappingKeycode = XKeysymToKeycode(&x11wasm_browserDisplay.display, XK_a);
    keyboardMapping = XGetKeyboardMapping(&x11wasm_browserDisplay.display,
	    keyboardMappingKeycode, 1, &keysymsPerKeycode);
    if ((keyboardMapping == NULL) || (keysymsPerKeycode < 2)
	    || (keyboardMapping[0] != XK_a)
	    || (keyboardMapping[1] != XK_A)) {
	goto cleanup;
    }
    XFree(keyboardMapping);
    keyboardMapping = NULL;
    lookupEvent.keycode = keyboardMappingKeycode;
    if ((XKeycodeToKeysym(&x11wasm_browserDisplay.display, keyboardMappingKeycode, -1)
		!= NoSymbol)
	    || (XKeycodeToKeysym(&x11wasm_browserDisplay.display,
		    keyboardMappingKeycode, X11_WASM_KEYSYMS_PER_KEYCODE)
		!= NoSymbol)
	    || (XLookupKeysym(&lookupEvent, -1) != NoSymbol)
	    || (XLookupKeysym(&lookupEvent, X11_WASM_KEYSYMS_PER_KEYCODE)
		!= NoSymbol)
	    || (XkbKeycodeToKeysym(&x11wasm_browserDisplay.display,
		    keyboardMappingKeycode, 0, 0) != XK_a)
	    || (XkbKeycodeToKeysym(&x11wasm_browserDisplay.display,
		    keyboardMappingKeycode, 0, 1) != XK_A)
	    || (XkbKeycodeToKeysym(&x11wasm_browserDisplay.display,
		    keyboardMappingKeycode, 1, 0) != NoSymbol)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    oldKeyboardMapSerial = x11wasm_browserDisplay.keyboardMapSerial;
    if ((XChangeKeyboardMapping(&x11wasm_browserDisplay.display,
		    changedMappingKeycode, 2, changedKeyboardMapping, 1)
		    != Success)
	    || (x11wasm_browserDisplay.keyboardMapSerial <= oldKeyboardMapSerial)) {
	goto cleanup;
    }
    memset(&mappingNotifyEvent, 0, sizeof(mappingNotifyEvent));
    if ((XNextEvent(&x11wasm_browserDisplay.display, &mappingNotifyEvent) != Success)
	    || (mappingNotifyEvent.type != MappingNotify)
	    || (mappingNotifyEvent.xmapping.request != MappingKeyboard)
	    || (mappingNotifyEvent.xmapping.first_keycode
		    != changedMappingKeycode)
	    || (mappingNotifyEvent.xmapping.count != 1)
	    || (XEventsQueued(&x11wasm_browserDisplay.display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    keyboardMapping = XGetKeyboardMapping(&x11wasm_browserDisplay.display,
	    changedMappingKeycode, 1, &keysymsPerKeycode);
    lookupEvent.keycode = changedMappingKeycode;
    if ((keyboardMapping == NULL) || (keysymsPerKeycode < 2)
	    || (keyboardMapping[0] != XK_F13)
	    || (keyboardMapping[1] != XK_F14)
	    || (XKeycodeToKeysym(&x11wasm_browserDisplay.display,
		    changedMappingKeycode, 0) != XK_F13)
	    || (XKeycodeToKeysym(&x11wasm_browserDisplay.display,
		    changedMappingKeycode, 1) != XK_F14)
	    || (XLookupKeysym(&lookupEvent, 0) != XK_F13)
	    || (XLookupKeysym(&lookupEvent, 1) != XK_F14)
	    || (XKeysymToKeycode(&x11wasm_browserDisplay.display, XK_F13)
		    != changedMappingKeycode)) {
	goto cleanup;
    }
    XFree(keyboardMapping);
    keyboardMapping = NULL;
    unicodeSnowmanKeycode = XKeysymToKeycode(&x11wasm_browserDisplay.display,
	    unicodeSnowman);
    keyboardMapping = XGetKeyboardMapping(&x11wasm_browserDisplay.display,
	    unicodeSnowmanKeycode, 1, &keysymsPerKeycode);
    if ((unicodeSnowmanKeycode == 0) || (keyboardMapping == NULL)
	    || (keysymsPerKeycode < 1)
	    || (keyboardMapping[0] != unicodeSnowman)) {
	goto cleanup;
    }
    XFree(keyboardMapping);
    keyboardMapping = NULL;
    oldKeyboardMapSerial = x11wasm_browserDisplay.keyboardMapSerial;
    mappingEvent.request = MappingKeyboard;
    mappingEvent.first_keycode = unicodeSnowmanKeycode;
    mappingEvent.count = 1;
    if ((XRefreshKeyboardMapping(&mappingEvent) != Success)
	    || (x11wasm_browserDisplay.keyboardMapSerial <= oldKeyboardMapSerial)
	    || (XKeycodeToKeysym(&x11wasm_browserDisplay.display,
		    unicodeSnowmanKeycode, 0) == unicodeSnowman)) {
	goto cleanup;
    }
    unicodeSnowmanKeycode = XKeysymToKeycode(&x11wasm_browserDisplay.display,
	    unicodeSnowman);
    keyboardMapping = XGetKeyboardMapping(&x11wasm_browserDisplay.display,
	    unicodeSnowmanKeycode, 1, &keysymsPerKeycode);
    if ((unicodeSnowmanKeycode == 0) || (keyboardMapping == NULL)
	    || (keysymsPerKeycode < 1)
	    || (keyboardMapping[0] != unicodeSnowman)) {
	goto cleanup;
    }
    XFree(keyboardMapping);
    keyboardMapping = NULL;
    if ((XStringToKeysym("U2603") != unicodeSnowman)
	    || (XKeysymToString(unicodeSnowman) == NULL)
	    || (strcmp(XKeysymToString(unicodeSnowman), "U2603") != 0)
	    || (XStringToKeysym("U0001F600")
		!= (KeySym)(X11_WASM_UNICODE_KEYSYM_BASE | 0x1f600U))
	    || (strcmp(XKeysymToString((KeySym)(X11_WASM_UNICODE_KEYSYM_BASE
		    | 0x1f600U)), "U0001F600") != 0)
	    || (XStringToKeysym("U00E9") != (KeySym)0x00e9U)
	    || (XStringToKeysym("eacute") != (KeySym)0x00e9U)
	    || (strcmp(XKeysymToString((KeySym)0x00e9U), "eacute") != 0)
	    || (XStringToKeysym("adiaeresis") != (KeySym)0x00e4U)
	    || (strcmp(XKeysymToString((KeySym)0x00e4U), "adiaeresis") != 0)
	    || (XStringToKeysym("dead_acute") != (KeySym)0xfe51U)
	    || (strcmp(XKeysymToString((KeySym)0xfe51U), "dead_acute") != 0)
	    || (XStringToKeysym("XF86AudioRaiseVolume")
		    != (KeySym)0x1008ff13UL)
	    || (strcmp(XKeysymToString((KeySym)0x1008ff13UL),
		    "XF86AudioRaiseVolume") != 0)
	    || (XStringToKeysym("U0021") != XK_exclam)
	    || (strcmp(XKeysymToString(XK_exclam), "exclam") != 0)
	    || (XStringToKeysym("U0001") != NoSymbol)
	    || (XStringToKeysym("U007F") != NoSymbol)
	    || (XStringToKeysym("U00110000") != NoSymbol)
	    || (XStringToKeysym("0x1008ffff") != (KeySym)0x1008ffffUL)
	    || (XStringToKeysym("0x") != NoSymbol)
	    || (XStringToKeysym("0x100000000") != NoSymbol)) {
	goto cleanup;
    }
    XConvertCase(XK_A, &lowerKeySym, &upperKeySym);
    if ((lowerKeySym != XK_a) || (upperKeySym != XK_A)) {
	goto cleanup;
    }
    XConvertCase(XK_z, &lowerKeySym, &upperKeySym);
    if ((lowerKeySym != XK_z) || (upperKeySym != XK_Z)) {
	goto cleanup;
    }
    XConvertCase(XK_Eacute, &lowerKeySym, &upperKeySym);
    if ((lowerKeySym != XK_eacute) || (upperKeySym != XK_Eacute)) {
	goto cleanup;
    }
    XConvertCase(XK_oslash, &lowerKeySym, &upperKeySym);
    if ((lowerKeySym != XK_oslash) || (upperKeySym != XK_Oslash)) {
	goto cleanup;
    }
    XConvertCase(XK_THORN, &lowerKeySym, &upperKeySym);
    if ((lowerKeySym != XK_thorn) || (upperKeySym != XK_THORN)) {
	goto cleanup;
    }
    XConvertCase(XK_multiply, &lowerKeySym, &upperKeySym);
    if ((lowerKeySym != XK_multiply) || (upperKeySym != XK_multiply)) {
	goto cleanup;
    }
    upperKeySym = NoSymbol;
    XConvertCase(XK_B, NULL, &upperKeySym);
    if (upperKeySym != XK_B) {
	goto cleanup;
    }
    lowerKeySym = NoSymbol;
    XConvertCase(XK_b, &lowerKeySym, NULL);
    if (lowerKeySym != XK_b) {
	goto cleanup;
    }
    image16 = XCreateImage(&x11wasm_browserDisplay.display, &visual16, 16, ZPixmap, 0,
	    (char *)image16Data, 3, 1, 32, 0);
    invalidFormatImage = XCreateImage(&x11wasm_browserDisplay.display,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 24, 99, 0, NULL,
	    1, 1, 32, 0);
    invalidDepthImage = XCreateImage(&x11wasm_browserDisplay.display,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 0, ZPixmap, 0, NULL,
	    1, 1, 32, 0);
    invalidXYBitmapDepthImage = XCreateImage(&x11wasm_browserDisplay.display,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 8, XYBitmap, 0, NULL,
	    1, 1, 32, 0);
    invalidOffsetImage = XCreateImage(&x11wasm_browserDisplay.display,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 1, XYBitmap, -1, NULL,
	    1, 1, 32, 0);
    invalidBitmapPadImage = XCreateImage(&x11wasm_browserDisplay.display,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 24, ZPixmap, 0, NULL,
	    1, 1, 24, 0);
    shortStrideImage = XCreateImage(&x11wasm_browserDisplay.display,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 16, ZPixmap, 0, NULL,
	    3, 1, 32, 2);
    bitmapImage = XCreateImage(&x11wasm_browserDisplay.display,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 1, XYBitmap, 0,
	    (char *)bitmapImageData, 17, 1, 32, 0);
    if ((image16 == NULL) || (invalidFormatImage != NULL)
	    || (invalidDepthImage != NULL)
	    || (invalidXYBitmapDepthImage != NULL)
	    || (invalidOffsetImage != NULL)
	    || (invalidBitmapPadImage != NULL)
	    || (shortStrideImage != NULL)
	    || (bitmapImage == NULL)
	    || (image16->bits_per_pixel != 16)
	    || (image16->bytes_per_line != 8)
	    || (image16->red_mask != 0xf800)
	    || (image16->green_mask != 0x07e0)
	    || (image16->blue_mask != 0x001f)
	    || (bitmapImage->bits_per_pixel != 1)
	    || (bitmapImage->bytes_per_line != 4)
	    || (XPutPixel(image16, 0, 0, 0xf800UL) == 0)
	    || (XPutPixel(image16, 1, 0, 0x07e0UL) == 0)
	    || (XPutPixel(image16, 2, 0, 0x001fUL) == 0)
	    || (XPutPixel(bitmapImage, 16, 0, 1UL) == 0)
	    || (XGetPixel(image16, 0, 0) != 0xf800UL)
	    || (XGetPixel(image16, 1, 0) != 0x07e0UL)
	    || (XGetPixel(image16, 2, 0) != 0x001fUL)
	    || (XGetPixel(bitmapImage, 16, 0) != 1UL)
	    || (bitmapImageData[2] != 1U)) {
	goto cleanup;
    }
    memset(stackImageData, 0, sizeof(stackImageData));
    memset(&stackImage, 0, sizeof(stackImage));
    stackImage.width = 2;
    stackImage.height = 1;
    stackImage.format = ZPixmap;
    stackImage.data = (char *)stackImageData;
    stackImage.byte_order = LSBFirst;
    stackImage.bitmap_bit_order = LSBFirst;
    stackImage.depth = DefaultDepth(&x11wasm_browserDisplay.display,
	    DefaultScreen(&x11wasm_browserDisplay.display));
    memset(&invalidStackImage, 0, sizeof(invalidStackImage));
    invalidStackImage.width = 2;
    invalidStackImage.height = 1;
    invalidStackImage.format = XYBitmap;
    invalidStackImage.depth = 8;
    invalidStackImage.byte_order = LSBFirst;
    invalidStackImage.bitmap_bit_order = LSBFirst;
    memset(&invalidBitsImage, 0, sizeof(invalidBitsImage));
    invalidBitsImage.width = 2;
    invalidBitsImage.height = 1;
    invalidBitsImage.format = ZPixmap;
    invalidBitsImage.depth = 8;
    invalidBitsImage.bits_per_pixel = 7;
    invalidBitsImage.byte_order = LSBFirst;
    invalidBitsImage.bitmap_bit_order = LSBFirst;
    if ((XInitImage(NULL) != 0) || (XInitImage(&invalidStackImage) != 0)
	    || (XInitImage(&invalidBitsImage) != 0)
	    || (XInitImage(&stackImage) == 0)
	    || (stackImage.bits_per_pixel != BrowserImageBitsPerPixel(
		    (unsigned int)stackImage.depth))
	    || (stackImage.bytes_per_line != BrowserImageBytesPerLine(
		    2U, stackImage.bits_per_pixel, stackImage.bitmap_pad))
	    || (stackImage.f.get_pixel == NULL)) {
	goto cleanup;
    }
    memset(&stackImage.f, 0, sizeof(stackImage.f));
    if ((_XInitImageFuncPtrs(NULL) != Success)
	    || (_XInitImageFuncPtrs(&stackImage) != Success)
	    || (stackImage.f.get_pixel == NULL)
	    || (XPutPixel(&stackImage, 0, 0, 0x123456UL) == 0)
	    || (XPutPixel(&stackImage, 1, 0, 0xabcdefUL) == 0)
	    || (XGetPixel(&stackImage, 0, 0) != 0x123456UL)
	    || (XGetPixel(&stackImage, 1, 0) != 0xabcdefUL)) {
	goto cleanup;
    }
    stackImagePixmap = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 2, 1,
	    (unsigned int)stackImage.depth);
    if ((stackImagePixmap == None)
	    || (XPutImage(&x11wasm_browserDisplay.display, stackImagePixmap, NULL,
		    &stackImage, 0, 0, 0, 0, 2, 1) != Success)) {
	goto cleanup;
    }
    stackImageReadback = XGetImage(&x11wasm_browserDisplay.display, stackImagePixmap,
	    0, 0, 2, 1, AllPlanes, ZPixmap);
    if ((stackImageReadback == NULL)
	    || (XGetPixel(stackImageReadback, 0, 0) != 0x123456UL)
	    || (XGetPixel(stackImageReadback, 1, 0) != 0xabcdefUL)) {
	goto cleanup;
    }
    subImage16 = XSubImage(image16, 1, 0, 2, 1);
    subBitmapImage = XSubImage(bitmapImage, 16, 0, 1, 1);
    if ((subImage16 == NULL) || (subBitmapImage == NULL)
	    || (subImage16->width != 2) || (subImage16->height != 1)
	    || (subImage16->bits_per_pixel != 16)
	    || (subBitmapImage->width != 1) || (subBitmapImage->height != 1)
	    || (subBitmapImage->bits_per_pixel != 1)
	    || (XGetPixel(subImage16, 0, 0) != 0x07e0UL)
	    || (XGetPixel(subImage16, 1, 0) != 0x001fUL)
	    || (XGetPixel(subBitmapImage, 0, 0) != 1UL)
	    || (XAddPixel(subImage16, 1) != Success)
	    || (XAddPixel(subBitmapImage, 1) != Success)
	    || (XGetPixel(subImage16, 0, 0) != 0x07e1UL)
	    || (XGetPixel(subImage16, 1, 0) != 0x0020UL)
	    || (XGetPixel(subBitmapImage, 0, 0) != 0UL)) {
	goto cleanup;
    }
    (void)XDestroyImage(subImage16);
    subImage16 = NULL;
    (void)XDestroyImage(subBitmapImage);
    subBitmapImage = NULL;
    memset(image16Data, 0, sizeof(image16Data));
    image16->byte_order = MSBFirst;
    image16->xoffset = 1;
    memset(bitmapImageData, 0, sizeof(bitmapImageData));
    memset(xyPixmapData, 0, sizeof(xyPixmapData));
    bitmapImage->bitmap_bit_order = MSBFirst;
    bitmapImage->xoffset = 1;
    if ((XPutPixel(image16, 0, 0, 0x1234UL) == 0)
	    || (XGetPixel(image16, 0, 0) != 0x1234UL)
	    || (image16Data[0] != 0x12U)
	    || (image16Data[1] != 0x34U)
	    || (XPutPixel(bitmapImage, 0, 0, 1UL) == 0)
	    || (XGetPixel(bitmapImage, 0, 0) != 1UL)
	    || (bitmapImageData[3] != 0x40U)) {
	goto cleanup;
    }
    if (!XInitImage(&nibbleImage) || nibbleImage.bytes_per_line != 2
            || XGetPixel(&nibbleImage, 0, 0) != 0xa
            || XGetPixel(&nibbleImage, 1, 0) != 0xb
            || !XPutPixel(&nibbleImage, 2, 0, 1) || nibbleData[1] != 0x1d) {
        goto cleanup;
    }
    nibbleImage.byte_order = LSBFirst;
    if (XGetPixel(&nibbleImage, 0, 0) != 0xb
            || XGetPixel(&nibbleImage, 1, 0) != 0xa
            || !XPutPixel(&nibbleImage, 2, 0, 2) || nibbleData[1] != 0x12) {
        goto cleanup;
    }
    xyPixmapImage = XCreateImage(&x11wasm_browserDisplay.display,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 3, XYPixmap, 0,
	    (char *)xyPixmapData, 3, 1, 8, 0);
    if ((xyPixmapImage == NULL)
	    || (xyPixmapImage->bits_per_pixel != 1)
	    || (xyPixmapImage->bytes_per_line != 1)
	    || (XPutPixel(xyPixmapImage, 0, 0, 5UL) == 0)
	    || (XPutPixel(xyPixmapImage, 1, 0, 2UL) == 0)
	    || (XPutPixel(xyPixmapImage, 2, 0, 7UL) == 0)
	    || (XGetPixel(xyPixmapImage, 0, 0) != 5UL)
	    || (XGetPixel(xyPixmapImage, 1, 0) != 2UL)
	    || (XGetPixel(xyPixmapImage, 2, 0) != 7UL)
	    || (xyPixmapData[0] != 0x05U)
	    || (xyPixmapData[1] != 0x06U)
	    || (xyPixmapData[2] != 0x05U)) {
	goto cleanup;
    }
    subXYPixmapImage = XSubImage(xyPixmapImage, 1, 0, 2, 1);
    if ((subXYPixmapImage == NULL)
	    || (subXYPixmapImage->format != XYPixmap)
	    || (subXYPixmapImage->bits_per_pixel != 1)
	    || (XGetPixel(subXYPixmapImage, 0, 0) != 2UL)
	    || (XGetPixel(subXYPixmapImage, 1, 0) != 7UL)) {
	goto cleanup;
    }
    xyBitmapData[0] = 0x01U;
    xyBitmapPixmap = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 2, 1,
	    (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)));
    xyBitmapGC = (xyBitmapPixmap != None)
	    ? XCreateGC(&x11wasm_browserDisplay.display, xyBitmapPixmap, 0, NULL)
	    : NULL;
    xyBitmapImage = XCreateImage(&x11wasm_browserDisplay.display,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 1, XYBitmap, 0,
	    (char *)xyBitmapData, 2, 1, 8, 1);
    if ((xyBitmapPixmap == None) || (xyBitmapGC == NULL)
	    || (xyBitmapImage == NULL)
	    || (XSetForeground(&x11wasm_browserDisplay.display, xyBitmapGC, 0xff0000UL)
		    != Success)
	    || (XSetBackground(&x11wasm_browserDisplay.display, xyBitmapGC, 0x0000ffUL)
		    != Success)
	    || (XPutImage(&x11wasm_browserDisplay.display, xyBitmapPixmap, xyBitmapGC,
		    xyBitmapImage, 0, 0, 0, 0, 2, 1) != Success)) {
	goto cleanup;
    }
    xyBitmapReadback = XGetImage(&x11wasm_browserDisplay.display, xyBitmapPixmap,
	    0, 0, 2, 1, AllPlanes, ZPixmap);
    if ((xyBitmapReadback == NULL)
	    || (XGetPixel(xyBitmapReadback, 0, 0) != 0xff0000UL)
	    || (XGetPixel(xyBitmapReadback, 1, 0) != 0x0000ffUL)) {
	goto cleanup;
    }
    xyPixmapReadback = XGetImage(&x11wasm_browserDisplay.display, xyBitmapPixmap,
	    0, 0, 2, 1, AllPlanes, XYPixmap);
    if ((xyPixmapReadback == NULL)
	    || (xyPixmapReadback->format != XYPixmap)
	    || (xyPixmapReadback->bits_per_pixel != 1)
	    || (XGetPixel(xyPixmapReadback, 0, 0) != 0xff0000UL)
	    || (XGetPixel(xyPixmapReadback, 1, 0) != 0x0000ffUL)) {
	goto cleanup;
    }
    xyPixmapWindow = XCreateSimpleWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 2, 1, 0, 0UL, 0UL);
    xyPixmapWindowGC = (xyPixmapWindow != None)
	    ? XCreateGC(&x11wasm_browserDisplay.display, xyPixmapWindow, 0, NULL)
	    : NULL;
    if ((xyPixmapWindow == None) || (xyPixmapWindowGC == NULL)
	    || (XMapWindow(&x11wasm_browserDisplay.display, xyPixmapWindow) != Success)
	    || (XSetForeground(&x11wasm_browserDisplay.display, xyPixmapWindowGC,
		    0x123456UL) != Success)
	    || (XSetBackground(&x11wasm_browserDisplay.display, xyPixmapWindowGC,
		    0xabcdefUL) != Success)
	    || (XPutImage(&x11wasm_browserDisplay.display, xyPixmapWindow,
		    xyPixmapWindowGC, xyBitmapImage, 0, 0, 0, 0, 2, 1)
		    != Success)) {
	goto cleanup;
    }
    xyPixmapWindowReadback = XGetImage(&x11wasm_browserDisplay.display, xyPixmapWindow,
	    0, 0, 2, 1, AllPlanes, XYPixmap);
    if ((xyPixmapWindowReadback == NULL)
	    || (xyPixmapWindowReadback->format != XYPixmap)
	    || (XGetPixel(xyPixmapWindowReadback, 0, 0) != 0x123456UL)
	    || (XGetPixel(xyPixmapWindowReadback, 1, 0) != 0xabcdefUL)) {
	goto cleanup;
    }
    if (XPutImage(&x11wasm_browserDisplay.display, xyPixmapWindow, xyPixmapWindowGC,
	    xyPixmapReadback, 0, 0, 0, 0, 2, 1) != Success) {
	goto cleanup;
    }
    (void)XDestroyImage(xyPixmapWindowReadback);
    xyPixmapWindowReadback = NULL;
    xyPixmapWindowReadback = XGetImage(&x11wasm_browserDisplay.display, xyPixmapWindow,
	    0, 0, 2, 1, AllPlanes, ZPixmap);
    if ((xyPixmapWindowReadback == NULL)
	    || (XGetPixel(xyPixmapWindowReadback, 0, 0) != 0xff0000UL)
	    || (XGetPixel(xyPixmapWindowReadback, 1, 0) != 0x0000ffUL)) {
	goto cleanup;
    }
    if ((XSetForeground(&x11wasm_browserDisplay.display, xyBitmapGC, 0xaabbccUL)
	    != Success)
	    || (XSetBackground(&x11wasm_browserDisplay.display, xyBitmapGC, 0x445566UL)
		    != Success)
	    || (XSetPlaneMask(&x11wasm_browserDisplay.display, xyBitmapGC, 0x00ff00UL)
		    != Success)
	    || (XPutImage(&x11wasm_browserDisplay.display, xyBitmapPixmap, xyBitmapGC,
		    xyBitmapImage, 0, 0, 0, 0, 2, 1) != Success)) {
	goto cleanup;
    }
    (void)XDestroyImage(xyBitmapReadback);
    xyBitmapReadback = NULL;
    xyBitmapReadback = XGetImage(&x11wasm_browserDisplay.display, xyBitmapPixmap,
	    0, 0, 2, 1, AllPlanes, ZPixmap);
    if ((xyBitmapReadback == NULL)
	    || (XGetPixel(xyBitmapReadback, 0, 0) != 0xffbb00UL)
	    || (XGetPixel(xyBitmapReadback, 1, 0) != 0x0055ffUL)) {
	goto cleanup;
    }
    (void)XDestroyImage(xyPixmapReadback);
    xyPixmapReadback = NULL;
    xyPixmapReadback = XGetImage(&x11wasm_browserDisplay.display, xyBitmapPixmap,
	    0, 0, 2, 1, 0x00ff00UL, XYPixmap);
    if ((xyPixmapReadback == NULL)
	    || (xyPixmapReadback->depth != 8)
	    || (XGetPixel(xyPixmapReadback, 0, 0) != 0xbbUL)
	    || (XGetPixel(xyPixmapReadback, 1, 0) != 0x55UL)) {
	goto cleanup;
    }
    if ((XSetForeground(&x11wasm_browserDisplay.display, xyBitmapGC, 0xff0000UL)
	    != Success)
	    || (XSetBackground(&x11wasm_browserDisplay.display, xyBitmapGC, 0x0000ffUL)
		    != Success)
	    || (XSetPlaneMask(&x11wasm_browserDisplay.display, xyBitmapGC, AllPlanes)
		    != Success)
	    || (XPutImage(&x11wasm_browserDisplay.display, xyBitmapPixmap, xyBitmapGC,
		    xyBitmapImage, 0, 0, 0, 0, 2, 1) != Success)) {
	goto cleanup;
    }
    (void)XDestroyImage(xyBitmapReadback);
    xyBitmapReadback = NULL;
    xyBitmapReadback = XGetImage(&x11wasm_browserDisplay.display, xyBitmapPixmap,
	    0, 0, 2, 1, AllPlanes, ZPixmap);
    if ((xyBitmapReadback == NULL)
	    || (XGetPixel(xyBitmapReadback, 0, 0) != 0xff0000UL)
	    || (XGetPixel(xyBitmapReadback, 1, 0) != 0x0000ffUL)) {
	goto cleanup;
    }
    (void)XDestroyImage(xyPixmapReadback);
    xyPixmapReadback = NULL;
    xyPixmapReadback = XGetImage(&x11wasm_browserDisplay.display, xyBitmapPixmap,
	    0, 0, 2, 1, 1UL, XYPixmap);
    if ((xyPixmapReadback == NULL)
	    || (xyPixmapReadback->depth != 1)
	    || (XGetPixel(xyPixmapReadback, 0, 0) != 0UL)
	    || (XGetPixel(xyPixmapReadback, 1, 0) != 1UL)) {
	goto cleanup;
    }
    (void)XDestroyImage(xyPixmapReadback);
    xyPixmapReadback = NULL;
    xyPixmapReadback = XGetImage(&x11wasm_browserDisplay.display, xyBitmapPixmap,
	    0, 0, 2, 1, 0UL, XYPixmap);
    if (xyPixmapReadback != NULL) {
	goto cleanup;
    }
    xyBitmapSubImage = XCreateImage(&x11wasm_browserDisplay.display,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)),
	    (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), ZPixmap, 0,
	    (char *)xyBitmapSubImageData, 2, 1, 32, 0);
    if ((xyBitmapSubImage == NULL)
	    || (XGetSubImage(&x11wasm_browserDisplay.display,
		    (Drawable)xyBitmapPixmap, 0, 0, 2, 1, AllPlanes,
		    ZPixmap, xyBitmapSubImage, 0, 0) != xyBitmapSubImage)
	    || (XGetPixel(xyBitmapSubImage, 0, 0) != 0xff0000UL)
	    || (XGetPixel(xyBitmapSubImage, 1, 0) != 0x0000ffUL)) {
	goto cleanup;
    }
    bitmapDataPixmap = XCreatePixmapFromBitmapData(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, (char *)xyBitmapData, 2, 1,
	    0x0a0b0cUL, 0x010203UL,
	    (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)));
    if (bitmapDataPixmap == None) {
	goto cleanup;
    }
    bitmapDataReadback = XGetImage(&x11wasm_browserDisplay.display, bitmapDataPixmap,
	    0, 0, 2, 1, AllPlanes, ZPixmap);
    if ((bitmapDataReadback == NULL)
	    || (XGetPixel(bitmapDataReadback, 0, 0) != 0x0a0b0cUL)
	    || (XGetPixel(bitmapDataReadback, 1, 0) != 0x010203UL)) {
	goto cleanup;
    }
    copyGCValues.graphics_exposures = False;
    if (XChangeGC(&x11wasm_browserDisplay.display, xyBitmapGC,
	    GCGraphicsExposures, &copyGCValues) != Success) {
	goto cleanup;
    }
    (void)XDestroyImage(xyBitmapReadback);
    xyBitmapReadback = NULL;
    if (XCopyArea(&x11wasm_browserDisplay.display, (Drawable)xyBitmapPixmap,
	    (Drawable)xyBitmapPixmap, xyBitmapGC, 0, 0, 1, 1, 1, 0)
	    != Success) {
	goto cleanup;
    }
    xyBitmapReadback = XGetImage(&x11wasm_browserDisplay.display, xyBitmapPixmap,
	    0, 0, 2, 1, AllPlanes, ZPixmap);
    if ((xyBitmapReadback == NULL)
	    || (XGetPixel(xyBitmapReadback, 0, 0) != 0xff0000UL)
	    || (XGetPixel(xyBitmapReadback, 1, 0) != 0xff0000UL)) {
	goto cleanup;
    }
    if ((XSetForeground(&x11wasm_browserDisplay.display, xyBitmapGC, 0x112233UL)
	    != Success)
	    || (XSetBackground(&x11wasm_browserDisplay.display, xyBitmapGC, 0x445566UL)
		    != Success)
	    || (XPutImage(&x11wasm_browserDisplay.display, xyBitmapPixmap, xyBitmapGC,
		    xyBitmapImage, 0, 0, 0, 0, 2, 1) != Success)
	    || (XSetPlaneMask(&x11wasm_browserDisplay.display, xyBitmapGC, 0x00ff00UL)
		    != Success)
	    || (XCopyArea(&x11wasm_browserDisplay.display, (Drawable)xyBitmapPixmap,
		    (Drawable)xyBitmapPixmap, xyBitmapGC, 0, 0, 1, 1, 1, 0)
		    != Success)) {
	goto cleanup;
    }
    (void)XDestroyImage(xyBitmapReadback);
    xyBitmapReadback = NULL;
    xyBitmapReadback = XGetImage(&x11wasm_browserDisplay.display, xyBitmapPixmap,
	    0, 0, 2, 1, AllPlanes, ZPixmap);
    if ((xyBitmapReadback == NULL)
	    || (XGetPixel(xyBitmapReadback, 0, 0) != 0x112233UL)
	    || (XGetPixel(xyBitmapReadback, 1, 0) != 0x442266UL)) {
	goto cleanup;
    }
    if ((XSetForeground(&x11wasm_browserDisplay.display, xyBitmapGC, 0xff0000UL)
	    != Success)
	    || (XSetBackground(&x11wasm_browserDisplay.display, xyBitmapGC, 0xff0000UL)
		    != Success)
	    || (XSetPlaneMask(&x11wasm_browserDisplay.display, xyBitmapGC, AllPlanes)
		    != Success)
	    || (XPutImage(&x11wasm_browserDisplay.display, xyBitmapPixmap, xyBitmapGC,
		    xyBitmapImage, 0, 0, 0, 0, 2, 1) != Success)) {
	goto cleanup;
    }
    (void)XDestroyImage(xyBitmapReadback);
    xyBitmapReadback = NULL;
    xyBitmapReadback = XGetImage(&x11wasm_browserDisplay.display, xyBitmapPixmap,
	    0, 0, 2, 1, AllPlanes, ZPixmap);
    if ((xyBitmapReadback == NULL)
	    || (XGetPixel(xyBitmapReadback, 0, 0) != 0xff0000UL)
	    || (XGetPixel(xyBitmapReadback, 1, 0) != 0xff0000UL)) {
	goto cleanup;
    }
    copyGCValues.foreground = 0x00ff00UL;
    copyGCValues.background = 0x0000ffUL;
    if ((XChangeGC(&x11wasm_browserDisplay.display, xyBitmapGC,
		    GCForeground | GCBackground, &copyGCValues) != Success)
	    || (XCopyPlane(&x11wasm_browserDisplay.display, (Drawable)xyBitmapPixmap,
		    (Drawable)xyBitmapPixmap, xyBitmapGC, 0, 0, 1, 1, 1, 0,
		    0x800000UL) != Success)) {
	goto cleanup;
    }
    (void)XDestroyImage(xyBitmapReadback);
    xyBitmapReadback = NULL;
    xyBitmapReadback = XGetImage(&x11wasm_browserDisplay.display, xyBitmapPixmap,
	    0, 0, 2, 1, AllPlanes, ZPixmap);
    if ((xyBitmapReadback == NULL)
	    || (XGetPixel(xyBitmapReadback, 0, 0) != 0xff0000UL)
	    || (XGetPixel(xyBitmapReadback, 1, 0) != 0x00ff00UL)) {
	goto cleanup;
    }
    if ((XSetState(&x11wasm_browserDisplay.display, xyBitmapGC, 0x010203UL,
		    0x040506UL, GXinvert, 0x00ffffUL) != Success)
	    || (XSetPlaneMask(&x11wasm_browserDisplay.display, xyBitmapGC,
		    0x0000ffUL) != Success)
	    || (XSetGraphicsExposures(&x11wasm_browserDisplay.display, xyBitmapGC,
		    False) != Success)
	    || (XSetSubwindowMode(&x11wasm_browserDisplay.display, xyBitmapGC,
		    IncludeInferiors) != Success)
	    || (XGetGCValues(&x11wasm_browserDisplay.display, xyBitmapGC,
		    GCForeground | GCBackground | GCFunction | GCPlaneMask
		    | GCGraphicsExposures | GCSubwindowMode,
		    &stateGCValues) != True)
	    || (stateGCValues.foreground != 0x010203UL)
	    || (stateGCValues.background != 0x040506UL)
	    || (stateGCValues.function != GXinvert)
	    || (stateGCValues.plane_mask != 0x0000ffUL)
	    || (stateGCValues.graphics_exposures != False)
	    || (stateGCValues.subwindow_mode != IncludeInferiors)) {
	goto cleanup;
    }
    regionA = XCreateRegion();
    regionB = XCreateRegion();
    regionC = XCreateRegion();
    if ((regionA == NULL) || (regionB == NULL) || (regionC == NULL)
	    || !XEmptyRegion(regionA) || !XEqualRegion(regionA, regionB)
	    || XPointInRegion(regionA, 2, 3)
	    || !XEqualRegion(NULL, regionC)) {
	goto cleanup;
    }
    BrowserSetRectangleBounds(&regionRect, (int)SHRT_MAX + 1,
	    (int)SHRT_MIN - 1, (int)SHRT_MAX + 4, (int)SHRT_MIN + 3);
    if ((regionRect.x != SHRT_MAX) || (regionRect.y != SHRT_MIN)
	    || (regionRect.width != 3) || (regionRect.height != 4)) {
	goto cleanup;
    }
    BrowserSetRectangleBounds(&regionRect, 2, 3, 12, 11);
    (void)XUnionRectWithRegion(&regionRect, regionA, regionA);
    if (XEmptyRegion(regionA)
	    || !XPointInRegion(regionA, 2, 3)
	    || !XPointInRegion(regionA, 11, 10)
	    || XPointInRegion(regionA, 12, 10)
	    || XPointInRegion(regionA, 11, 11)
	    || (XRectInRegion(regionA, 2, 3, 10, 8) != RectangleIn)
	    || (XRectInRegion(regionA, 1, 3, 10, 8) != RectanglePart)
	    || (XRectInRegion(regionA, 12, 3, 1, 1) != RectangleOut)
	    || (XRectInRegion(regionA, 2, 3, 0, 8) != RectangleOut)
	    || XEqualRegion(regionA, regionB)) {
	goto cleanup;
    }
    BrowserSetRectangleBounds(&regionRect, 2, 3, 7, 11);
    (void)XUnionRectWithRegion(&regionRect, regionB, regionB);
    BrowserSetRectangleBounds(&regionRect, 7, 3, 12, 11);
    (void)XUnionRectWithRegion(&regionRect, regionB, regionB);
    if (!XEqualRegion(regionA, regionB)) {
	goto cleanup;
    }
    if ((XRectInRegion(regionB, 2, 3, 10, 8) != RectangleIn)
	    || (XRectInRegion(regionB, 6, 3, 2, 8) != RectangleIn)) {
	goto cleanup;
    }
    (void)XOffsetRegion(regionB, 1, 0);
    if (XEqualRegion(regionA, regionB)
	    || XPointInRegion(regionB, 2, 3)
	    || !XPointInRegion(regionB, 12, 10)) {
	goto cleanup;
    }
    (void)XOffsetRegion(regionB, -1, 0);
    (void)XUnionRegion(regionA, NULL, regionC);
    if (!XEqualRegion(regionA, regionB)
	    || !XEqualRegion(regionA, regionC)) {
	goto cleanup;
    }
    (void)XSubtractRegion(regionC, regionC, regionC);
    BrowserSetRectangleBounds(&regionRect, 1, 2, 3, 4);
    (void)XUnionRectWithRegion(&regionRect, regionC, regionC);
    (void)XOffsetRegion(regionC, SHRT_MAX, SHRT_MAX);
    (void)XClipBox(regionC, &regionRect);
    if ((regionRect.x != SHRT_MAX) || (regionRect.y != SHRT_MAX)
	    || (regionRect.width != 2) || (regionRect.height != 2)) {
	goto cleanup;
    }
    (void)XSubtractRegion(regionC, regionC, regionC);
    BrowserSetRectangleBounds(&regionRect, -1, -2, 1, 1);
    (void)XUnionRectWithRegion(&regionRect, regionC, regionC);
    (void)XOffsetRegion(regionC, SHRT_MIN, SHRT_MIN);
    (void)XClipBox(regionC, &regionRect);
    if ((regionRect.x != SHRT_MIN) || (regionRect.y != SHRT_MIN)
	    || (regionRect.width != 2) || (regionRect.height != 3)) {
	goto cleanup;
    }
    (void)XSubtractRegion(regionC, regionC, regionC);
    (void)XXorRegion(regionA, regionB, regionC);
    if (!XEmptyRegion(regionC)) {
	goto cleanup;
    }
    (void)XSubtractRegion(regionB, regionB, regionB);
    BrowserSetRectangleBounds(&regionRect, 7, 3, 15, 11);
    (void)XUnionRectWithRegion(&regionRect, regionB, regionB);
    (void)XXorRegion(regionA, regionB, regionC);
    if (!XPointInRegion(regionC, 2, 3)
	    || XPointInRegion(regionC, 8, 4)
	    || !XPointInRegion(regionC, 14, 10)) {
	goto cleanup;
    }
    (void)XXorRegion(regionA, regionB, regionA);
    if (!XEqualRegion(regionA, regionC)) {
	goto cleanup;
    }
    (void)XSubtractRegion(regionB, regionB, regionB);
    (void)XXorRegion(regionA, regionB, regionC);
    if (!XEqualRegion(regionA, regionC)) {
	goto cleanup;
    }
    (void)XSubtractRegion(regionA, regionA, regionA);
    BrowserSetRectangleBounds(&regionRect, 10, 20, 20, 34);
    (void)XUnionRectWithRegion(&regionRect, regionA, regionA);
    (void)XShrinkRegion(regionA, 2, 3);
    if (!XPointInRegion(regionA, 12, 23)
	    || !XPointInRegion(regionA, 17, 30)
	    || XPointInRegion(regionA, 11, 23)
	    || XPointInRegion(regionA, 12, 22)
	    || XPointInRegion(regionA, 18, 30)
	    || XPointInRegion(regionA, 17, 31)) {
	goto cleanup;
    }
    (void)XShrinkRegion(regionA, -1, -2);
    if (!XPointInRegion(regionA, 11, 21)
	    || !XPointInRegion(regionA, 18, 32)
	    || XPointInRegion(regionA, 10, 21)
	    || XPointInRegion(regionA, 11, 20)
	    || XPointInRegion(regionA, 19, 32)
	    || XPointInRegion(regionA, 18, 33)) {
	goto cleanup;
    }
    (void)XShrinkRegion(regionA, 20, 0);
    if (!XEmptyRegion(regionA)) {
	goto cleanup;
    }
    polygonPoints[0].x = 2;
    polygonPoints[0].y = 3;
    polygonPoints[1].x = 12;
    polygonPoints[1].y = 3;
    polygonPoints[2].x = 12;
    polygonPoints[2].y = 11;
    polygonPoints[3].x = 2;
    polygonPoints[3].y = 11;
    polygonRegion = XPolygonRegion(polygonPoints, 4, EvenOddRule);
    memset(&polygonExtents, 0, sizeof(polygonExtents));
    (void)XClipBox(polygonRegion, &polygonExtents);
    if ((polygonRegion == NULL) || XEmptyRegion(polygonRegion)
	    || (polygonExtents.x != 2) || (polygonExtents.y != 3)
	    || (polygonExtents.width != 10)
	    || (polygonExtents.height != 8)
	    || !XPointInRegion(polygonRegion, 2, 3)
	    || !XPointInRegion(polygonRegion, 11, 10)
	    || XPointInRegion(polygonRegion, 12, 10)
	    || XPointInRegion(polygonRegion, 11, 11)) {
	goto cleanup;
    }
    XDestroyRegion(polygonRegion);
    polygonRegion = NULL;
    polygonPoints[0].x = 0;
    polygonPoints[0].y = 0;
    polygonPoints[1].x = 6;
    polygonPoints[1].y = 0;
    polygonPoints[2].x = 6;
    polygonPoints[2].y = 6;
    polygonPoints[3].x = 3;
    polygonPoints[3].y = 6;
    polygonPoints[4].x = 3;
    polygonPoints[4].y = 3;
    polygonPoints[5].x = 0;
    polygonPoints[5].y = 3;
    polygonRegion = XPolygonRegion(polygonPoints, 6, WindingRule);
    if ((polygonRegion == NULL) || XEmptyRegion(polygonRegion)
	    || !XPointInRegion(polygonRegion, 1, 1)
	    || !XPointInRegion(polygonRegion, 4, 4)
	    || XPointInRegion(polygonRegion, 1, 4)
	    || XPointInRegion(polygonRegion, 6, 5)) {
	goto cleanup;
    }
    XDestroyRegion(polygonRegion);
    polygonRegion = NULL;
    polygonRegion = XPolygonRegion(polygonPoints, 2, EvenOddRule);
    if ((polygonRegion == NULL) || !XEmptyRegion(polygonRegion)) {
	goto cleanup;
    }
    XDestroyRegion(polygonRegion);
    polygonRegion = NULL;
    modifierMap = XGetModifierMapping(&x11wasm_browserDisplay.display);
    if ((modifierMap == NULL) || (modifierMap->max_keypermod < 2)) {
	goto cleanup;
    }
    for (modifierIndex = 0;
	    modifierIndex < 8 * modifierMap->max_keypermod;
	    modifierIndex++) {
	KeyCode keycode = modifierMap->modifiermap[modifierIndex];
	int mapIndex = modifierIndex / modifierMap->max_keypermod;
	KeySym keySym;

	if (keycode == 0) {
	    continue;
	}
	keySym = XKeycodeToKeysym(&x11wasm_browserDisplay.display, keycode, 0);
	if ((keySym == XK_Mode_switch) && (mapIndex == Mod5MapIndex)) {
	    modeSwitchFound = 1;
	} else if (((keySym == XK_Alt_L) || (keySym == XK_Alt_R))
		&& (mapIndex == Mod1MapIndex)) {
	    altModifierCount++;
	} else if (((keySym == XK_Meta_L) || (keySym == XK_Meta_R))
		&& (mapIndex == Mod4MapIndex)) {
	    metaModifierCount++;
	} else if (((keySym == XK_Shift_L) || (keySym == XK_Shift_R))
		&& (mapIndex == ShiftMapIndex)) {
	    shiftModifierCount++;
	}
    }
    if (!modeSwitchFound || (altModifierCount < 2)
	    || (metaModifierCount < 2) || (shiftModifierCount < 2)) {
	goto cleanup;
    }
    XFreeModifiermap(modifierMap);
    modifierMap = XNewModifiermap(1);
    if ((modifierMap == NULL) || (modifierMap->max_keypermod != 1)
	    || (modifierMap->modifiermap == NULL)) {
	goto cleanup;
    }
    modifierMap = XInsertModifiermapEntry(modifierMap,
	    (KeyCode)X11_WASM_KEYCODE_SEMICOLON, Mod3MapIndex);
    modifierMap = XInsertModifiermapEntry(modifierMap,
	    (KeyCode)X11_WASM_KEYCODE_SEMICOLON, ShiftMapIndex);
    oldModifierMapSerial = x11wasm_browserDisplay.modifierMapSerial;
    if ((modifierMap == NULL)
	    || (XSetModifierMapping(&x11wasm_browserDisplay.display, modifierMap)
		    != MappingFailed)
	    || (x11wasm_browserDisplay.modifierMapSerial != oldModifierMapSerial)) {
	goto cleanup;
    }
    modifierMap = XDeleteModifiermapEntry(modifierMap,
	    (KeyCode)X11_WASM_KEYCODE_SEMICOLON, ShiftMapIndex);
    modifierMap = XInsertModifiermapEntry(modifierMap,
	    (KeyCode)X11_WASM_KEYCODE_EQUAL, Mod3MapIndex);
    modifierMap = XDeleteModifiermapEntry(modifierMap,
	    (KeyCode)X11_WASM_KEYCODE_SEMICOLON, Mod3MapIndex);
    oldModifierMapSerial = x11wasm_browserDisplay.modifierMapSerial;
    BrowserClearEventQueue();
    if ((modifierMap == NULL) || (modifierMap->max_keypermod != 2)
	    || (modifierMap->modifiermap[Mod3MapIndex
		    * modifierMap->max_keypermod] != X11_WASM_KEYCODE_EQUAL)
	    || (modifierMap->modifiermap[Mod3MapIndex
		    * modifierMap->max_keypermod + 1] != 0)
	    || (XSetModifierMapping(&x11wasm_browserDisplay.display, modifierMap)
		    != MappingSuccess)
	    || (x11wasm_browserDisplay.modifierMapSerial <= oldModifierMapSerial)) {
	goto cleanup;
    }
    memset(&mappingNotifyEvent, 0, sizeof(mappingNotifyEvent));
    if ((XNextEvent(&x11wasm_browserDisplay.display, &mappingNotifyEvent) != Success)
	    || (mappingNotifyEvent.type != MappingNotify)
	    || (mappingNotifyEvent.xmapping.request != MappingModifier)
	    || (mappingNotifyEvent.xmapping.first_keycode != 0)
	    || (mappingNotifyEvent.xmapping.count != 0)
	    || (XEventsQueued(&x11wasm_browserDisplay.display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    XFreeModifiermap(modifierMap);
    modifierMap = XGetModifierMapping(&x11wasm_browserDisplay.display);
    if ((modifierMap == NULL) || (modifierMap->max_keypermod != 2)
	    || (modifierMap->modifiermap[ShiftMapIndex
		    * modifierMap->max_keypermod] != 0)
	    || (modifierMap->modifiermap[Mod3MapIndex
		    * modifierMap->max_keypermod] != X11_WASM_KEYCODE_EQUAL)
	    || (modifierMap->modifiermap[Mod3MapIndex
		    * modifierMap->max_keypermod + 1] != 0)) {
	goto cleanup;
    }
    if (!BrowserQueueKeyEventFields(KeyPress, x11wasm_browserDisplay.rootWindow,
	    (KeyCode)X11_WASM_KEYCODE_EQUAL, XK_equal, 0, 0, 0,
	    CurrentTime, 0)) {
	goto cleanup;
    }
    modifierBusyKeyPressed = 1;
    BrowserClearEventQueue();
    oldModifierMapSerial = x11wasm_browserDisplay.modifierMapSerial;
    modifierMap->modifiermap[Mod3MapIndex * modifierMap->max_keypermod] =
	    X11_WASM_KEYCODE_SEMICOLON;
    if ((XSetModifierMapping(&x11wasm_browserDisplay.display, modifierMap)
		    != MappingBusy)
	    || (x11wasm_browserDisplay.modifierMapSerial != oldModifierMapSerial)
	    || (XEventsQueued(&x11wasm_browserDisplay.display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    if (!BrowserQueueKeyEventFields(KeyRelease, x11wasm_browserDisplay.rootWindow,
	    (KeyCode)X11_WASM_KEYCODE_EQUAL, XK_equal, 0, 0, 0,
	    CurrentTime, 0)) {
	goto cleanup;
    }
    modifierBusyKeyPressed = 0;
    BrowserClearEventQueue();
    XFreeModifiermap(modifierMap);
    modifierMap = XGetModifierMapping(&x11wasm_browserDisplay.display);
    if ((modifierMap == NULL) || (modifierMap->max_keypermod != 2)
	    || (modifierMap->modifiermap[Mod3MapIndex
		    * modifierMap->max_keypermod] != X11_WASM_KEYCODE_EQUAL)
	    || (modifierMap->modifiermap[Mod3MapIndex
		    * modifierMap->max_keypermod + 1] != 0)) {
	goto cleanup;
    }
    modifierMap->modifiermap[ShiftMapIndex * modifierMap->max_keypermod] = 0;
    XFreeModifiermap(modifierMap);
    modifierMap = NULL;
    oldModifierMapSerial = x11wasm_browserDisplay.modifierMapSerial;
    mappingEvent.request = MappingModifier;
    mappingEvent.first_keycode = 0;
    mappingEvent.count = 0;
    if ((XRefreshKeyboardMapping(&mappingEvent) != Success)
	    || (x11wasm_browserDisplay.modifierMapSerial <= oldModifierMapSerial)) {
	goto cleanup;
    }
    modifierMap = XGetModifierMapping(&x11wasm_browserDisplay.display);
    if ((modifierMap == NULL) || (modifierMap->max_keypermod < 2)
	    || (XKeycodeToKeysym(&x11wasm_browserDisplay.display,
		    modifierMap->modifiermap[ShiftMapIndex
		    * modifierMap->max_keypermod], 0) != XK_Shift_L)) {
	goto cleanup;
    }
    XFreeModifiermap(modifierMap);
    modifierMap = NULL;
    savedLocaleModifiers = (x11wasm_localeModifiers != NULL)
	    ? BrowserDupString(x11wasm_localeModifiers) : NULL;
    if ((strcmp(XSetLocaleModifiers("@im=x11wasm"), "@im=x11wasm") != 0)
	    || (strcmp(XSetLocaleModifiers(NULL), "@im=x11wasm") != 0)
	    || (strcmp(XSetLocaleModifiers(""), "") != 0)) {
	goto cleanup;
    }
    x11wasm_browserTestIMInstantiateCount = 0;
    x11wasm_browserTestIMInstantiateDisplay = NULL;
    x11wasm_browserTestIMInstantiateClientData = NULL;
    x11wasm_browserTestIMInstantiateCallData = NULL;
    if (!XRegisterIMInstantiateCallback(&x11wasm_browserDisplay.display, NULL, NULL,
	    NULL, BrowserTestIMInstantiateCallback,
	    (XPointer)&imAvailableToken)
	    || (x11wasm_browserTestIMInstantiateCount != 0)
	    || !XRegisterIMInstantiateCallback(&x11wasm_browserDisplay.display, NULL,
		    NULL, NULL, BrowserTestIMInstantiateCallback,
		    (XPointer)&imAvailableToken)
	    || !XUnregisterIMInstantiateCallback(&x11wasm_browserDisplay.display,
		    NULL, NULL, NULL, BrowserTestIMInstantiateCallback,
		    (XPointer)&imAvailableToken)
	    || XUnregisterIMInstantiateCallback(&x11wasm_browserDisplay.display,
		    NULL, NULL, NULL, BrowserTestIMInstantiateCallback,
		    (XPointer)&imAvailableToken)) {
	goto cleanup;
    }
    oldCloseSerial = x11wasm_browserDisplay.closeSerial;
    (void)XSynchronize(&x11wasm_browserDisplay.display, True);
    (void)XInitThreads();
    XLockDisplay(&x11wasm_browserDisplay.display);
    (void)XGrabServer(&x11wasm_browserDisplay.display);
    serialBeforeWait = LastKnownRequestProcessed(&x11wasm_browserDisplay.display);
    if (!XRegisterIMInstantiateCallback(&x11wasm_browserDisplay.display, NULL, NULL,
	    NULL, BrowserTestIMInstantiateCallback, (XPointer)&imCloseToken)
	    || (XCloseDisplay(&x11wasm_browserDisplay.display) != Success)
	    || (LastKnownRequestProcessed(&x11wasm_browserDisplay.display)
		    <= serialBeforeWait)
	    || (x11wasm_browserDisplay.closeSerial <= oldCloseSerial)
	    || (x11wasm_browserDisplay.serverGrabDepth != 0)
	    || (x11wasm_primaryClient.synchronize != 0)
	    || (x11wasm_browserDisplay.threadsInitialized != 0)
	    || (x11wasm_primaryClient.lockDepth != 0)
	    || (x11wasm_primaryClient.afterFunction != NULL)
	    || XUnregisterIMInstantiateCallback(&x11wasm_browserDisplay.display,
		    NULL, NULL, NULL, BrowserTestIMInstantiateCallback,
		    (XPointer)&imCloseToken)) {
	goto cleanup;
    }
    stackImagePixmap = None;
    xyBitmapPixmap = None;
    bitmapDataPixmap = None;
    xyPixmapWindow = None;
    xyPixmapWindowGC = NULL;
    xyBitmapGC = NULL;
    (void)XSetLocaleModifiers("@im=none");
    if (XOpenIM(&x11wasm_browserDisplay.display, NULL, NULL, NULL) != NULL) {
	goto cleanup;
    }
    x11wasm_browserTestIMInstantiateCount = 0;
    x11wasm_browserTestIMInstantiateDisplay = NULL;
    x11wasm_browserTestIMInstantiateClientData = NULL;
    x11wasm_browserTestIMInstantiateCallData = NULL;
    if (!XRegisterIMInstantiateCallback(&x11wasm_browserDisplay.display, NULL, NULL,
	    NULL, BrowserTestIMInstantiateCallback,
	    (XPointer)&imDelayedToken)
	    || (x11wasm_browserTestIMInstantiateCount != 0)) {
	goto cleanup;
    }
    (void)XSetLocaleModifiers("@im=x11wasm");
    if ((x11wasm_browserTestIMInstantiateCount != 1)
	    || (x11wasm_browserTestIMInstantiateDisplay != &x11wasm_browserDisplay.display)
	    || (x11wasm_browserTestIMInstantiateClientData
		    != (XPointer)&imDelayedToken)
	    || (x11wasm_browserTestIMInstantiateCallData != NULL)
	    || XUnregisterIMInstantiateCallback(&x11wasm_browserDisplay.display,
		    NULL, NULL, NULL, BrowserTestIMInstantiateCallback,
		    (XPointer)&imDelayedToken)) {
	goto cleanup;
    }
    inputMethod = XOpenIM(&x11wasm_browserDisplay.display, NULL, NULL, NULL);
    if (inputMethod == NULL) {
	goto cleanup;
    }
    destroyCallback.client_data = (XPointer)&imDestroyToken;
    destroyCallback.callback = BrowserTestIMDestroyCallback;
    x11wasm_browserTestIMDestroyCount = 0;
    x11wasm_browserTestIMDestroyMethod = NULL;
    x11wasm_browserTestIMDestroyClientData = NULL;
    x11wasm_browserTestIMDestroyCallData = NULL;
    if ((XSetIMValues(inputMethod, XNDestroyCallback, &destroyCallback,
	    NULL) != NULL)
	    || (XGetIMValues(inputMethod, XNDestroyCallback,
		    &destroyCallbackReturn, NULL) != NULL)
	    || (destroyCallbackReturn.client_data != destroyCallback.client_data)
	    || (destroyCallbackReturn.callback != destroyCallback.callback)) {
	goto cleanup;
    }
    inputContext = XCreateIC(inputMethod,
	    XNInputStyle, XIMPreeditNothing | XIMStatusNothing,
	    XNClientWindow, x11wasm_browserDisplay.rootWindow,
	    XNFocusWindow, x11wasm_browserDisplay.rootWindow,
	    NULL);
    if ((inputContext == NULL)
	    || (XGetICValues(inputContext, XNFilterEvents, &filterEventsReturn,
		    XNClientWindow, &icClientWindowReturn,
		    XNFocusWindow, &icFocusWindowReturn, NULL) != NULL)
	    || ((filterEventsReturn & KeyPressMask) == 0)
	    || (icClientWindowReturn != x11wasm_browserDisplay.rootWindow)
	    || (icFocusWindowReturn != x11wasm_browserDisplay.rootWindow)) {
	goto cleanup;
    }
    filterEvent.xkey.type = KeyPress;
    filterEvent.xkey.display = &x11wasm_browserDisplay.display;
    filterEvent.xkey.window = x11wasm_browserDisplay.rootWindow;
    filterEvent.xkey.state = X11_WASM_IME_CONTROL_STATE;
    filterEvent.xkey.keycode = BrowserKeycodeFromKeySym(XK_a);
    if (XFilterEvent(&filterEvent, x11wasm_browserDisplay.rootWindow) != False) {
	goto cleanup;
    }
    XSetICFocus(inputContext);
    if ((XFilterEvent(&filterEvent, x11wasm_browserDisplay.rootWindow) != True)
	    || (XFilterEvent(&filterEvent, None) != True)
	    || (XFilterEvent(&filterEvent, (Window)0x7fffffebUL) != False)) {
	goto cleanup;
    }
    XUnsetICFocus(inputContext);
    if (XFilterEvent(&filterEvent, x11wasm_browserDisplay.rootWindow) != False) {
	goto cleanup;
    }
    XSetICFocus(inputContext);
    XDestroyIC(inputContext);
    inputContext = NULL;
    if ((x11wasm_focusedInputContext != NULL)
	    || (XFilterEvent(&filterEvent, x11wasm_browserDisplay.rootWindow)
		    != False)) {
	goto cleanup;
    }
    (void)XCloseIM(inputMethod);
    inputMethod = NULL;
    if ((x11wasm_browserTestIMDestroyCount != 1)
	    || (x11wasm_browserTestIMDestroyMethod == NULL)
	    || (x11wasm_browserTestIMDestroyClientData != (XPointer)&imDestroyToken)
	    || (x11wasm_browserTestIMDestroyCallData != NULL)) {
	goto cleanup;
    }
    x11wasm_browserTestXIOErrorCount = 0;
    if (XSetIOErrorHandler(BrowserTestXIOErrorHandler) == NULL) {
	goto cleanup;
    }
    if ((x11wasm_ioErrorHandler == NULL)
	    || (x11wasm_ioErrorHandler(&x11wasm_browserDisplay.display) != 0)
	    || (x11wasm_browserTestXIOErrorCount != 1)) {
	goto cleanup;
    }
    if (XSetIOErrorHandler(NULL) != BrowserTestXIOErrorHandler) {
	goto cleanup;
    }
    if ((XSetIOErrorHandler(NULL) != BrowserDefaultIOErrorHandler)
	    || (x11wasm_browserTestXIOErrorCount != 1)) {
	goto cleanup;
    }

    screen = DefaultScreen(&x11wasm_browserDisplay.display);
    xyBitmapPixmap = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 1, 1,
	    (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display, screen));
    xyBitmapGC = (xyBitmapPixmap != None)
	    ? XCreateGC(&x11wasm_browserDisplay.display, xyBitmapPixmap, 0, NULL)
	    : NULL;
    if ((xyBitmapPixmap == None) || (xyBitmapGC == NULL)) {
	goto cleanup;
    }
    allocatedIconSize = XAllocIconSize();
    allocatedStandardColormap = XAllocStandardColormap();
    if ((allocatedIconSize == NULL)
	    || (allocatedIconSize->min_width != 0)
	    || (allocatedIconSize->min_height != 0)
	    || (allocatedIconSize->max_width != 0)
	    || (allocatedIconSize->max_height != 0)
	    || (allocatedIconSize->width_inc != 0)
	    || (allocatedIconSize->height_inc != 0)
	    || (allocatedStandardColormap == NULL)
	    || (allocatedStandardColormap->colormap != None)
	    || (allocatedStandardColormap->red_max != 0)
	    || (allocatedStandardColormap->red_mult != 0)
	    || (allocatedStandardColormap->green_max != 0)
	    || (allocatedStandardColormap->green_mult != 0)
	    || (allocatedStandardColormap->blue_max != 0)
	    || (allocatedStandardColormap->blue_mult != 0)
	    || (allocatedStandardColormap->base_pixel != 0)
	    || (allocatedStandardColormap->visualid != 0)
	    || (allocatedStandardColormap->killid != None)) {
	goto cleanup;
    }
    XFree(allocatedIconSize);
    allocatedIconSize = NULL;
    XFree(allocatedStandardColormap);
    allocatedStandardColormap = NULL;
    pixmapFormats = XListPixmapFormats(&x11wasm_browserDisplay.display,
	    &pixmapFormatCount);
    if ((pixmapFormats == NULL) || (pixmapFormatCount != 3)
	    || (pixmapFormats[0].depth != 1)
	    || (pixmapFormats[0].bits_per_pixel != 1)
	    || (pixmapFormats[0].scanline_pad != 32)
	    || (pixmapFormats[1].depth
		    != DefaultDepth(&x11wasm_browserDisplay.display, screen))
	    || (pixmapFormats[1].bits_per_pixel != 32)
	    || (pixmapFormats[1].scanline_pad != 32)) {
	goto cleanup;
    }
    XFree(pixmapFormats);
    pixmapFormats = NULL;
    depthList = XListDepths(&x11wasm_browserDisplay.display, screen, &depthCount);
    if ((depthList == NULL) || (depthCount != 3)
	    || (depthList[0] != DefaultDepth(&x11wasm_browserDisplay.display, screen))
	    || (depthList[1] != 1) || (depthList[2] != 8)) {
	goto cleanup;
    }
    XFree(depthList);
    depthList = NULL;
    depthCount = -1;
    depthList = XListDepths(&x11wasm_browserDisplay.display, screen + 1, &depthCount);
    if ((depthList != NULL) || (depthCount != -1)) {
	goto cleanup;
    }
    visualInfoList = XGetVisualInfo(&x11wasm_browserDisplay.display, VisualNoMask,
	    NULL, &visualInfoCount);
    if ((visualInfoList == NULL) || (visualInfoCount != 4)
	    || (visualInfoList[0].visual
		    != DefaultVisual(&x11wasm_browserDisplay.display, screen))
	    || (visualInfoList[0].visualid
		    != XVisualIDFromVisual(DefaultVisual(&x11wasm_browserDisplay.display,
			    screen)))
	    || (visualInfoList[0].screen != screen)
	    || (visualInfoList[0].depth
		    != DefaultDepth(&x11wasm_browserDisplay.display, screen))) {
	goto cleanup;
    }
    XFree(visualInfoList);
    visualInfoList = NULL;
    visualInfoCount = -1;
    visualTemplate.visualid = XVisualIDFromVisual(
	    DefaultVisual(&x11wasm_browserDisplay.display, screen));
    visualInfoList = XGetVisualInfo(&x11wasm_browserDisplay.display, VisualIDMask,
	    &visualTemplate, &visualInfoCount);
    if ((visualInfoList == NULL) || (visualInfoCount != 1)
	    || (visualInfoList[0].visualid != visualTemplate.visualid)) {
	goto cleanup;
    }
    XFree(visualInfoList);
    visualInfoList = NULL;
    visualInfoCount = -1;
    visualTemplate.visualid = XVisualIDFromVisual(
	    DefaultVisual(&x11wasm_browserDisplay.display, screen));
    visualTemplate.screen = screen;
    visualTemplate.depth = DefaultDepth(&x11wasm_browserDisplay.display, screen);
    visualTemplate.c_class = DefaultVisual(&x11wasm_browserDisplay.display,
	    screen)->c_class;
    visualTemplate.red_mask = DefaultVisual(&x11wasm_browserDisplay.display,
	    screen)->red_mask;
    visualTemplate.green_mask = DefaultVisual(&x11wasm_browserDisplay.display,
	    screen)->green_mask;
    visualTemplate.blue_mask = DefaultVisual(&x11wasm_browserDisplay.display,
	    screen)->blue_mask;
    visualTemplate.colormap_size = DefaultVisual(&x11wasm_browserDisplay.display,
	    screen)->map_entries;
    visualTemplate.bits_per_rgb = DefaultVisual(&x11wasm_browserDisplay.display,
	    screen)->bits_per_rgb;
    visualInfoList = XGetVisualInfo(&x11wasm_browserDisplay.display, VisualAllMask,
	    &visualTemplate, &visualInfoCount);
    if ((visualInfoList == NULL) || (visualInfoCount != 1)
	    || (visualInfoList[0].red_mask != visualTemplate.red_mask)
	    || (visualInfoList[0].green_mask != visualTemplate.green_mask)
	    || (visualInfoList[0].blue_mask != visualTemplate.blue_mask)
	    || (visualInfoList[0].colormap_size
		    != visualTemplate.colormap_size)
	    || (visualInfoList[0].bits_per_rgb
		    != visualTemplate.bits_per_rgb)) {
	goto cleanup;
    }
    XFree(visualInfoList);
    visualInfoList = NULL;
    visualInfoCount = -1;
    visualTemplate.red_mask ^= 1UL;
    visualInfoList = XGetVisualInfo(&x11wasm_browserDisplay.display,
	    VisualRedMaskMask | VisualGreenMaskMask | VisualBlueMaskMask,
	    &visualTemplate, &visualInfoCount);
    if ((visualInfoList != NULL) || (visualInfoCount != 0)) {
	goto cleanup;
    }
    visualInfoCount = -1;
    visualTemplate.visualid++;
    visualInfoList = XGetVisualInfo(&x11wasm_browserDisplay.display, VisualIDMask,
	    &visualTemplate, &visualInfoCount);
    if ((visualInfoList != NULL) || (visualInfoCount != 0)) {
	goto cleanup;
    }
    visualInfoCount = -1;
    visualInfoList = XGetVisualInfo(&x11wasm_browserDisplay.display, VisualScreenMask,
	    NULL, &visualInfoCount);
    if ((visualInfoList != NULL) || (visualInfoCount != 0)) {
	goto cleanup;
    }
    if (!XMatchVisualInfo(&x11wasm_browserDisplay.display, screen,
	    DefaultDepth(&x11wasm_browserDisplay.display, screen),
	    DefaultVisual(&x11wasm_browserDisplay.display, screen)->c_class,
	    &matchedVisualInfo)
	    || (matchedVisualInfo.visual
		    != DefaultVisual(&x11wasm_browserDisplay.display, screen))
	    || (matchedVisualInfo.screen != screen)
	    || (matchedVisualInfo.depth
		    != DefaultDepth(&x11wasm_browserDisplay.display, screen))
	    || (matchedVisualInfo.c_class
		    != DefaultVisual(&x11wasm_browserDisplay.display, screen)->c_class)
	    || XMatchVisualInfo(&x11wasm_browserDisplay.display, screen,
		    DefaultDepth(&x11wasm_browserDisplay.display, screen) + 1,
		    DefaultVisual(&x11wasm_browserDisplay.display, screen)->c_class,
		    &matchedVisualInfo)) {
	goto cleanup;
    }
    result = 30;
    firstColormap = XCreateColormap(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow,
	    DefaultVisual(&x11wasm_browserDisplay.display, screen), AllocNone);
    secondColormap = XCreateColormap(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow,
	    DefaultVisual(&x11wasm_browserDisplay.display, screen), AllocNone);
    if ((firstColormap == None) || (secondColormap == None)) {
	goto cleanup;
    }
    simpleWindow = XCreateSimpleWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 2, 3, 17, 11, 2, 0x112233UL,
	    0x445566UL);
    simpleResourcePtr = X11WasmFindResource((XID)simpleWindow);
    if ((simpleWindow == None) || (simpleResourcePtr == NULL)
	    || (simpleResourcePtr->type != X11_WASM_RESOURCE_WINDOW)
	    || (simpleResourcePtr->c_class != InputOutput)
	    || !simpleResourcePtr->hasBackgroundPixel
	    || (simpleResourcePtr->atts.background_pixel != 0x445566UL)
	    || !simpleResourcePtr->hasBorderPixel
	    || (simpleResourcePtr->atts.border_pixel != 0x112233UL)
	    || !XGetWindowAttributes(&x11wasm_browserDisplay.display, simpleWindow,
		    &simpleAttributesReturn)
	    || (simpleAttributesReturn.x != 2)
	    || (simpleAttributesReturn.y != 3)
	    || (simpleAttributesReturn.width != 17)
	    || (simpleAttributesReturn.height != 11)
	    || (simpleAttributesReturn.border_width != 2)
	    || (simpleAttributesReturn.depth
		    != DefaultDepth(&x11wasm_browserDisplay.display, screen))
	    || (simpleAttributesReturn.c_class != InputOutput)) {
	goto cleanup;
    }
    attributes.colormap = firstColormap;
    window = XCreateWindow(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    0, 0, 1, 1, 0, CopyFromParent, InputOutput,
	    DefaultVisual(&x11wasm_browserDisplay.display, screen), CWColormap,
	    &attributes);
    if (window == None) {
	goto cleanup;
    }
    pixmap = XCreatePixmap(&x11wasm_browserDisplay.display, (Drawable)window, 1, 1,
	    (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display, screen));
    copyExposurePixmap = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)window, 4, 4,
	    (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display, screen));
    pixmapPtr = X11WasmFindResource((XID)pixmap);
    if ((copyExposurePixmap == None) || (pixmapPtr == NULL)
	    || (pixmapPtr->type != X11_WASM_RESOURCE_PIXMAP)
	    || (pixmapPtr->width != 1)
	    || (pixmapPtr->height != 1)
	    || (pixmapPtr->depth
		    != (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display,
			    screen))
	    || (pixmapPtr->atts.colormap != firstColormap)) {
	goto cleanup;
    }
    X11WasmSetPixmapColormap(pixmap, secondColormap);
    if (pixmapPtr->atts.colormap != secondColormap) {
	goto cleanup;
    }
    widePixmap = XCreatePixmap(&x11wasm_browserDisplay.display, (Drawable)window,
	    40000, 2, (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display,
		    screen));
    pixmapPtr = X11WasmFindResource((XID)widePixmap);
    if ((widePixmap == None) || (pixmapPtr == NULL)
	    || (pixmapPtr->type != X11_WASM_RESOURCE_PIXMAP)
	    || (pixmapPtr->width != 40000)
	    || (pixmapPtr->height != 2)
	    || (XFillRectangle(&x11wasm_browserDisplay.display, (Drawable)widePixmap,
		    xyBitmapGC, 35000, 1, 1, 1) != Success)
	    || !pixmapPtr->damaged
	    || (pixmapPtr->damage.x != SHRT_MAX)
	    || (pixmapPtr->damage.y != 1)
	    || (pixmapPtr->damage.width != 1)
	    || (pixmapPtr->damage.height != 1)) {
	goto cleanup;
    }
    X11WasmSetPixmapColormap((Pixmap)window, firstColormap);
    X11WasmSetPixmapColormap(pixmap, (Colormap)0x7fffffecUL);
    pixmapPtr = X11WasmFindResource((XID)pixmap);
    if ((pixmapPtr == NULL) || (pixmapPtr->atts.colormap != secondColormap)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    (void)XInstallColormap(&x11wasm_browserDisplay.display, secondColormap);
    (void)XSelectInput(&x11wasm_browserDisplay.display, window, ColormapChangeMask);
    if (XSetWindowColormap(&x11wasm_browserDisplay.display, window, secondColormap)
	    != Success) {
	goto cleanup;
    }
    if (!BrowserPopMatchingEvent(window, ColormapChangeMask, &colormapEvent)
	    || (colormapEvent.type != ColormapNotify)
	    || (colormapEvent.xcolormap.window != window)
	    || (colormapEvent.xcolormap.colormap != secondColormap)
	    || (colormapEvent.xcolormap.new != True)
	    || (colormapEvent.xcolormap.state != ColormapInstalled)) {
	goto cleanup;
    }
    memset(&colormapEvent, 0, sizeof(colormapEvent));
    attributes.colormap = firstColormap;
    if (XChangeWindowAttributes(&x11wasm_browserDisplay.display, window, CWColormap,
	    &attributes) != Success) {
	goto cleanup;
    }
    if (!BrowserPopMatchingEvent(window, ColormapChangeMask, &colormapEvent)
	    || (colormapEvent.type != ColormapNotify)
	    || (colormapEvent.xcolormap.window != window)
	    || (colormapEvent.xcolormap.colormap != firstColormap)
	    || (colormapEvent.xcolormap.new != True)
	    || (colormapEvent.xcolormap.state != ColormapUninstalled)) {
	goto cleanup;
    }
    memset(&colormapEvent, 0, sizeof(colormapEvent));
    if ((XSetWindowColormap(&x11wasm_browserDisplay.display, window, firstColormap)
	    != Success)
	    || BrowserPopMatchingEvent(window, ColormapChangeMask,
		    &colormapEvent)) {
	goto cleanup;
    }
    (void)XUninstallColormap(&x11wasm_browserDisplay.display, secondColormap);
    BrowserClearEventQueue();
    (void)XSelectInput(&x11wasm_browserDisplay.display, window,
	    VisibilityChangeMask);
    result = 40;
    if (XMapWindow(&x11wasm_browserDisplay.display, window) != Success) {
	goto cleanup;
    }
    if (!BrowserPopMatchingEvent(window, VisibilityChangeMask,
	    &visibilityEvent)
	    || (visibilityEvent.type != VisibilityNotify)
	    || (visibilityEvent.xvisibility.window != window)
	    || (visibilityEvent.xvisibility.state != VisibilityUnobscured)
	    || BrowserPopMatchingEvent(window, VisibilityChangeMask,
		    &visibilityEvent)) {
	goto cleanup;
    }
    if (XUnmapWindow(&x11wasm_browserDisplay.display, window) != Success) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    (void)XSelectInput(&x11wasm_browserDisplay.display, window, StructureNotifyMask);
    if ((XMapWindow(&x11wasm_browserDisplay.display, window) != Success)
	    || (XMapWindow(&x11wasm_browserDisplay.display, window) != Success)) {
	goto cleanup;
    }
    while (BrowserPopMatchingEvent(window, StructureNotifyMask,
	    &structureEvent)) {
	if (structureEvent.type == MapNotify) {
	    mapNotifyCount++;
	}
	memset(&structureEvent, 0, sizeof(structureEvent));
    }
    if (mapNotifyCount != 1) {
	goto cleanup;
    }
    if ((XUnmapWindow(&x11wasm_browserDisplay.display, window) != Success)
	    || (XUnmapWindow(&x11wasm_browserDisplay.display, window) != Success)) {
	goto cleanup;
    }
    while (BrowserPopMatchingEvent(window, StructureNotifyMask,
	    &structureEvent)) {
	if (structureEvent.type == UnmapNotify) {
	    unmapNotifyCount++;
	}
	memset(&structureEvent, 0, sizeof(structureEvent));
    }
    if (unmapNotifyCount != 1) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    mapSubParentWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 8, 8, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen), 0,
	    NULL);
    mapSubBottomWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    mapSubParentWindow, 0, 0, 2, 2, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen), 0,
	    NULL);
    mapSubMiddleWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    mapSubParentWindow, 1, 1, 2, 2, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen), 0,
	    NULL);
    mapSubTopWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    mapSubParentWindow, 2, 2, 2, 2, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen), 0,
	    NULL);
    if ((mapSubParentWindow == None) || (mapSubBottomWindow == None)
	    || (mapSubMiddleWindow == None) || (mapSubTopWindow == None)
	    || (XMapWindow(&x11wasm_browserDisplay.display, mapSubParentWindow)
		    != Success)
	    || (XSelectInput(&x11wasm_browserDisplay.display, mapSubBottomWindow,
		    StructureNotifyMask) != Success)
	    || (XSelectInput(&x11wasm_browserDisplay.display, mapSubMiddleWindow,
		    StructureNotifyMask) != Success)
	    || (XSelectInput(&x11wasm_browserDisplay.display, mapSubTopWindow,
		    StructureNotifyMask) != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    expectedSubwindowOrder[0] = mapSubTopWindow;
    expectedSubwindowOrder[1] = mapSubMiddleWindow;
    expectedSubwindowOrder[2] = mapSubBottomWindow;
    subwindowEventCount = 0;
    if (XMapSubwindows(&x11wasm_browserDisplay.display, mapSubParentWindow)
	    != Success) {
	goto cleanup;
    }
    while (BrowserPopMatchingEvent(None, StructureNotifyMask,
	    &structureEvent)) {
	if (structureEvent.type == MapNotify) {
	    if ((subwindowEventCount >= 3)
		    || (structureEvent.xmap.window
			    != expectedSubwindowOrder[subwindowEventCount])) {
		goto cleanup;
	    }
	    subwindowEventCount++;
	}
	memset(&structureEvent, 0, sizeof(structureEvent));
    }
    if ((subwindowEventCount != 3)
	    || !XGetWindowAttributes(&x11wasm_browserDisplay.display,
		    mapSubBottomWindow, &subwindowAttributesReturn)
	    || (subwindowAttributesReturn.map_state != IsViewable)
	    || !XGetWindowAttributes(&x11wasm_browserDisplay.display,
		    mapSubMiddleWindow, &subwindowAttributesReturn)
	    || (subwindowAttributesReturn.map_state != IsViewable)
	    || !XGetWindowAttributes(&x11wasm_browserDisplay.display,
		    mapSubTopWindow, &subwindowAttributesReturn)
	    || (subwindowAttributesReturn.map_state != IsViewable)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    expectedSubwindowOrder[0] = mapSubBottomWindow;
    expectedSubwindowOrder[1] = mapSubMiddleWindow;
    expectedSubwindowOrder[2] = mapSubTopWindow;
    subwindowEventCount = 0;
    if (XUnmapSubwindows(&x11wasm_browserDisplay.display, mapSubParentWindow)
	    != Success) {
	goto cleanup;
    }
    while (BrowserPopMatchingEvent(None, StructureNotifyMask,
	    &structureEvent)) {
	if (structureEvent.type == UnmapNotify) {
	    if ((subwindowEventCount >= 3)
		    || (structureEvent.xunmap.window
			    != expectedSubwindowOrder[subwindowEventCount])) {
		goto cleanup;
	    }
	    subwindowEventCount++;
	}
	memset(&structureEvent, 0, sizeof(structureEvent));
    }
    if ((subwindowEventCount != 3)
	    || !XGetWindowAttributes(&x11wasm_browserDisplay.display,
		    mapSubBottomWindow, &subwindowAttributesReturn)
	    || (subwindowAttributesReturn.map_state != IsUnmapped)
	    || !XGetWindowAttributes(&x11wasm_browserDisplay.display,
		    mapSubMiddleWindow, &subwindowAttributesReturn)
	    || (subwindowAttributesReturn.map_state != IsUnmapped)
	    || !XGetWindowAttributes(&x11wasm_browserDisplay.display,
		    mapSubTopWindow, &subwindowAttributesReturn)
	    || (subwindowAttributesReturn.map_state != IsUnmapped)) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    reparentOldParentWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 20, 20, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen), 0,
	    NULL);
    reparentNewParentWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 30, 0, 20, 20, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen), 0,
	    NULL);
    reparentChildWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    reparentOldParentWindow, 1, 2, 5, 6, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen), 0,
	    NULL);
    if ((reparentOldParentWindow == None)
	    || (reparentNewParentWindow == None)
	    || (reparentChildWindow == None)
	    || (XSelectInput(&x11wasm_browserDisplay.display, reparentChildWindow,
		    StructureNotifyMask) != Success)
	    || (XSelectInput(&x11wasm_browserDisplay.display, reparentOldParentWindow,
		    SubstructureNotifyMask) != Success)
	    || (XSelectInput(&x11wasm_browserDisplay.display, reparentNewParentWindow,
		    SubstructureNotifyMask) != Success)
	    || (XMapWindow(&x11wasm_browserDisplay.display, reparentOldParentWindow)
		    != Success)
	    || (XMapWindow(&x11wasm_browserDisplay.display, reparentNewParentWindow)
		    != Success)
	    || (XMapWindow(&x11wasm_browserDisplay.display, reparentChildWindow)
		    != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    if (XReparentWindow(&x11wasm_browserDisplay.display, reparentChildWindow,
	    reparentNewParentWindow, 7, 9) != Success) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if ((XNextEvent(&x11wasm_browserDisplay.display, &structureEvent) != Success)
	    || (structureEvent.type != UnmapNotify)
	    || (structureEvent.xunmap.event != reparentChildWindow)
	    || (structureEvent.xunmap.window != reparentChildWindow)
	    || (structureEvent.xunmap.from_configure != False)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if ((XNextEvent(&x11wasm_browserDisplay.display, &structureEvent) != Success)
	    || (structureEvent.type != UnmapNotify)
	    || (structureEvent.xunmap.event != reparentOldParentWindow)
	    || (structureEvent.xunmap.window != reparentChildWindow)
	    || (structureEvent.xunmap.from_configure != False)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if ((XNextEvent(&x11wasm_browserDisplay.display, &structureEvent) != Success)
	    || (structureEvent.type != ReparentNotify)
	    || (structureEvent.xreparent.event != reparentChildWindow)
	    || (structureEvent.xreparent.window != reparentChildWindow)
	    || (structureEvent.xreparent.parent != reparentNewParentWindow)
	    || (structureEvent.xreparent.x != 7)
	    || (structureEvent.xreparent.y != 9)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if ((XNextEvent(&x11wasm_browserDisplay.display, &structureEvent) != Success)
	    || (structureEvent.type != ReparentNotify)
	    || (structureEvent.xreparent.event != reparentOldParentWindow)
	    || (structureEvent.xreparent.window != reparentChildWindow)
	    || (structureEvent.xreparent.parent != reparentNewParentWindow)
	    || (structureEvent.xreparent.x != 7)
	    || (structureEvent.xreparent.y != 9)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if ((XNextEvent(&x11wasm_browserDisplay.display, &structureEvent) != Success)
	    || (structureEvent.type != ReparentNotify)
	    || (structureEvent.xreparent.event != reparentNewParentWindow)
	    || (structureEvent.xreparent.window != reparentChildWindow)
	    || (structureEvent.xreparent.parent != reparentNewParentWindow)
	    || (structureEvent.xreparent.x != 7)
	    || (structureEvent.xreparent.y != 9)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if ((XNextEvent(&x11wasm_browserDisplay.display, &structureEvent) != Success)
	    || (structureEvent.type != MapNotify)
	    || (structureEvent.xmap.event != reparentChildWindow)
	    || (structureEvent.xmap.window != reparentChildWindow)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if ((XNextEvent(&x11wasm_browserDisplay.display, &structureEvent) != Success)
	    || (structureEvent.type != MapNotify)
	    || (structureEvent.xmap.event != reparentNewParentWindow)
	    || (structureEvent.xmap.window != reparentChildWindow)
	    || (XEventsQueued(&x11wasm_browserDisplay.display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    if (!XGetWindowAttributes(&x11wasm_browserDisplay.display, reparentChildWindow,
	    &reparentAttributesReturn)
	    || (reparentAttributesReturn.x != 7)
	    || (reparentAttributesReturn.y != 9)
	    || (reparentAttributesReturn.map_state != IsViewable)) {
	goto cleanup;
    }
    if (!XQueryTree(&x11wasm_browserDisplay.display, reparentOldParentWindow,
	    &reparentRootReturn, &reparentParentReturn,
	    &reparentChildrenReturn, &reparentChildCount)
	    || (reparentChildCount != 0)
	    || (reparentChildrenReturn != NULL)) {
	goto cleanup;
    }
    if (!XQueryTree(&x11wasm_browserDisplay.display, reparentNewParentWindow,
	    &reparentRootReturn, &reparentParentReturn,
	    &reparentChildrenReturn, &reparentChildCount)
	    || (reparentChildCount != 1)
	    || (reparentChildrenReturn == NULL)
	    || (reparentChildrenReturn[0] != reparentChildWindow)) {
	goto cleanup;
    }
    XFree(reparentChildrenReturn);
    reparentChildrenReturn = NULL;
    BrowserClearEventQueue();

    serialBeforeWait = LastKnownRequestProcessed(&x11wasm_browserDisplay.display);
    if ((XPending(&x11wasm_browserDisplay.display) != 0)
	    || (LastKnownRequestProcessed(&x11wasm_browserDisplay.display)
		<= serialBeforeWait)) {
	goto cleanup;
    }

    BrowserSetCommonEventFields(&structureEvent, ClientMessage, window,
	    CurrentTime);
    structureEvent.xclient.window = window;
    if (!BrowserQueueEventWhenIdle(&structureEvent)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if ((XNextEvent(&x11wasm_browserDisplay.display, &structureEvent) != Success)
	    || (structureEvent.type != ClientMessage)
	    || (structureEvent.xclient.window != window)) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    BrowserSetCommonEventFields(&structureEvent, MapNotify, window,
	    CurrentTime);
    structureEvent.xmap.event = window;
    structureEvent.xmap.window = window;
    if (!BrowserQueueEventWhenIdle(&structureEvent)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if ((XWindowEvent(&x11wasm_browserDisplay.display, window, StructureNotifyMask,
		    &structureEvent) != Success)
	    || (structureEvent.type != MapNotify)
	    || (structureEvent.xmap.window != window)) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    BrowserSetCommonEventFields(&exposureEvent, NoExpose, (Window)pixmap,
	    CurrentTime);
    exposureEvent.xnoexpose.drawable = (Drawable)pixmap;
    exposureEvent.xnoexpose.major_code = X11_WASM_XREQ_COPY_AREA;
    exposureEvent.xnoexpose.minor_code = 0;
    BrowserSetCommonEventFields(&structureEvent, MapNotify, window,
	    CurrentTime);
    structureEvent.xmap.event = window;
    structureEvent.xmap.window = window;
    if (!BrowserEnqueue(&x11wasm_primaryClient, &exposureEvent, 0, 0)
	    || !BrowserEnqueue(&x11wasm_primaryClient, &structureEvent, 0, 0)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if ((XWindowEvent(&x11wasm_browserDisplay.display, window, StructureNotifyMask,
		    &structureEvent) != Success)
	    || (structureEvent.type != MapNotify)
	    || (structureEvent.xmap.window != window)
	    || (XEventsQueued(&x11wasm_browserDisplay.display, QueuedAlready) != 1)) {
	goto cleanup;
    }
    memset(&exposureEvent, 0, sizeof(exposureEvent));
    if ((XNextEvent(&x11wasm_browserDisplay.display, &exposureEvent) != Success)
	    || (exposureEvent.type != NoExpose)
	    || (exposureEvent.xnoexpose.drawable != (Drawable)pixmap)
	    || (XEventsQueued(&x11wasm_browserDisplay.display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    BrowserSetCommonEventFields(&exposureEvent, NoExpose, (Window)pixmap,
	    CurrentTime);
    exposureEvent.xnoexpose.drawable = (Drawable)pixmap;
    exposureEvent.xnoexpose.major_code = X11_WASM_XREQ_COPY_PLANE;
    exposureEvent.xnoexpose.minor_code = 0;
    if (!BrowserEnqueue(&x11wasm_primaryClient, &exposureEvent, 0, 0)) {
	goto cleanup;
    }
    memset(&structureEvent, 0x7f, sizeof(structureEvent));
    serialBeforeWait = LastKnownRequestProcessed(&x11wasm_browserDisplay.display);
    if (XCheckWindowEvent(&x11wasm_browserDisplay.display, window,
		    StructureNotifyMask, &structureEvent)
	    || (LastKnownRequestProcessed(&x11wasm_browserDisplay.display)
		<= serialBeforeWait)
	    || (XEventsQueued(&x11wasm_browserDisplay.display, QueuedAlready) != 1)) {
	goto cleanup;
    }
    memset(&exposureEvent, 0, sizeof(exposureEvent));
    if ((XNextEvent(&x11wasm_browserDisplay.display, &exposureEvent) != Success)
	    || (exposureEvent.type != NoExpose)
	    || (exposureEvent.xnoexpose.drawable != (Drawable)pixmap)
	    || (exposureEvent.xnoexpose.major_code
		!= X11_WASM_XREQ_COPY_PLANE)
	    || (XEventsQueued(&x11wasm_browserDisplay.display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    memset(&attributes, 0, sizeof(attributes));
    gravityParentWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 100, 100, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen), 0,
	    NULL);
    attributes.event_mask = StructureNotifyMask;
    attributes.win_gravity = SouthEastGravity;
    gravitySouthEastWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    gravityParentWindow, 10, 10, 10, 10, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen),
	    CWEventMask | CWWinGravity, &attributes);
    attributes.win_gravity = CenterGravity;
    gravityCenterWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    gravityParentWindow, 20, 20, 10, 10, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen),
	    CWEventMask | CWWinGravity, &attributes);
    attributes.win_gravity = UnmapGravity;
    gravityUnmapWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    gravityParentWindow, 30, 30, 10, 10, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen),
	    CWEventMask | CWWinGravity, &attributes);
    if ((gravityParentWindow == None) || (gravitySouthEastWindow == None)
	    || (gravityCenterWindow == None) || (gravityUnmapWindow == None)
	    || (XMapWindow(&x11wasm_browserDisplay.display, gravityParentWindow)
		!= Success)
	    || (XMapWindow(&x11wasm_browserDisplay.display, gravitySouthEastWindow)
		!= Success)
	    || (XMapWindow(&x11wasm_browserDisplay.display, gravityCenterWindow)
		!= Success)
	    || (XMapWindow(&x11wasm_browserDisplay.display, gravityUnmapWindow)
		!= Success)) {
	goto cleanup;
    }
    if ((XSetWindowBackgroundPixmap(&x11wasm_browserDisplay.display,
		    gravityParentWindow, pixmap) != Success)
	    || (XSetWindowBackgroundPixmap(&x11wasm_browserDisplay.display,
		    gravitySouthEastWindow, (Pixmap)ParentRelative)
		    != Success)) {
	goto cleanup;
    }
    BrowserResolveWindowBackgroundStyle(
	    X11WasmFindResource((XID)gravitySouthEastWindow),
	    &inheritedBackgroundHasPixel, &inheritedBackgroundPixel,
	    &inheritedBackgroundPixmap);
    if (inheritedBackgroundHasPixel || (inheritedBackgroundPixmap != pixmap)) {
	goto cleanup;
    }
    if (XSetWindowBackground(&x11wasm_browserDisplay.display, gravityParentWindow,
	    0x112233UL) != Success) {
	goto cleanup;
    }
    BrowserResolveWindowBackgroundStyle(
	    X11WasmFindResource((XID)gravitySouthEastWindow),
	    &inheritedBackgroundHasPixel, &inheritedBackgroundPixel,
	    &inheritedBackgroundPixmap);
    if (!inheritedBackgroundHasPixel
	    || (inheritedBackgroundPixel != 0x112233UL)
	    || (inheritedBackgroundPixmap != None)) {
	goto cleanup;
    }
    if ((XSetWindowBorderPixmap(&x11wasm_browserDisplay.display,
		    gravityParentWindow, pixmap) != Success)
	    || (XSetWindowBorderPixmap(&x11wasm_browserDisplay.display,
		    gravityCenterWindow, (Pixmap)CopyFromParent) != Success)) {
	goto cleanup;
    }
    BrowserResolveWindowBorderStyle(
	    X11WasmFindResource((XID)gravityCenterWindow),
	    &inheritedBorderHasPixel, &inheritedBorderPixel,
	    &inheritedBorderPixmap);
    if (inheritedBorderHasPixel || (inheritedBorderPixmap != pixmap)) {
	goto cleanup;
    }
    if (XSetWindowBorder(&x11wasm_browserDisplay.display, gravityParentWindow,
	    0x445566UL) != Success) {
	goto cleanup;
    }
    BrowserResolveWindowBorderStyle(
	    X11WasmFindResource((XID)gravityCenterWindow),
	    &inheritedBorderHasPixel, &inheritedBorderPixel,
	    &inheritedBorderPixmap);
    if (!inheritedBorderHasPixel || (inheritedBorderPixel != 0x445566UL)
	    || (inheritedBorderPixmap != None)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    if (XResizeWindow(&x11wasm_browserDisplay.display, gravityParentWindow, 130, 140)
	    != Success) {
	goto cleanup;
    }
    if (!XGetWindowAttributes(&x11wasm_browserDisplay.display, gravitySouthEastWindow,
	    &gravityAttributesReturn)
	    || (gravityAttributesReturn.x != 40)
	    || (gravityAttributesReturn.y != 50)
	    || !BrowserPopMatchingEvent(gravitySouthEastWindow,
		StructureNotifyMask, &structureEvent)
	    || (structureEvent.type != GravityNotify)
	    || (structureEvent.xgravity.x != 40)
	    || (structureEvent.xgravity.y != 50)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    memset(&gravityAttributesReturn, 0, sizeof(gravityAttributesReturn));
    if (!XGetWindowAttributes(&x11wasm_browserDisplay.display, gravityCenterWindow,
	    &gravityAttributesReturn)
	    || (gravityAttributesReturn.x != 35)
	    || (gravityAttributesReturn.y != 40)
	    || !BrowserPopMatchingEvent(gravityCenterWindow,
		StructureNotifyMask, &structureEvent)
	    || (structureEvent.type != GravityNotify)
	    || (structureEvent.xgravity.x != 35)
	    || (structureEvent.xgravity.y != 40)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    memset(&gravityAttributesReturn, 0, sizeof(gravityAttributesReturn));
    if (!XGetWindowAttributes(&x11wasm_browserDisplay.display, gravityUnmapWindow,
	    &gravityAttributesReturn)
	    || (gravityAttributesReturn.map_state != IsUnmapped)
	    || !BrowserPopMatchingEvent(gravityUnmapWindow,
		StructureNotifyMask, &structureEvent)
	    || (structureEvent.type != UnmapNotify)
	    || (structureEvent.xunmap.from_configure != True)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    if (XSetInputFocus(&x11wasm_browserDisplay.display, gravitySouthEastWindow,
	    RevertToParent, CurrentTime) != Success) {
	goto cleanup;
    }
    focusChangeTime = x11wasm_eventTime;
    (void)XGetInputFocus(&x11wasm_browserDisplay.display, &focusInitialWindow,
	    &focusInitialRevert);
    if ((focusChangeTime <= 1)
	    || (XSetInputFocus(&x11wasm_browserDisplay.display, gravityCenterWindow,
		    RevertToNone, focusChangeTime - 1) != Success)) {
	goto cleanup;
    }
    (void)XGetInputFocus(&x11wasm_browserDisplay.display, &focusAfterStaleTime,
	    &focusAfterStaleRevert);
    if (XSetInputFocus(&x11wasm_browserDisplay.display, gravityCenterWindow,
	    RevertToNone, x11wasm_eventTime + 1) != Success) {
	goto cleanup;
    }
    (void)XGetInputFocus(&x11wasm_browserDisplay.display, &focusAfterFutureTime,
	    &focusAfterFutureRevert);
    if (XSetInputFocus(&x11wasm_browserDisplay.display, gravityCenterWindow,
	    RevertToNone, CurrentTime) != Success) {
	goto cleanup;
    }
    (void)XGetInputFocus(&x11wasm_browserDisplay.display, &focusAfterCurrentTime,
	    &focusAfterCurrentRevert);
    if ((focusInitialWindow != gravitySouthEastWindow)
	    || (focusInitialRevert != RevertToParent)
	    || (focusAfterStaleTime != gravitySouthEastWindow)
	    || (focusAfterStaleRevert != RevertToParent)
	    || (focusAfterFutureTime != gravitySouthEastWindow)
	    || (focusAfterFutureRevert != RevertToParent)
	    || (focusAfterCurrentTime != gravityCenterWindow)
	    || (focusAfterCurrentRevert != RevertToNone)) {
	goto cleanup;
    }
    if (XSetInputFocus(&x11wasm_browserDisplay.display, None, RevertToPointerRoot,
	    CurrentTime) != Success) {
	goto cleanup;
    }
    (void)XGetInputFocus(&x11wasm_browserDisplay.display, &focusAfterNoneWindow,
	    &focusAfterNoneRevert);
    BrowserWindowRootOffset(gravitySouthEastWindow, &focusPointerRootX,
	    &focusPointerRootY);
    BrowserUpdatePointerState(gravitySouthEastWindow, focusPointerRootX + 1,
	    focusPointerRootY + 1, 0);
    if (XSetInputFocus(&x11wasm_browserDisplay.display, PointerRoot, RevertToNone,
	    CurrentTime) != Success) {
	goto cleanup;
    }
    (void)XGetInputFocus(&x11wasm_browserDisplay.display,
	    &focusAfterPointerRootWindow, &focusAfterPointerRootRevert);
    effectivePointerRootFocus = BrowserGetFocusWindow();
    if ((focusAfterNoneWindow != None)
	    || (focusAfterNoneRevert != RevertToPointerRoot)
	    || (focusAfterPointerRootWindow != PointerRoot)
	    || (focusAfterPointerRootRevert != RevertToNone)
	    || (effectivePointerRootFocus != x11wasm_browserDisplay.rootWindow)
	    || (XSetInputFocus(&x11wasm_browserDisplay.display,
		    x11wasm_browserDisplay.rootWindow, RevertToParent,
		    CurrentTime) != Success)) {
	goto cleanup;
    }
    BrowserUpdatePointerState(x11wasm_browserDisplay.rootWindow, 0, 0, 0);
    BrowserClearEventQueue();

    memset(&attributes, 0, sizeof(attributes));
    attributes.event_mask = StructureNotifyMask;
    notifyWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 1, 1, 2, 2, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen),
	    CWEventMask, &attributes);
    if (notifyWindow == None) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    timestampSelection = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_TIMESTAMP_SELECTION", False);
    if ((timestampSelection == None)
	    || (XSetSelectionOwner(&x11wasm_browserDisplay.display,
		    timestampSelection, window, CurrentTime) != Success)) {
	goto cleanup;
    }
    selectionOwnerTime = x11wasm_eventTime;
    selectionInitialOwner = XGetSelectionOwner(&x11wasm_browserDisplay.display,
	    timestampSelection);
    if ((selectionOwnerTime <= 1)
	    || (XSetSelectionOwner(&x11wasm_browserDisplay.display,
		    timestampSelection, notifyWindow, selectionOwnerTime - 1)
		!= Success)) {
	goto cleanup;
    }
    selectionAfterStaleTime = XGetSelectionOwner(&x11wasm_browserDisplay.display,
	    timestampSelection);
    if (XSetSelectionOwner(&x11wasm_browserDisplay.display, timestampSelection,
	    notifyWindow, x11wasm_eventTime + 1) != Success) {
	goto cleanup;
    }
    selectionAfterFutureTime = XGetSelectionOwner(&x11wasm_browserDisplay.display,
	    timestampSelection);
    if (XSetSelectionOwner(&x11wasm_browserDisplay.display, timestampSelection,
	    notifyWindow, CurrentTime) != Success) {
	goto cleanup;
    }
    selectionAfterCurrentTime = XGetSelectionOwner(&x11wasm_browserDisplay.display,
	    timestampSelection);
    if ((selectionInitialOwner != window)
	    || (selectionAfterStaleTime != window)
	    || (selectionAfterFutureTime != window)
	    || (selectionAfterCurrentTime != notifyWindow)
	    || (XSetSelectionOwner(&x11wasm_browserDisplay.display,
		    timestampSelection, None, CurrentTime) != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    destroyedWindow = notifyWindow;
    if (XDestroyWindow(&x11wasm_browserDisplay.display, notifyWindow) != Success) {
	goto cleanup;
    }
    notifyWindow = None;
    if (!BrowserPopMatchingEvent(destroyedWindow, StructureNotifyMask,
	    &structureEvent)
	    || (structureEvent.type != DestroyNotify)
	    || (structureEvent.xdestroywindow.event != destroyedWindow)
	    || (structureEvent.xdestroywindow.window != destroyedWindow)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if (BrowserPopMatchingEvent(destroyedWindow, StructureNotifyMask,
	    &structureEvent)) {
	goto cleanup;
    }
    destroyedWindow = None;
    BrowserClearEventQueue();

    memset(&attributes, 0, sizeof(attributes));
    attributes.event_mask = StructureNotifyMask;
    destroyParentWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 1, 1, 8, 8, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen),
	    CWEventMask, &attributes);
    destroyChildWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    destroyParentWindow, 1, 1, 4, 4, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen),
	    CWEventMask, &attributes);
    destroyGrandchildWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    destroyChildWindow, 1, 1, 2, 2, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display, screen),
	    CWEventMask, &attributes);
    if ((destroyParentWindow == None) || (destroyChildWindow == None)
	    || (destroyGrandchildWindow == None)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    destroyedParentWindow = destroyParentWindow;
    destroyedChildWindow = destroyChildWindow;
    destroyedGrandchildWindow = destroyGrandchildWindow;
    if (XDestroyWindow(&x11wasm_browserDisplay.display, destroyParentWindow)
	    != Success) {
	goto cleanup;
    }
    destroyParentWindow = None;
    destroyChildWindow = None;
    destroyGrandchildWindow = None;
    if (!BrowserPopMatchingEvent(destroyedGrandchildWindow,
	    StructureNotifyMask, &structureEvent)
	    || (structureEvent.type != DestroyNotify)
	    || (structureEvent.xdestroywindow.window
		!= destroyedGrandchildWindow)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if (!BrowserPopMatchingEvent(destroyedChildWindow, StructureNotifyMask,
	    &structureEvent)
	    || (structureEvent.type != DestroyNotify)
	    || (structureEvent.xdestroywindow.window != destroyedChildWindow)) {
	goto cleanup;
    }
    memset(&structureEvent, 0, sizeof(structureEvent));
    if (!BrowserPopMatchingEvent(destroyedParentWindow, StructureNotifyMask,
	    &structureEvent)
	    || (structureEvent.type != DestroyNotify)
	    || (structureEvent.xdestroywindow.window != destroyedParentWindow)
	    || (X11WasmFindResource((XID)destroyedParentWindow) != NULL)
	    || (X11WasmFindResource((XID)destroyedChildWindow) != NULL)
	    || (X11WasmFindResource((XID)destroyedGrandchildWindow)
		!= NULL)) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    memset(&attributes, 0, sizeof(attributes));
    attributes.event_mask = ButtonPressMask | KeyPressMask;
    attributes.do_not_propagate_mask = ButtonReleaseMask;
    attributes.override_redirect = True;
    inputOnlyWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 2, 3, 4, 5, 0, CopyFromParent,
	    InputOnly, (Visual *)CopyFromParent,
	    CWEventMask | CWDontPropagate | CWOverrideRedirect, &attributes);
    if ((inputOnlyWindow == None)
	    || !XGetWindowAttributes(&x11wasm_browserDisplay.display, inputOnlyWindow,
		    &inputOnlyAttributesReturn)
	    || (inputOnlyAttributesReturn.c_class != InputOnly)
	    || (inputOnlyAttributesReturn.depth != 0)
	    || (inputOnlyAttributesReturn.border_width != 0)
	    || (inputOnlyAttributesReturn.visual != DefaultVisual(&x11wasm_browserDisplay.display, screen))
	    || (inputOnlyAttributesReturn.colormap != None)
	    || (inputOnlyAttributesReturn.your_event_mask
		    != (ButtonPressMask | KeyPressMask))
	    || (inputOnlyAttributesReturn.do_not_propagate_mask
		    != ButtonReleaseMask)
	    || (inputOnlyAttributesReturn.override_redirect != True)) {
	goto cleanup;
    }
    inputOnlyGC = XCreateGC(&x11wasm_browserDisplay.display,
	    (Drawable)inputOnlyWindow, 0, NULL);
    if (inputOnlyGC != NULL) {
	goto cleanup;
    }
    invalidInputOnlyWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 1, 1, 1, CopyFromParent,
	    InputOnly, (Visual *)CopyFromParent, 0, NULL);
    if (invalidInputOnlyWindow != None) {
	goto cleanup;
    }
    (void)XDestroyWindow(&x11wasm_browserDisplay.display, inputOnlyWindow);
    inputOnlyWindow = None;

    lookupEvent.type = KeyPress;
    lookupEvent.display = &x11wasm_browserDisplay.display;
    lookupEvent.window = window;
    lookupEvent.keycode = BrowserKeycodeFromKeySym(unicodeSnowman);
    lookupLength = XmbLookupString(NULL, &lookupEvent, lookupBuffer, 2,
	    &lookupSym, &lookupStatus);
    if ((lookupLength != 3) || (lookupStatus != XBufferOverflow)
	    || (lookupSym != unicodeSnowman)) {
	goto cleanup;
    }
    memset(lookupBuffer, 0, sizeof(lookupBuffer));
    lookupSym = NoSymbol;
    lookupStatus = 0;
    lookupLength = Xutf8LookupString(NULL, &lookupEvent, lookupBuffer,
	    (int)sizeof(lookupBuffer), &lookupSym, &lookupStatus);
    if ((lookupLength != 3) || (lookupStatus != XLookupBoth)
	    || (lookupSym != unicodeSnowman)
	    || (memcmp(lookupBuffer, "\xe2\x98\x83", 3) != 0)) {
	goto cleanup;
    }
    memset(lookupBuffer, 0, sizeof(lookupBuffer));
    lookupSym = NoSymbol;
    lookupStatus = 0;
    lookupEvent.keycode = BrowserKeycodeFromKeySym((KeySym)0x00e9U);
    lookupLength = Xutf8LookupString(NULL, &lookupEvent, lookupBuffer, 1,
	    &lookupSym, &lookupStatus);
    if ((lookupLength != 2) || (lookupStatus != XBufferOverflow)
	    || (lookupSym != (KeySym)0x00e9U)) {
	goto cleanup;
    }
    memset(lookupBuffer, 0, sizeof(lookupBuffer));
    lookupSym = NoSymbol;
    lookupStatus = 0;
    lookupLength = Xutf8LookupString(NULL, &lookupEvent, lookupBuffer,
	    (int)sizeof(lookupBuffer), &lookupSym, &lookupStatus);
    if ((lookupLength != 2) || (lookupStatus != XLookupBoth)
	    || (lookupSym != (KeySym)0x00e9U)
	    || (memcmp(lookupBuffer, "\xc3\xa9", 2) != 0)) {
	goto cleanup;
    }
    utf8CodepointLength = X11WasmUtfToCodepoint("\360\237\230\200",
	    &utf8Codepoint);
    if ((utf8CodepointLength != 4) || (utf8Codepoint != 0x1f600U)) {
	goto cleanup;
    }
    utf8CodepointLength = X11WasmUtfToCodepoint("\360(", &utf8Codepoint);
    if ((utf8CodepointLength != 1) || (utf8Codepoint != 0xfffdU)) {
	goto cleanup;
    }

    listValues[0] = (char *)"alpha";
    listValues[1] = (char *)"beta";
    if (!XStringListToTextProperty(listValues, 2, &listProp)
	    || !XTextPropertyToStringList(&listProp, &stringList,
		    &stringCount)
	    || (stringCount != 2) || (strcmp(stringList[0], "alpha") != 0)
	    || (strcmp(stringList[1], "beta") != 0)) {
	goto cleanup;
    }
    XFreeStringList(stringList);
    stringList = NULL;
    stringCount = -1;
    if ((XmbTextPropertyToTextList(&x11wasm_browserDisplay.display, &listProp,
	    &stringList, &stringCount) != Success)
	    || (stringCount != 2) || (strcmp(stringList[0], "alpha") != 0)
	    || (strcmp(stringList[1], "beta") != 0)) {
	goto cleanup;
    }
    XFreeStringList(stringList);
    stringList = NULL;
    stringCount = -1;
    if ((Xutf8TextPropertyToTextList(&x11wasm_browserDisplay.display, &listProp,
	    &stringList, &stringCount) != Success)
	    || (stringCount != 2) || (strcmp(stringList[0], "alpha") != 0)
	    || (strcmp(stringList[1], "beta") != 0)) {
	goto cleanup;
    }
    XFreeStringList(stringList);
    stringList = NULL;
    stringCount = -1;

    XFree(listProp.value);
    memset(&listProp, 0, sizeof(listProp));
    if (!XStringListToTextProperty(NULL, 0, &listProp)
	    || (listProp.encoding != XA_STRING) || (listProp.format != 8)
	    || (listProp.nitems != 0) || (listProp.value == NULL)
	    || (listProp.value[0] != '\0')
	    || !XTextPropertyToStringList(&listProp, &stringList,
		    &stringCount)
	    || (stringCount != 0) || (stringList != NULL)) {
	goto cleanup;
    }
    XFree(listProp.value);
    memset(&listProp, 0, sizeof(listProp));

    emptyListValues[0] = (char *)"";
    emptyListValues[1] = (char *)"middle";
    emptyListValues[2] = (char *)"";
    if (!XStringListToTextProperty(emptyListValues, 3, &listProp)
	    || (listProp.encoding != XA_STRING) || (listProp.format != 8)
	    || (listProp.nitems != 8)
	    || (memcmp(listProp.value, "\0middle\0", 8) != 0)
	    || !XTextPropertyToStringList(&listProp, &stringList,
		    &stringCount)
	    || (stringCount != 3)
	    || (strcmp(stringList[0], "") != 0)
	    || (strcmp(stringList[1], "middle") != 0)
	    || (strcmp(stringList[2], "") != 0)) {
	goto cleanup;
    }
    XFreeStringList(stringList);
    stringList = NULL;
    stringCount = -1;

    mbValues[0] = (char *)"compound";
    utf8Values[0] = (char *)"utf8";
    stdValues[0] = (char *)"caf\303\251";
    if ((XmbTextListToTextProperty(&x11wasm_browserDisplay.display, mbValues, 1,
	    XCompoundTextStyle, &mbProp) != Success)
	    || (mbProp.encoding != BrowserCompoundTextAtom())
	    || (XmbTextPropertyToTextList(&x11wasm_browserDisplay.display, &mbProp,
		    &stringList, &stringCount) != Success)
	    || (stringCount != 1) || (strcmp(stringList[0], "compound") != 0)) {
	goto cleanup;
    }
    XFreeStringList(stringList);
    stringList = NULL;
    stringCount = -1;
    if ((Xutf8TextListToTextProperty(&x11wasm_browserDisplay.display, stdValues, 1,
	    XStdICCTextStyle, &stdProp) != Success)
	    || (stdProp.encoding != XA_STRING)
	    || (stdProp.nitems != 4)
	    || (memcmp(stdProp.value, "caf\351", 4) != 0)
	    || (Xutf8TextPropertyToTextList(&x11wasm_browserDisplay.display, &stdProp,
		    &stringList, &stringCount) != Success)
	    || (stringCount != 1)
	    || (strcmp(stringList[0], "caf\303\251") != 0)) {
	goto cleanup;
    }
    XFreeStringList(stringList);
    stringList = NULL;
    stringCount = -1;
    XFree(stdProp.value);
    memset(&stdProp, 0, sizeof(stdProp));
    stdValues[0] = (char *)"\346\227\245\346\234\254";
    if ((Xutf8TextListToTextProperty(&x11wasm_browserDisplay.display, stdValues, 1,
	    XStdICCTextStyle, &stdProp) != Success)
	    || (stdProp.encoding != BrowserCompoundTextAtom())
	    || (Xutf8TextPropertyToTextList(&x11wasm_browserDisplay.display, &stdProp,
		    &stringList, &stringCount) != Success)
	    || (stringCount != 1)
	    || (strcmp(stringList[0], "\346\227\245\346\234\254") != 0)) {
	goto cleanup;
    }
    XFreeStringList(stringList);
    stringList = NULL;
    stringCount = -1;
    XFree(stdProp.value);
    memset(&stdProp, 0, sizeof(stdProp));
    stdValues[0] = (char *)"\360\237\230\200";
    if ((Xutf8TextListToTextProperty(&x11wasm_browserDisplay.display, stdValues, 1,
	    XStdICCTextStyle, &stdProp) != Success)
	    || (stdProp.encoding != BrowserCompoundTextAtom())
	    || (Xutf8TextPropertyToTextList(&x11wasm_browserDisplay.display, &stdProp,
		    &stringList, &stringCount) != Success)
	    || (stringCount != 1)
	    || (strcmp(stringList[0], "\360\237\230\200") != 0)) {
	goto cleanup;
    }
    XFreeStringList(stringList);
    stringList = NULL;
    stringCount = -1;
    XFree(stdProp.value);
    memset(&stdProp, 0, sizeof(stdProp));
    if ((Xutf8TextListToTextProperty(&x11wasm_browserDisplay.display, utf8Values, 1,
	    XUTF8StringStyle, &utf8Prop) != Success)
	    || (utf8Prop.encoding != BrowserUtf8StringAtom())
	    || (Xutf8TextPropertyToTextList(&x11wasm_browserDisplay.display, &utf8Prop,
		    &stringList, &stringCount) != Success)
	    || (stringCount != 1) || (strcmp(stringList[0], "utf8") != 0)) {
	goto cleanup;
    }
    XFreeStringList(stringList);
    stringList = NULL;

    wideValues[0] = wideValue;
    if ((XwcTextListToTextProperty(&x11wasm_browserDisplay.display, wideValues, 1,
	    XUTF8StringStyle, &wideProp) != Success)
	    || (wideProp.encoding != BrowserUtf8StringAtom())
	    || (XwcTextPropertyToTextList(&x11wasm_browserDisplay.display, &wideProp,
		    &wideList, &wideCount) != Success)
	    || (wideCount != 1) || (wcscmp(wideList[0], wideValue) != 0)) {
	goto cleanup;
    }
    XwcFreeStringList(wideList);
    wideList = NULL;
    wideCount = -1;
    XFree(wideProp.value);
    memset(&wideProp, 0, sizeof(wideProp));
    wideValues[0] = astralWideValue;
    if ((XwcTextListToTextProperty(&x11wasm_browserDisplay.display, wideValues, 1,
	    XUTF8StringStyle, &wideProp) != Success)
	    || (wideProp.encoding != BrowserUtf8StringAtom())
	    || (XwcTextPropertyToTextList(&x11wasm_browserDisplay.display, &wideProp,
		    &wideList, &wideCount) != Success)
	    || (wideCount != 1)
	    || (wcscmp(wideList[0], astralWideValue) != 0)) {
	goto cleanup;
    }
    XwcFreeStringList(wideList);
    wideList = NULL;
    wideCount = -1;

    listedFontNames = XListFonts(&x11wasm_browserDisplay.display,
	    "-*-Courier-*-*-*-*-*-*-*-*-*-*-*-*", 10, &listedFontCount);
    if ((listedFontNames == NULL) || (listedFontCount < 1)
	    || (strstr(listedFontNames[0], "Courier") == NULL)) {
	goto cleanup;
    }
    XFreeFontNames(listedFontNames);
    listedFontNames = NULL;
    listedFontCount = -1;
    listedFontNames = XListFonts(&x11wasm_browserDisplay.display,
	    "-*-NoSuchFamily-*-*-*-*-*-*-*-*-*-*-*-*", 10,
	    &listedFontCount);
    if ((listedFontNames != NULL) || (listedFontCount != 0)) {
	goto cleanup;
    }
    listedFontCount = -1;
    listedFontNames = XListFonts(&x11wasm_browserDisplay.display, "*", 1,
	    &listedFontCount);
    if ((listedFontNames == NULL) || (listedFontCount != 1)
	    || (listedFontNames[0] == NULL) || (listedFontNames[1] != NULL)) {
	goto cleanup;
    }
    XFreeFontNames(listedFontNames);
    listedFontNames = NULL;
    listedFontCount = -1;
    listedFontNames = XListFonts(&x11wasm_browserDisplay.display,
	    "CustomBrowserFamily", 10, &listedFontCount);
    if ((listedFontNames == NULL) || (listedFontCount != 1)
	    || (strstr(listedFontNames[0], "CustomBrowserFamily") == NULL)) {
	goto cleanup;
    }
    XFreeFontNames(listedFontNames);
    listedFontNames = NULL;

    listedFontInfoNames = XListFontsWithInfo(&x11wasm_browserDisplay.display,
	    "-*-Courier-*-*-*-*-*-*-*-*-*-*-*-*", 10,
	    &listedFontInfoCount, &listedFontInfo);
    if ((listedFontInfoNames == NULL) || (listedFontInfo == NULL)
	    || (listedFontInfoCount < 1)
	    || (strstr(listedFontInfoNames[0], "Courier") == NULL)
	    || (listedFontInfo[0].ascent <= 0)
	    || (listedFontInfo[0].descent <= 0)
	    || (listedFontInfo[0].n_properties <= 0)
	    || !XGetFontProperty(&listedFontInfo[0], XA_FONT,
		    &fontPropertyValue)
	    || (fontPropertyValue == None)) {
	goto cleanup;
    }
    XFreeFontInfo(listedFontInfoNames, listedFontInfo,
	    listedFontInfoCount);
    listedFontInfoNames = NULL;
    listedFontInfo = NULL;
    listedFontInfoCount = -1;
    listedFontInfoNames = XListFontsWithInfo(&x11wasm_browserDisplay.display,
	    "-*-NoSuchFamily-*-*-*-*-*-*-*-*-*-*-*-*", 10,
	    &listedFontInfoCount, &listedFontInfo);
    if ((listedFontInfoNames != NULL) || (listedFontInfo != NULL)
	    || (listedFontInfoCount != 0)) {
	goto cleanup;
    }
    listedFontInfoCount = -1;

    fontPathList = XGetFontPath(&x11wasm_browserDisplay.display, &fontPathCount);
    if ((fontPathList == NULL) || (fontPathCount < 1)
	    || (fontPathList[0] == NULL)) {
	goto cleanup;
    }
    XFreeFontPath(fontPathList);
    fontPathList = NULL;
    fontPathCount = -1;
    if (XSetFontPath(&x11wasm_browserDisplay.display, customFontPath, 2)
	    != Success) {
	goto cleanup;
    }
    fontPathList = XGetFontPath(&x11wasm_browserDisplay.display, &fontPathCount);
    if ((fontPathList == NULL) || (fontPathCount != 2)
	    || (strcmp(fontPathList[0], customFontPath[0]) != 0)
	    || (strcmp(fontPathList[1], customFontPath[1]) != 0)
	    || (fontPathList[2] != NULL)) {
	goto cleanup;
    }
    XFreeFontPath(fontPathList);
    fontPathList = NULL;
    fontPathCount = -1;
    if (XSetFontPath(&x11wasm_browserDisplay.display, NULL, 0) != Success) {
	goto cleanup;
    }
    fontPathList = XGetFontPath(&x11wasm_browserDisplay.display, &fontPathCount);
    if ((fontPathList == NULL) || (fontPathCount < 1)
	    || (fontPathList[0] == NULL)) {
	goto cleanup;
    }
    XFreeFontPath(fontPathList);
    fontPathList = NULL;
    fontPathCount = -1;
    BrowserClearFontPath();

    fontSet = XCreateFontSet(&x11wasm_browserDisplay.display, "fixed, Courier",
	    &missingCharsets, &missingCharsetCount, &defaultString);
    fontSetExtents = XExtentsOfFontSet(fontSet);
    fontSetFontCount = XFontsOfFontSet(fontSet, &fontStructList,
	    &fontNameList);
    if ((fontSet == NULL) || (missingCharsets != NULL)
	    || (missingCharsetCount != 0) || (defaultString == NULL)
	    || (strcmp(defaultString, "") != 0)
	    || (fontSetExtents == NULL)
	    || (fontSetExtents->max_logical_extent.width == 0)
	    || (XBaseFontNameListOfFontSet(fontSet) == NULL)
	    || (strcmp(XBaseFontNameListOfFontSet(fontSet), "fixed, Courier")
		    != 0)
	    || (XLocaleOfFontSet(fontSet) == NULL)
	    || (XLocaleOfFontSet(fontSet)[0] == '\0')
	    || XContextDependentDrawing(fontSet)
	    || XDirectionalDependentDrawing(fontSet)
	    || XContextualDrawing(fontSet)
	    || (fontSetFontCount != 2)
	    || (fontStructList == NULL) || (fontStructList[0] == NULL)
	    || (fontStructList[1] == NULL)
	    || (fontNameList == NULL) || (fontNameList[0] == NULL)
	    || (fontNameList[1] == NULL)
	    || (fontNameList[0][0] == '\0')
	    || (strstr(fontNameList[1], "Courier") == NULL)
	    || (fontStructList[0]->max_bounds.width
		    != (short)fontSetExtents->max_logical_extent.width)
	    || (XTextWidth(fontStructList[0], "abc", 3) <= 0)
	    || (XTextWidth(fontStructList[1], "abc", 3) <= 0)) {
	goto cleanup;
    }
    fontUtf8Width = Xutf8TextEscapement(fontSet, "abc", 3);
    fontWideWidth = XwcTextEscapement(fontSet, fontWideText, 2);
    if ((fontUtf8Width <= 0) || (fontWideWidth <= 0)
	    || (XmbTextEscapement(fontSet, "abc", 3) != fontUtf8Width)
	    || (Xutf8TextExtents(fontSet, "abc", 3, &fontInkExtent,
		    &fontLogicalExtent) != fontUtf8Width)
	    || (fontLogicalExtent.width != (unsigned short)fontUtf8Width)
	    || (fontLogicalExtent.height == 0)
	    || (fontInkExtent.width != fontLogicalExtent.width)
	    || (XmbTextExtents(fontSet, "abc", 3, NULL,
		    &fontOverallLogicalExtent) != fontUtf8Width)
	    || (fontOverallLogicalExtent.width
		    != (unsigned short)fontUtf8Width)
	    || (XwcTextExtents(fontSet, fontWideText, 2, NULL,
		    &fontOverallLogicalExtent) != fontWideWidth)
	    || (fontOverallLogicalExtent.width
		    != (unsigned short)fontWideWidth)
	    || (Xutf8TextPerCharExtents(fontSet, "abc", 3, fontPerCharInk,
		    fontPerCharLogical, 2, &fontCharCount,
		    &fontOverallInkExtent, &fontOverallLogicalExtent) != False)
	    || (fontCharCount != 3)
	    || (fontOverallLogicalExtent.width
		    != (unsigned short)fontUtf8Width)
	    || (Xutf8TextPerCharExtents(fontSet, "abc", 3, fontPerCharInk,
		    fontPerCharLogical, 4, &fontCharCount,
		    &fontOverallInkExtent, &fontOverallLogicalExtent) != True)
	    || (fontCharCount != 3)
	    || (fontPerCharLogical[0].width == 0)
	    || (fontPerCharLogical[1].x
		    != (short)fontPerCharLogical[0].width)
	    || (fontPerCharInk[2].height != fontPerCharLogical[2].height)
	    || (XmbTextPerCharExtents(fontSet, "abc", 3, fontPerCharInk,
		    fontPerCharLogical, 4, &fontCharCount,
		    &fontOverallInkExtent, &fontOverallLogicalExtent) != True)
	    || (fontCharCount != 3)
	    || (fontOverallLogicalExtent.width
		    != (unsigned short)fontUtf8Width)
	    || (fontPerCharLogical[2].x
		    != (short)(fontPerCharLogical[0].width
			    + fontPerCharLogical[1].width))
	    || (XwcTextPerCharExtents(fontSet, fontWideText, 2,
		    fontPerCharInk, fontPerCharLogical, 4, &fontCharCount,
		    NULL, &fontOverallLogicalExtent) != True)
	    || (fontCharCount != 2)
	    || (fontOverallLogicalExtent.width
		    != (unsigned short)fontWideWidth)) {
	goto cleanup;
    }
    memset(longText, 'W', sizeof(longText));
    fontLongPerCharLogical = (XRectangle *)ckalloc(sizeof(XRectangle)
	    * sizeof(longText));
    memset(fontLongPerCharLogical, 0, sizeof(XRectangle) * sizeof(longText));
    fontLongWidth = Xutf8TextEscapement(fontSet, longText,
	    (int)sizeof(longText));
    fontLongClampedWidth = (fontLongWidth > (int)USHRT_MAX)
	    ? USHRT_MAX : (unsigned short)fontLongWidth;
    if ((fontLongWidth <= SHRT_MAX)
	    || (Xutf8TextExtents(fontSet, longText, (int)sizeof(longText),
		    &fontInkExtent, &fontLogicalExtent) != fontLongWidth)
	    || (fontLogicalExtent.width != fontLongClampedWidth)
	    || (Xutf8TextPerCharExtents(fontSet, longText,
		    (int)sizeof(longText), NULL, fontLongPerCharLogical,
		    (int)sizeof(longText), &fontCharCount,
		    &fontOverallInkExtent, &fontOverallLogicalExtent) != True)
	    || (fontCharCount != (int)sizeof(longText))
	    || (fontOverallLogicalExtent.width != fontLongClampedWidth)
	    || (fontLongPerCharLogical[sizeof(longText) - 1U].x
		    != SHRT_MAX)) {
	goto cleanup;
    }
    textPixmap = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 96, 32,
	    (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display, screen));
    textGC = (textPixmap != None)
	    ? XCreateGC(&x11wasm_browserDisplay.display, textPixmap, 0, NULL)
	    : NULL;
    if ((textPixmap == None) || (textGC == NULL)
	    || (XSetForeground(&x11wasm_browserDisplay.display, textGC, 0x00ff0000UL)
		    != Success)
	    || (XSetBackground(&x11wasm_browserDisplay.display, textGC, 0x00334455UL)
		    != Success)) {
	goto cleanup;
    }
    Xutf8DrawString(&x11wasm_browserDisplay.display, (Drawable)textPixmap, fontSet,
	    textGC, 1, 12, "utf8", 4);
    XmbDrawString(&x11wasm_browserDisplay.display, (Drawable)textPixmap, fontSet,
	    textGC, 1, 20, "mb", 2);
    XwcDrawString(&x11wasm_browserDisplay.display, (Drawable)textPixmap, fontSet,
	    textGC, 28, 20, fontDrawWideText, 1);
    {
	XmbTextItem utf8Items[2];
	XwcTextItem wideItems[1];

	memset(utf8Items, 0, sizeof(utf8Items));
	memset(wideItems, 0, sizeof(wideItems));
	utf8Items[0].chars = (char *)"A";
	utf8Items[0].nchars = 1;
	utf8Items[0].delta = 1;
	utf8Items[0].font_set = fontSet;
	utf8Items[1].chars = (char *)"B";
	utf8Items[1].nchars = 1;
	utf8Items[1].font_set = fontSet;
	Xutf8DrawText(&x11wasm_browserDisplay.display, (Drawable)textPixmap, textGC,
		1, 28, utf8Items, 2);
	XmbDrawText(&x11wasm_browserDisplay.display, (Drawable)textPixmap, textGC,
		32, 28, utf8Items, 2);
	wideItems[0].chars = fontDrawWideText;
	wideItems[0].nchars = 1;
	wideItems[0].font_set = fontSet;
	XwcDrawText(&x11wasm_browserDisplay.display, (Drawable)textPixmap, textGC,
		64, 28, wideItems, 1);
    }
    Xutf8DrawImageString(&x11wasm_browserDisplay.display, (Drawable)textPixmap,
	    fontSet, textGC, 4, 24, " ", 1);
    XmbDrawImageString(&x11wasm_browserDisplay.display, (Drawable)textPixmap,
	    fontSet, textGC, 20, 24, " ", 1);
    XwcDrawImageString(&x11wasm_browserDisplay.display, (Drawable)textPixmap,
	    fontSet, textGC, 36, 24, fontDrawWideSpace, 1);
    (void)XFlush(&x11wasm_browserDisplay.display);
    textReadback = XGetImage(&x11wasm_browserDisplay.display, textPixmap, 4,
	    24 + fontLogicalExtent.y, 40, 1, AllPlanes, ZPixmap);
    if ((textReadback == NULL)
	    || ((XGetPixel(textReadback, 0, 0) & 0x00ffffffUL)
		    != 0x00334455UL)
	    || ((XGetPixel(textReadback, 16, 0) & 0x00ffffffUL)
		    != 0x00334455UL)
	    || ((XGetPixel(textReadback, 32, 0) & 0x00ffffffUL)
		    != 0x00334455UL)) {
	goto cleanup;
    }
    (void)XDestroyImage(textReadback);
    textReadback = NULL;
    (void)XFreeGC(&x11wasm_browserDisplay.display, textGC);
    textGC = NULL;
    (void)XFreePixmap(&x11wasm_browserDisplay.display, textPixmap);
    textPixmap = None;

    inputMethod = XOpenIM(&x11wasm_browserDisplay.display, NULL, NULL, NULL);
    testCursor = XCreateFontCursor(&x11wasm_browserDisplay.display, XC_watch);
    if (testCursor == None) {
	goto cleanup;
    }
    preeditArea.x = 1;
    preeditArea.y = 2;
    preeditArea.width = 80;
    preeditArea.height = 20;
    preeditAreaNeeded.x = 3;
    preeditAreaNeeded.y = 4;
    preeditAreaNeeded.width = 90;
    preeditAreaNeeded.height = 30;
    statusArea.x = 5;
    statusArea.y = 6;
    statusArea.width = 70;
    statusArea.height = 16;
    preeditSpot.x = 9;
    preeditSpot.y = 13;
    preeditAttributes = XVaCreateNestedList(0,
	    XNArea, &preeditArea,
	    XNAreaNeeded, &preeditAreaNeeded,
	    XNSpotLocation, &preeditSpot,
	    XNForeground, preeditForeground,
	    XNBackground, preeditBackground,
	    XNFontSet, fontSet,
	    XNLineSpace, preeditLineSpace,
	    XNCursor, testCursor,
	    NULL);
    statusAttributes = XVaCreateNestedList(0,
	    XNArea, &statusArea,
	    XNBackground, statusBackground,
	    NULL);
    inputContext = XCreateIC(inputMethod,
	    XNInputStyle, XIMPreeditPosition | XIMStatusNothing,
	    XNClientWindow, x11wasm_browserDisplay.rootWindow,
	    XNFocusWindow, x11wasm_browserDisplay.rootWindow,
	    XNPreeditAttributes, preeditAttributes,
	    XNStatusAttributes, statusAttributes,
	    NULL);
    XFree(preeditAttributes);
    preeditAttributes = NULL;
    XFree(statusAttributes);
    statusAttributes = NULL;
    preeditFontSetReturn = NULL;
    preeditForegroundReturn = 0;
    preeditBackgroundReturn = 0;
    preeditLineSpaceReturn = 0;
    preeditCursorReturn = None;
    statusBackgroundReturn = 0;
    preeditAttributes = XVaCreateNestedList(0,
	    XNArea, &preeditAreaReturn,
	    XNAreaNeeded, &preeditAreaNeededReturn,
	    XNSpotLocation, &preeditSpotReturn,
	    XNForeground, &preeditForegroundReturn,
	    XNBackground, &preeditBackgroundReturn,
	    XNFontSet, &preeditFontSetReturn,
	    XNLineSpace, &preeditLineSpaceReturn,
	    XNCursor, &preeditCursorReturn,
	    NULL);
    statusAttributes = XVaCreateNestedList(0,
	    XNArea, &statusAreaReturn,
	    XNBackground, &statusBackgroundReturn,
	    NULL);
    if ((inputMethod == NULL) || (inputContext == NULL)
	    || (XGetICValues(inputContext, XNInputStyle, &icInputStyleReturn,
		    XNPreeditAttributes, preeditAttributes,
		    XNStatusAttributes, statusAttributes, NULL) != NULL)
	    || (icInputStyleReturn
		    != (XIMPreeditPosition | XIMStatusNothing))
	    || !preeditAreaReturn || (preeditAreaReturn->x != 1) || (preeditAreaReturn->y != 2)
	    || (preeditAreaReturn->width != 80)
	    || (preeditAreaReturn->height != 20)
	    || !preeditAreaNeededReturn || (preeditAreaNeededReturn->x != 3)
	    || (preeditAreaNeededReturn->y != 4)
	    || (preeditAreaNeededReturn->width != 90)
	    || (preeditAreaNeededReturn->height != 30)
	    || !preeditSpotReturn || (preeditSpotReturn->x != 9) || (preeditSpotReturn->y != 13)
	    || (preeditForegroundReturn != preeditForeground)
	    || (preeditBackgroundReturn != preeditBackground)
	    || (preeditFontSetReturn != fontSet)
	    || (preeditLineSpaceReturn != preeditLineSpace)
	    || (preeditCursorReturn != testCursor)
	    || !statusAreaReturn || (statusAreaReturn->x != 5) || (statusAreaReturn->y != 6)
	    || (statusAreaReturn->width != 70)
	    || (statusAreaReturn->height != 16)
	    || (statusBackgroundReturn != statusBackground)) {
	goto cleanup;
    }
    XFree(preeditAttributes);
    preeditAttributes = NULL;
    XFree(statusAttributes);
    statusAttributes = NULL;
    (void)XFreeCursor(&x11wasm_browserDisplay.display, testCursor);
    testCursor = None;

    XFree(preeditSpotReturn);
    preeditSpotReturn = NULL;
    preeditSpot.x = 21;
    preeditSpot.y = 34;
    preeditAttributes = XVaCreateNestedList(0, XNSpotLocation, &preeditSpot,
	    NULL);
    if (XSetICValues(inputContext, XNPreeditAttributes, preeditAttributes,
	    NULL) != NULL) {
	goto cleanup;
    }
    XFree(preeditAttributes);
    preeditAttributes = NULL;
    preeditFontSetReturn = NULL;
    preeditAttributes = XVaCreateNestedList(0,
	    XNSpotLocation, &preeditSpotReturn,
	    XNFontSet, &preeditFontSetReturn,
	    NULL);
    if ((XGetICValues(inputContext, XNPreeditAttributes, preeditAttributes,
		    NULL) != NULL)
	    || !preeditSpotReturn || (preeditSpotReturn->x != 21) || (preeditSpotReturn->y != 34)
	    || (preeditFontSetReturn != fontSet)) {
	goto cleanup;
    }
    XFree(preeditAttributes);
    preeditAttributes = NULL;
    XDestroyIC(inputContext);
    inputContext = XCreateIC(inputMethod,
	    XNInputStyle, XIMPreeditPosition | XIMStatusNothing,
	    XNClientWindow, x11wasm_browserDisplay.rootWindow,
	    XNFocusWindow, x11wasm_browserDisplay.rootWindow,
	    NULL);
    preeditFontSetReturn = fontSet;
    preeditAttributes = XVaCreateNestedList(0, XNFontSet,
	    &preeditFontSetReturn, NULL);
    if ((inputContext == NULL)
	    || (XGetICValues(inputContext, XNPreeditAttributes,
		    preeditAttributes, NULL) != NULL)
	    || (preeditFontSetReturn != NULL)) {
	goto cleanup;
    }
    XFree(preeditAttributes);
    preeditAttributes = NULL;
    XDestroyIC(inputContext);
    inputContext = NULL;
    (void)XCloseIM(inputMethod);
    inputMethod = NULL;

    titleValues[0] = (char *)"Roundtrip Title";
    iconValues[0] = (char *)"Roundtrip Icon";
    machineValues[0] = (char *)"browser-host";
    customValues[0] = (char *)"custom text";
    commandArgv[0] = (char *)"x11wasm-test";
    commandArgv[1] = (char *)"x11-app";
    if (!XStringListToTextProperty(titleValues, 1, &titleProp)
	    || !XStringListToTextProperty(iconValues, 1, &iconProp)
	    || !XStringListToTextProperty(machineValues, 1, &machineProp)
	    || !XStringListToTextProperty(customValues, 1, &customProp)) {
	goto cleanup;
    }
    classHint.res_name = (char *)"x11wasm";
    classHint.res_class = (char *)"X11WasmTest";
    normalHints.flags = PMinSize | PMaxSize | PResizeInc | PBaseSize;
    normalHints.min_width = 12;
    normalHints.min_height = 13;
    normalHints.max_width = 240;
    normalHints.max_height = 241;
    normalHints.width_inc = 2;
    normalHints.height_inc = 3;
    normalHints.base_width = 10;
    normalHints.base_height = 11;
    wmHints.flags = InputHint | StateHint;
    wmHints.input = True;
    wmHints.initial_state = NormalState;
    XSetWMProperties(&x11wasm_browserDisplay.display, window, &titleProp, &iconProp,
	    commandArgv, 2, &normalHints, &wmHints, &classHint);
    if (!XGetWMName(&x11wasm_browserDisplay.display, window, &readProp)
	    || !BrowserTestTextPropertyEquals(&readProp, "Roundtrip Title")) {
	goto cleanup;
    }
    XFree(readProp.value);
    memset(&readProp, 0, sizeof(readProp));
    if (!XGetWMIconName(&x11wasm_browserDisplay.display, window, &readProp)
	    || !BrowserTestTextPropertyEquals(&readProp, "Roundtrip Icon")) {
	goto cleanup;
    }
    XFree(readProp.value);
    memset(&readProp, 0, sizeof(readProp));
    if (!XGetClassHint(&x11wasm_browserDisplay.display, window, &classHintReturn)
	    || (strcmp(classHintReturn.res_name, "x11wasm") != 0)
	    || (strcmp(classHintReturn.res_class, "X11WasmTest") != 0)) {
	goto cleanup;
    }
    XFree(classHintReturn.res_name);
    XFree(classHintReturn.res_class);
    memset(&classHintReturn, 0, sizeof(classHintReturn));
    malformedPropertyData[0] = (unsigned int)XA_WM_CLASS;
    malformedPropertyData[1] = (unsigned int)XA_WM_COMMAND;
    malformedPropertyData[2] = (unsigned int)XA_WM_HINTS;
    malformedPropertyData[3] = (unsigned int)XA_WM_NORMAL_HINTS;
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window, XA_WM_CLASS,
		    XA_ATOM, 32, PropModeReplace,
		    (const unsigned char *)malformedPropertyData, 1)
	    != Success)
	    || XGetClassHint(&x11wasm_browserDisplay.display, window,
		    &classHintReturn)
	    || (classHintReturn.res_name != NULL)
	    || (classHintReturn.res_class != NULL)) {
	goto cleanup;
    }
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window, XA_WM_CLASS,
		    XA_STRING, 32, PropModeReplace,
		    (const unsigned char *)malformedPropertyData, 1)
	    != Success)
	    || XGetClassHint(&x11wasm_browserDisplay.display, window,
		    &classHintReturn)
	    || (classHintReturn.res_name != NULL)
	    || (classHintReturn.res_class != NULL)) {
	goto cleanup;
    }
    if (!XGetCommand(&x11wasm_browserDisplay.display, window, &commandArgvReturn,
	    &commandArgcReturn)
	    || (commandArgcReturn != 2)
	    || (strcmp(commandArgvReturn[0], "x11wasm-test") != 0)
	    || (strcmp(commandArgvReturn[1], "x11-app") != 0)) {
	goto cleanup;
    }
    XFreeStringList(commandArgvReturn);
    commandArgvReturn = NULL;
    commandArgcReturn = -1;
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window, XA_WM_COMMAND,
		    XA_ATOM, 32, PropModeReplace,
		    (const unsigned char *)malformedPropertyData, 1)
	    != Success)
	    || XGetCommand(&x11wasm_browserDisplay.display, window,
		    &commandArgvReturn, &commandArgcReturn)
	    || (commandArgcReturn != 0) || (commandArgvReturn != NULL)) {
	goto cleanup;
    }
    commandArgcReturn = -1;
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window, XA_WM_COMMAND,
		    XA_STRING, 32, PropModeReplace,
		    (const unsigned char *)malformedPropertyData, 1)
	    != Success)
	    || XGetCommand(&x11wasm_browserDisplay.display, window,
		    &commandArgvReturn, &commandArgcReturn)
	    || (commandArgcReturn != 0) || (commandArgvReturn != NULL)) {
	goto cleanup;
    }
    if (XSetCommand(&x11wasm_browserDisplay.display, window, commandArgv, 2)
	    != Success) {
	goto cleanup;
    }
    commandArgcReturn = -1;
    wmHintsReturn = XGetWMHints(&x11wasm_browserDisplay.display, window);
    if ((wmHintsReturn == NULL)
	    || (wmHintsReturn->flags != wmHints.flags)
	    || (wmHintsReturn->input != True)
	    || (wmHintsReturn->initial_state != NormalState)) {
	goto cleanup;
    }
    XFree(wmHintsReturn);
    wmHintsReturn = NULL;
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window, XA_WM_HINTS,
		    XA_ATOM, 32, PropModeReplace,
		    (const unsigned char *)malformedPropertyData, 1)
	    != Success)
	    || (XGetWMHints(&x11wasm_browserDisplay.display, window) != NULL)) {
	goto cleanup;
    }
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window, XA_WM_HINTS,
		    XA_WM_HINTS, 8, PropModeReplace,
		    (const unsigned char *)"bad", 3) != Success)
	    || (XGetWMHints(&x11wasm_browserDisplay.display, window) != NULL)) {
	goto cleanup;
    }
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window, XA_WM_HINTS,
		    XA_WM_HINTS, 32, PropModeReplace,
		    (const unsigned char *)malformedPropertyData, 1)
	    != Success)
	    || (XGetWMHints(&x11wasm_browserDisplay.display, window) != NULL)) {
	goto cleanup;
    }
    if (XSetWMHints(&x11wasm_browserDisplay.display, window, &wmHints) != Success) {
	goto cleanup;
    }
    if (XSetWMHints(&x11wasm_browserDisplay.display, window, NULL) != Success) {
	goto cleanup;
    }
    wmHintsReturn = XGetWMHints(&x11wasm_browserDisplay.display, window);
    if (wmHintsReturn != NULL) {
	goto cleanup;
    }
    if (XSetWMHints(&x11wasm_browserDisplay.display, window, &wmHints) != Success) {
	goto cleanup;
    }
    wmHintsReturn = XGetWMHints(&x11wasm_browserDisplay.display, window);
    if ((wmHintsReturn == NULL)
	    || (wmHintsReturn->flags != wmHints.flags)
	    || (wmHintsReturn->input != True)
	    || (wmHintsReturn->initial_state != NormalState)) {
	goto cleanup;
    }
    XFree(wmHintsReturn);
    wmHintsReturn = NULL;
    if (!XGetWMNormalHints(&x11wasm_browserDisplay.display, window,
	    &normalHintsReturn, &suppliedHints)
	    || (suppliedHints != allSizeHintsSupplied)
	    || (normalHintsReturn.flags != normalHints.flags)
	    || (normalHintsReturn.min_width != 12)
	    || (normalHintsReturn.min_height != 13)
	    || (normalHintsReturn.max_width != 240)
	    || (normalHintsReturn.max_height != 241)
	    || (normalHintsReturn.width_inc != 2)
	    || (normalHintsReturn.height_inc != 3)
	    || (normalHintsReturn.base_width != 10)
	    || (normalHintsReturn.base_height != 11)) {
	goto cleanup;
    }
    suppliedHints = -1;
    memset(&normalHintsReturn, 0xff, sizeof(normalHintsReturn));
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window, XA_WM_NORMAL_HINTS,
		    XA_ATOM, 32, PropModeReplace,
		    (const unsigned char *)malformedPropertyData, 1)
	    != Success)
	    || XGetWMNormalHints(&x11wasm_browserDisplay.display, window,
		    &normalHintsReturn, &suppliedHints)
	    || (suppliedHints != 0) || (normalHintsReturn.flags != 0)) {
	goto cleanup;
    }
    suppliedHints = -1;
    memset(&normalHintsReturn, 0xff, sizeof(normalHintsReturn));
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window, XA_WM_NORMAL_HINTS,
		    XA_WM_SIZE_HINTS, 8, PropModeReplace,
		    (const unsigned char *)"bad", 3) != Success)
	    || XGetWMNormalHints(&x11wasm_browserDisplay.display, window,
		    &normalHintsReturn, &suppliedHints)
	    || (suppliedHints != 0) || (normalHintsReturn.flags != 0)) {
	goto cleanup;
    }
    suppliedHints = -1;
    memset(&normalHintsReturn, 0xff, sizeof(normalHintsReturn));
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window, XA_WM_NORMAL_HINTS,
		    XA_WM_SIZE_HINTS, 32, PropModeReplace,
		    (const unsigned char *)malformedPropertyData, 1)
	    != Success)
	    || XGetWMNormalHints(&x11wasm_browserDisplay.display, window,
		    &normalHintsReturn, &suppliedHints)
	    || (suppliedHints != 0) || (normalHintsReturn.flags != 0)) {
	goto cleanup;
    }
    XSetWMNormalHints(&x11wasm_browserDisplay.display, window, &normalHints);
    memset(oldSizeHints, 0, sizeof(oldSizeHints));
    oldSizeHintsFlags = USPosition | USSize | PMinSize | PMaxSize
	    | PResizeInc | PAspect | PBaseSize | PWinGravity | (1L << 30);
    oldSizeHints[0] = (unsigned int)oldSizeHintsFlags;
    oldSizeHints[5] = 21;
    oldSizeHints[6] = 22;
    oldSizeHints[7] = 421;
    oldSizeHints[8] = 422;
    oldSizeHints[9] = 4;
    oldSizeHints[10] = 5;
    oldSizeHints[11] = 3;
    oldSizeHints[12] = 2;
    oldSizeHints[13] = 16;
    oldSizeHints[14] = 9;
    suppliedHints = -1;
    memset(&normalHintsReturn, 0xff, sizeof(normalHintsReturn));
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window, XA_WM_NORMAL_HINTS,
	    XA_WM_SIZE_HINTS, 32, PropModeReplace,
	    (const unsigned char *)oldSizeHints, 15) != Success)
	    || !XGetWMSizeHints(&x11wasm_browserDisplay.display, window,
		    &normalHintsReturn, &suppliedHints, XA_WM_NORMAL_HINTS)
	    || (suppliedHints != oldSizeHintsSupplied)
	    || (normalHintsReturn.flags != (oldSizeHintsFlags
		    & oldSizeHintsSupplied))
	    || (normalHintsReturn.min_width != 21)
	    || (normalHintsReturn.min_height != 22)
	    || (normalHintsReturn.max_width != 421)
	    || (normalHintsReturn.max_height != 422)
	    || (normalHintsReturn.width_inc != 4)
	    || (normalHintsReturn.height_inc != 5)
	    || (normalHintsReturn.min_aspect.x != 3)
	    || (normalHintsReturn.min_aspect.y != 2)
	    || (normalHintsReturn.max_aspect.x != 16)
	    || (normalHintsReturn.max_aspect.y != 9)
	    || (normalHintsReturn.base_width != 0)
	    || (normalHintsReturn.base_height != 0)
	    || (normalHintsReturn.win_gravity != 0)) {
	goto cleanup;
    }
    XSetWMSizeHints(&x11wasm_browserDisplay.display, window, NULL,
	    XA_WM_NORMAL_HINTS);
    suppliedHints = -1;
    memset(&normalHintsReturn, 0, sizeof(normalHintsReturn));
    if (XGetWMNormalHints(&x11wasm_browserDisplay.display, window,
	    &normalHintsReturn, &suppliedHints) || (suppliedHints != 0)) {
	goto cleanup;
    }
    XSetWMNormalHints(&x11wasm_browserDisplay.display, window, &normalHints);
    memset(&normalHintsReturn, 0, sizeof(normalHintsReturn));
    suppliedHints = 0;
    if (!XGetWMNormalHints(&x11wasm_browserDisplay.display, window,
	    &normalHintsReturn, &suppliedHints)
	    || (suppliedHints != allSizeHintsSupplied)
	    || (normalHintsReturn.flags != normalHints.flags)
	    || (normalHintsReturn.min_width != 12)
	    || (normalHintsReturn.min_height != 13)
	    || (normalHintsReturn.max_width != 240)
	    || (normalHintsReturn.max_height != 241)
	    || (normalHintsReturn.width_inc != 2)
	    || (normalHintsReturn.height_inc != 3)
	    || (normalHintsReturn.base_width != 10)
	    || (normalHintsReturn.base_height != 11)) {
	goto cleanup;
    }
    XSetWMClientMachine(&x11wasm_browserDisplay.display, window, &machineProp);
    if (!XGetWMClientMachine(&x11wasm_browserDisplay.display, window, &readProp)
	    || !BrowserTestTextPropertyEquals(&readProp, "browser-host")) {
	goto cleanup;
    }
    XFree(readProp.value);
    memset(&readProp, 0, sizeof(readProp));
    customTextAtom = XInternAtom(&x11wasm_browserDisplay.display,
	    "X11_WASM_TEST_TEXT_PROPERTY", False);
    XSetTextProperty(&x11wasm_browserDisplay.display, window, &customProp,
	    customTextAtom);
    if (!XGetTextProperty(&x11wasm_browserDisplay.display, window, &readProp,
	    customTextAtom)
	    || !BrowserTestTextPropertyEquals(&readProp, "custom text")) {
	goto cleanup;
    }
    XFree(readProp.value);
    memset(&readProp, 0, sizeof(readProp));

    normalHints.min_width = 31;
    normalHints.min_height = 32;
    (void)XSetNormalHints(&x11wasm_browserDisplay.display, window, &normalHints);
    memset(&normalHintsReturn, 0, sizeof(normalHintsReturn));
    if (!XGetNormalHints(&x11wasm_browserDisplay.display, window, &normalHintsReturn)
	    || (normalHintsReturn.min_width != 31)
	    || (normalHintsReturn.min_height != 32)) {
	goto cleanup;
    }
    customHintsAtom = XInternAtom(&x11wasm_browserDisplay.display,
	    "X11_WASM_TEST_SIZE_HINTS", False);
    customHints.flags = PPosition | PSize;
    customHints.x = 5;
    customHints.y = 6;
    customHints.width = 70;
    customHints.height = 80;
    (void)XSetSizeHints(&x11wasm_browserDisplay.display, window, &customHints,
	    customHintsAtom);
    if (!XGetSizeHints(&x11wasm_browserDisplay.display, window, &customHintsReturn,
	    customHintsAtom)
	    || (customHintsReturn.flags != customHints.flags)
	    || (customHintsReturn.x != 5)
	    || (customHintsReturn.y != 6)
	    || (customHintsReturn.width != 70)
	    || (customHintsReturn.height != 80)) {
	goto cleanup;
    }
    memset(&customHintsReturn, 0, sizeof(customHintsReturn));
    if (XGetZoomHints(&x11wasm_browserDisplay.display, window, &customHintsReturn)) {
	goto cleanup;
    }
    memset(&customHints, 0, sizeof(customHints));
    customHints.flags = PMinSize | PMaxSize | PResizeInc;
    customHints.min_width = 41;
    customHints.min_height = 42;
    customHints.max_width = 410;
    customHints.max_height = 420;
    customHints.width_inc = 4;
    customHints.height_inc = 5;
    (void)XSetZoomHints(&x11wasm_browserDisplay.display, window, &customHints);
    memset(&customHintsReturn, 0, sizeof(customHintsReturn));
    if (!XGetZoomHints(&x11wasm_browserDisplay.display, window, &customHintsReturn)
	    || (customHintsReturn.flags != customHints.flags)
	    || (customHintsReturn.min_width != 41)
	    || (customHintsReturn.min_height != 42)
	    || (customHintsReturn.max_width != 410)
	    || (customHintsReturn.max_height != 420)
	    || (customHintsReturn.width_inc != 4)
	    || (customHintsReturn.height_inc != 5)) {
	goto cleanup;
    }
    iconSizes[0].min_width = 8;
    iconSizes[0].min_height = 8;
    iconSizes[0].max_width = 16;
    iconSizes[0].max_height = 16;
    iconSizes[0].width_inc = 1;
    iconSizes[0].height_inc = 1;
    iconSizes[1].min_width = 32;
    iconSizes[1].min_height = 32;
    iconSizes[1].max_width = 64;
    iconSizes[1].max_height = 64;
    iconSizes[1].width_inc = 2;
    iconSizes[1].height_inc = 2;
    if ((XSetIconSizes(&x11wasm_browserDisplay.display, window, iconSizes, 2)
	    != Success)
	    || !XGetIconSizes(&x11wasm_browserDisplay.display, window,
		    &iconSizesReturn, &iconSizeCount)
	    || (iconSizeCount != 2)
	    || (iconSizesReturn[0].min_width != 8)
	    || (iconSizesReturn[1].max_height != 64)
	    || (iconSizesReturn[1].width_inc != 2)) {
	goto cleanup;
    }
    XFree(iconSizesReturn);
    iconSizesReturn = NULL;
    result = 50;
    standardColormapAtom = XInternAtom(&x11wasm_browserDisplay.display,
	    "X11_WASM_TEST_RGB_COLORMAP", False);
    if (XGetRGBColormaps(&x11wasm_browserDisplay.display, window,
	    &standardColormapsReturn, &standardColormapCount,
	    standardColormapAtom)
	    || (standardColormapCount != -1)
	    || (standardColormapsReturn != NULL)) {
	goto cleanup;
    }
    standardColormaps[0].colormap = firstColormap;
    standardColormaps[0].red_max = 255;
    standardColormaps[0].red_mult = 1;
    standardColormaps[0].green_max = 127;
    standardColormaps[0].green_mult = 2;
    standardColormaps[0].blue_max = 63;
    standardColormaps[0].blue_mult = 4;
    standardColormaps[0].base_pixel = 5;
    standardColormaps[0].visualid =
	    XVisualIDFromVisual(DefaultVisual(&x11wasm_browserDisplay.display, screen));
    standardColormaps[0].killid = ReleaseByFreeingColormap;
    standardColormaps[1].colormap = secondColormap;
    standardColormaps[1].red_max = 31;
    standardColormaps[1].red_mult = 8;
    standardColormaps[1].green_max = 15;
    standardColormaps[1].green_mult = 16;
    standardColormaps[1].blue_max = 7;
    standardColormaps[1].blue_mult = 32;
    standardColormaps[1].base_pixel = 9;
    standardColormaps[1].visualid = standardColormaps[0].visualid;
    standardColormaps[1].killid = None;
    XSetRGBColormaps(&x11wasm_browserDisplay.display, window, standardColormaps, 2,
	    standardColormapAtom);
    if (!XGetRGBColormaps(&x11wasm_browserDisplay.display, window,
	    &standardColormapsReturn, &standardColormapCount,
	    standardColormapAtom)
	    || (standardColormapCount != 2)
	    || (standardColormapsReturn == NULL)
	    || (standardColormapsReturn[0].colormap != firstColormap)
	    || (standardColormapsReturn[0].red_max != 255)
	    || (standardColormapsReturn[0].green_mult != 2)
	    || (standardColormapsReturn[0].blue_mult != 4)
	    || (standardColormapsReturn[0].base_pixel != 5)
	    || (standardColormapsReturn[0].visualid
		    != standardColormaps[0].visualid)
	    || (standardColormapsReturn[0].killid
		    != ReleaseByFreeingColormap)
	    || (standardColormapsReturn[1].colormap != secondColormap)
	    || (standardColormapsReturn[1].red_mult != 8)
	    || (standardColormapsReturn[1].green_max != 15)
	    || (standardColormapsReturn[1].blue_max != 7)
	    || (standardColormapsReturn[1].base_pixel != 9)) {
	goto cleanup;
    }
    XFree(standardColormapsReturn);
    standardColormapsReturn = NULL;
    standardColormapCount = -1;
    memset(&standardColormapReturn, 0, sizeof(standardColormapReturn));
    if (!XGetStandardColormap(&x11wasm_browserDisplay.display, window,
	    &standardColormapReturn, standardColormapAtom)
	    || (standardColormapReturn.colormap != firstColormap)
	    || (standardColormapReturn.green_max != 127)
	    || (standardColormapReturn.blue_max != 63)
	    || (standardColormapReturn.killid != ReleaseByFreeingColormap)) {
	goto cleanup;
    }
    XSetStandardColormap(&x11wasm_browserDisplay.display, window,
	    &standardColormaps[1], XA_RGB_DEFAULT_MAP);
    memset(&standardColormapReturn, 0, sizeof(standardColormapReturn));
    if (!XGetStandardColormap(&x11wasm_browserDisplay.display, window,
	    &standardColormapReturn, XA_RGB_DEFAULT_MAP)
	    || (standardColormapReturn.colormap != secondColormap)
	    || (standardColormapReturn.red_max != 31)
	    || (standardColormapReturn.green_mult != 16)
	    || (standardColormapReturn.blue_mult != 32)
	    || (standardColormapReturn.killid != None)) {
	goto cleanup;
    }
    XSetRGBColormaps(&x11wasm_browserDisplay.display, window, NULL, 0,
	    standardColormapAtom);
    standardColormapCount = -1;
    if (XGetRGBColormaps(&x11wasm_browserDisplay.display, window,
	    &standardColormapsReturn, &standardColormapCount,
	    standardColormapAtom)
	    || (standardColormapCount != -1)
	    || (standardColormapsReturn != NULL)
	    || XGetStandardColormap(&x11wasm_browserDisplay.display, window,
		    &standardColormapReturn, standardColormapAtom)) {
	goto cleanup;
    }
    colormapWindowList[0] = window;
    colormapWindowList[1] = x11wasm_browserDisplay.rootWindow;
    if ((XSetWMColormapWindows(&x11wasm_browserDisplay.display, window,
	    colormapWindowList, 2) != True)
	    || !XGetWMColormapWindows(&x11wasm_browserDisplay.display, window,
		    &colormapWindowsReturn, &colormapWindowCount)
	    || (colormapWindowCount != 2)
	    || (colormapWindowsReturn == NULL)
	    || (colormapWindowsReturn[0] != colormapWindowList[0])
	    || (colormapWindowsReturn[1] != colormapWindowList[1])) {
	goto cleanup;
    }
    XFree(colormapWindowsReturn);
    colormapWindowsReturn = NULL;
    colormapWindowCount = -1;
    if ((XSetWMColormapWindows(&x11wasm_browserDisplay.display, window, NULL, 0)
	    != True)
	    || !XGetWMColormapWindows(&x11wasm_browserDisplay.display, window,
		    &colormapWindowsReturn, &colormapWindowCount)
	    || (colormapWindowCount != 0)
	    || (colormapWindowsReturn != NULL)) {
	goto cleanup;
    }
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window,
		    BrowserWmColormapWindowsAtom(), XA_ATOM, 32,
		    PropModeReplace, (const unsigned char *)colormapWindowList, 1)
	    != Success)) {
	goto cleanup;
    }
    colormapWindowCount = -1;
    if (XGetWMColormapWindows(&x11wasm_browserDisplay.display, window,
	    &colormapWindowsReturn, &colormapWindowCount)
	    || (colormapWindowCount != -1) || (colormapWindowsReturn != NULL)) {
	goto cleanup;
    }
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window,
		    BrowserWmColormapWindowsAtom(), XA_WINDOW, 8,
		    PropModeReplace, (const unsigned char *)"bad", 3)
	    != Success)) {
	goto cleanup;
    }
    colormapWindowCount = -1;
    if (XGetWMColormapWindows(&x11wasm_browserDisplay.display, window,
	    &colormapWindowsReturn, &colormapWindowCount)
	    || (colormapWindowCount != -1) || (colormapWindowsReturn != NULL)) {
	goto cleanup;
    }

    protocolAtoms[0] = XInternAtom(&x11wasm_browserDisplay.display,
	    "X11_WASM_TEST_PROTOCOL_ONE", False);
    protocolAtoms[1] = XInternAtom(&x11wasm_browserDisplay.display,
	    "X11_WASM_TEST_PROTOCOL_TWO", False);
    if ((XSetWMProtocols(&x11wasm_browserDisplay.display, window, protocolAtoms, 2)
	    != True)
	    || !XGetWMProtocols(&x11wasm_browserDisplay.display, window,
		    &protocolAtomsReturn, &protocolAtomCount)
	    || (protocolAtomCount != 2)
	    || (protocolAtomsReturn == NULL)
	    || (protocolAtomsReturn[0] != protocolAtoms[0])
	    || (protocolAtomsReturn[1] != protocolAtoms[1])) {
	goto cleanup;
    }
    XFree(protocolAtomsReturn);
    protocolAtomsReturn = NULL;
    protocolAtomCount = -1;
    if ((XSetWMProtocols(&x11wasm_browserDisplay.display, window, NULL, 0)
	    != True)
	    || !XGetWMProtocols(&x11wasm_browserDisplay.display, window,
		    &protocolAtomsReturn, &protocolAtomCount)
	    || (protocolAtomCount != 0)
	    || (protocolAtomsReturn != NULL)) {
	goto cleanup;
    }
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window,
		    BrowserWmProtocolsAtom(), XA_STRING, 8, PropModeReplace,
		    (const unsigned char *)"bad", 3) != Success)) {
	goto cleanup;
    }
    protocolAtomCount = -1;
    if (XGetWMProtocols(&x11wasm_browserDisplay.display, window,
	    &protocolAtomsReturn, &protocolAtomCount)
	    || (protocolAtomCount != -1) || (protocolAtomsReturn != NULL)) {
	goto cleanup;
    }
    if ((XChangeProperty(&x11wasm_browserDisplay.display, window,
		    BrowserWmProtocolsAtom(), XA_ATOM, 8, PropModeReplace,
		    (const unsigned char *)"bad", 3) != Success)) {
	goto cleanup;
    }
    protocolAtomCount = -1;
    if (XGetWMProtocols(&x11wasm_browserDisplay.display, window,
	    &protocolAtomsReturn, &protocolAtomCount)
	    || (protocolAtomCount != -1) || (protocolAtomsReturn != NULL)) {
	goto cleanup;
    }

    if ((XSetTransientForHint(&x11wasm_browserDisplay.display, window,
	    x11wasm_browserDisplay.rootWindow) != Success)
	    || !XGetTransientForHint(&x11wasm_browserDisplay.display, window,
		    &transientForReturn)
	    || (transientForReturn != x11wasm_browserDisplay.rootWindow)) {
	goto cleanup;
    }
    if ((XGetWindowProperty(&x11wasm_browserDisplay.display, window,
		    XA_WM_TRANSIENT_FOR, 0, 1, False, XA_WINDOW,
		    &transientForActualType, &transientForActualFormat,
		    &transientForItemCount, &transientForBytesAfter,
		    &transientForData) != Success)
	    || (transientForActualType != XA_WINDOW)
	    || (transientForActualFormat != 32)
	    || (transientForItemCount != 1)
	    || (transientForBytesAfter != 0)
	    || (transientForData == NULL)
	    || ((Window)BrowserPropertyAtomAt(transientForData, 0)
		    != x11wasm_browserDisplay.rootWindow)) {
	goto cleanup;
    }
    XFree(transientForData);
    transientForData = NULL;
    (void)XDeleteProperty(&x11wasm_browserDisplay.display, window,
	    XA_WM_TRANSIENT_FOR);
    transientForReturn = None;
    if (XGetTransientForHint(&x11wasm_browserDisplay.display, window,
	    &transientForReturn) || (transientForReturn != None)) {
	goto cleanup;
    }

    (void)XSetStandardProperties(&x11wasm_browserDisplay.display, window,
	    "Standard Title", "Standard Icon", pixmap, commandArgv, 2,
	    &normalHints);
    if (!XGetWMName(&x11wasm_browserDisplay.display, window, &readProp)
	    || !BrowserTestTextPropertyEquals(&readProp, "Standard Title")) {
	goto cleanup;
    }
    XFree(readProp.value);
    memset(&readProp, 0, sizeof(readProp));
    if (!XGetWMIconName(&x11wasm_browserDisplay.display, window, &readProp)
	    || !BrowserTestTextPropertyEquals(&readProp, "Standard Icon")) {
	goto cleanup;
    }
    XFree(readProp.value);
    memset(&readProp, 0, sizeof(readProp));
    wmHintsReturn = XGetWMHints(&x11wasm_browserDisplay.display, window);
    if ((wmHintsReturn == NULL)
	    || ((wmHintsReturn->flags & IconPixmapHint) == 0)
	    || (wmHintsReturn->icon_pixmap != pixmap)) {
	goto cleanup;
    }
    XFree(wmHintsReturn);
    wmHintsReturn = NULL;

    XmbSetWMProperties(&x11wasm_browserDisplay.display, window, "MB Title",
	    "MB Icon", commandArgv, 2, &normalHints, &wmHints, &classHint);
    if (!XGetWMName(&x11wasm_browserDisplay.display, window, &readProp)
	    || !BrowserTestTextPropertyEquals(&readProp, "MB Title")) {
	goto cleanup;
    }
    XFree(readProp.value);
    memset(&readProp, 0, sizeof(readProp));
    Xutf8SetWMProperties(&x11wasm_browserDisplay.display, window, "UTF8 Title",
	    "UTF8 Icon", commandArgv, 2, &normalHints, &wmHints, &classHint);
    if (!XGetWMName(&x11wasm_browserDisplay.display, window, &readProp)
	    || (readProp.encoding != BrowserUtf8StringAtom())
	    || !BrowserTestTextPropertyEquals(&readProp, "UTF8 Title")) {
	goto cleanup;
    }
    XFree(readProp.value);
    memset(&readProp, 0, sizeof(readProp));

    propertyAtoms = XListProperties(&x11wasm_browserDisplay.display, window,
	    &propertyAtomCount);
    if ((propertyAtoms == NULL) || (propertyAtomCount < 4)
	    || !BrowserTestAtomListContains(propertyAtoms, propertyAtomCount,
		    XA_WM_NAME)
	    || !BrowserTestAtomListContains(propertyAtoms, propertyAtomCount,
		    XA_WM_ICON_NAME)
	    || !BrowserTestAtomListContains(propertyAtoms, propertyAtomCount,
		    XA_WM_NORMAL_HINTS)
	    || !BrowserTestAtomListContains(propertyAtoms, propertyAtomCount,
		    customTextAtom)) {
	goto cleanup;
    }
    XFree(propertyAtoms);
    propertyAtoms = NULL;

    rotatePropertyAtoms[0] = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_TEST_ROTATE_A", False);
    rotatePropertyAtoms[1] = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_TEST_ROTATE_B", False);
    rotatePropertyAtoms[2] = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_TEST_ROTATE_C", False);
    if ((rotatePropertyAtoms[0] == None) || (rotatePropertyAtoms[1] == None)
	    || (rotatePropertyAtoms[2] == None)
	    || (XChangeProperty(&x11wasm_browserDisplay.display, window,
		    rotatePropertyAtoms[0], XA_STRING, 8, PropModeReplace,
		    (const unsigned char *)"a", 1) != Success)
	    || (XChangeProperty(&x11wasm_browserDisplay.display, window,
		    rotatePropertyAtoms[1], XA_STRING, 8, PropModeReplace,
		    (const unsigned char *)"b", 1) != Success)
	    || (XChangeProperty(&x11wasm_browserDisplay.display, window,
		    rotatePropertyAtoms[2], XA_STRING, 8, PropModeReplace,
		    (const unsigned char *)"c", 1) != Success)
	    || (XRotateWindowProperties(&x11wasm_browserDisplay.display, window,
		    rotatePropertyAtoms, 3, 1) != Success)
	    || (XGetWindowProperty(&x11wasm_browserDisplay.display, window,
		    rotatePropertyAtoms[0], 0, 1, False, XA_STRING,
		    &rotateActualType, &rotateActualFormat, &rotateNitems,
		    &rotateBytesAfter, &rotatePropertyData) != Success)
	    || (rotateActualType != XA_STRING) || (rotateActualFormat != 8)
	    || (rotateNitems != 1) || (rotateBytesAfter != 0)
	    || (rotatePropertyData == NULL) || (rotatePropertyData[0] != 'c')) {
	goto cleanup;
    }
    XFree(rotatePropertyData);
    rotatePropertyData = NULL;
    if ((XGetWindowProperty(&x11wasm_browserDisplay.display, window,
		    rotatePropertyAtoms[1], 0, 1, False, XA_STRING,
		    &rotateActualType, &rotateActualFormat, &rotateNitems,
		    &rotateBytesAfter, &rotatePropertyData) != Success)
	    || (rotateActualType != XA_STRING) || (rotateActualFormat != 8)
	    || (rotateNitems != 1) || (rotateBytesAfter != 0)
	    || (rotatePropertyData == NULL) || (rotatePropertyData[0] != 'a')) {
	goto cleanup;
    }
    XFree(rotatePropertyData);
    rotatePropertyData = NULL;

    if (XStoreBytes(&x11wasm_browserDisplay.display, "alpha", 5) != Success) {
	goto cleanup;
    }
    fetchedCutBuffer = XFetchBytes(&x11wasm_browserDisplay.display,
	    &cutBufferLength);
    if ((fetchedCutBuffer == NULL) || (cutBufferLength != 5)
	    || (memcmp(fetchedCutBuffer, "alpha", 5) != 0)) {
	goto cleanup;
    }
    XFree(fetchedCutBuffer);
    fetchedCutBuffer = NULL;
    for (cutBufferIndex = 0; cutBufferIndex < 8; cutBufferIndex++) {
	if (XStoreBuffer(&x11wasm_browserDisplay.display,
		cutBufferValues + cutBufferIndex, 1, cutBufferIndex)
		!= Success) {
	    goto cleanup;
	}
    }
    if (XRotateBuffers(&x11wasm_browserDisplay.display, 2) != Success) {
	goto cleanup;
    }
    fetchedCutBuffer = XFetchBuffer(&x11wasm_browserDisplay.display,
	    &cutBufferLength, 0);
    if ((fetchedCutBuffer == NULL) || (cutBufferLength != 1)
	    || (fetchedCutBuffer[0] != '6')) {
	goto cleanup;
    }
    XFree(fetchedCutBuffer);
    fetchedCutBuffer = NULL;
    fetchedCutBuffer = XFetchBuffer(&x11wasm_browserDisplay.display,
	    &cutBufferLength, 2);
    if ((fetchedCutBuffer == NULL) || (cutBufferLength != 1)
	    || (fetchedCutBuffer[0] != '0')) {
	goto cleanup;
    }
    XFree(fetchedCutBuffer);
    fetchedCutBuffer = NULL;

    stateWindowPtr = X11WasmFindResource(window);
    netWmStateAtom = BrowserNetWmStateAtom();
    maxVertAtom = XInternAtom(&x11wasm_browserDisplay.display,
	    "_NET_WM_STATE_MAXIMIZED_VERT", False);
    maxHorzAtom = XInternAtom(&x11wasm_browserDisplay.display,
	    "_NET_WM_STATE_MAXIMIZED_HORZ", False);
    netWmStateEvent.xclient.type = ClientMessage;
    netWmStateEvent.xclient.display = &x11wasm_browserDisplay.display;
    netWmStateEvent.xclient.window = window;
    netWmStateEvent.xclient.message_type = netWmStateAtom;
    netWmStateEvent.xclient.format = 32;
    netWmStateEvent.xclient.data.l[0] = 1;
    netWmStateEvent.xclient.data.l[1] = (long)maxVertAtom;
    netWmStateEvent.xclient.data.l[2] = (long)maxHorzAtom;
    netWmStateAddResult = XSendEvent(&x11wasm_browserDisplay.display, window, False,
	    NoEventMask, &netWmStateEvent);
    netWmStateProperty = BrowserFindProperty(stateWindowPtr, netWmStateAtom);
    if ((stateWindowPtr == NULL) || (netWmStateAddResult != True)
	    || !BrowserWindowHasStateAtom(netWmStateProperty, maxVertAtom)
	    || !BrowserWindowHasStateAtom(netWmStateProperty, maxHorzAtom)) {
	goto cleanup;
    }
    netWmStateEvent.xclient.data.l[0] = 0;
    netWmStateRemoveResult = XSendEvent(&x11wasm_browserDisplay.display, window,
	    False, NoEventMask, &netWmStateEvent);
    netWmStateProperty = BrowserFindProperty(stateWindowPtr, netWmStateAtom);
    if ((netWmStateRemoveResult != True)
	    || BrowserWindowHasStateAtom(netWmStateProperty, maxVertAtom)
	    || BrowserWindowHasStateAtom(netWmStateProperty, maxHorzAtom)) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    if (!XFetchName(&x11wasm_browserDisplay.display, window, &fetchedName)
	    || (fetchedName == NULL)
	    || (strcmp(fetchedName, "UTF8 Title") != 0)) {
	goto cleanup;
    }
    XFree(fetchedName);
    fetchedName = NULL;
    if (!XGetIconName(&x11wasm_browserDisplay.display, window, &fetchedIconName)
	    || (fetchedIconName == NULL)
	    || (strcmp(fetchedIconName, "UTF8 Icon") != 0)) {
	goto cleanup;
    }
    XFree(fetchedIconName);
    fetchedIconName = NULL;
    XSetWMName(&x11wasm_browserDisplay.display, window, NULL);
    XSetWMIconName(&x11wasm_browserDisplay.display, window, NULL);
    if (XGetWMName(&x11wasm_browserDisplay.display, window, &readProp)
	    || (readProp.value != NULL)
	    || XGetWMIconName(&x11wasm_browserDisplay.display, window, &readProp)
	    || (readProp.value != NULL)
	    || XFetchName(&x11wasm_browserDisplay.display, window, &fetchedName)
	    || (fetchedName != NULL)
	    || XGetIconName(&x11wasm_browserDisplay.display, window, &fetchedIconName)
	    || (fetchedIconName != NULL)) {
	goto cleanup;
    }

    fontAtomName = XGetAtomName(&x11wasm_browserDisplay.display, XA_FONT_NAME);
    if ((XInternAtom(&x11wasm_browserDisplay.display, "FONT_NAME", True)
	    != XA_FONT_NAME) || (fontAtomName == NULL)
	    || (strcmp(fontAtomName, "FONT_NAME") != 0)) {
	goto cleanup;
    }
    XFree(fontAtomName);
    fontAtomName = NULL;
    batchAtomNames[0] = "FONT_NAME";
    batchAtomNames[1] = "_X11_WASM_BATCH_ATOM";
    batchAtomNames[2] = "_X11_WASM_BATCH_ATOM_DOES_NOT_EXIST";
    if ((XInternAtoms(&x11wasm_browserDisplay.display, batchAtomNames, 2, False,
		    batchAtoms) != True)
	    || (batchAtoms[0] != XA_FONT_NAME)
	    || (batchAtoms[1] == None)
	    || (XInternAtom(&x11wasm_browserDisplay.display, batchAtomNames[1], True)
		    != batchAtoms[1])
	    || (XInternAtoms(&x11wasm_browserDisplay.display, &batchAtomNames[2], 1,
		    True, &missingBatchAtom) != False)
	    || (missingBatchAtom != None)
	    || (XGetAtomNames(&x11wasm_browserDisplay.display, batchAtoms, 2,
		    batchAtomNameReturns) != True)
	    || (batchAtomNameReturns[0] == NULL)
	    || (strcmp(batchAtomNameReturns[0], "FONT_NAME") != 0)
	    || (batchAtomNameReturns[1] == NULL)
	    || (strcmp(batchAtomNameReturns[1], batchAtomNames[1]) != 0)) {
	goto cleanup;
    }
    for (atomNameIndex = 0; atomNameIndex < 2; atomNameIndex++) {
	XFree(batchAtomNameReturns[atomNameIndex]);
	batchAtomNameReturns[atomNameIndex] = NULL;
    }
    pixelSizeAtom = XInternAtom(&x11wasm_browserDisplay.display, "PIXEL_SIZE", False);
    queryFontStruct = XLoadQueryFont(&x11wasm_browserDisplay.display,
	    "-browser-Helvetica-medium-r-normal--18-180-96-96-p-90-iso8859-1");
    if ((queryFontStruct == NULL)
	    || !XGetFontProperty(queryFontStruct, pixelSizeAtom,
		    &fontPropertyValue)
	    || (fontPropertyValue != 18UL)
	    || !XGetFontProperty(queryFontStruct, XA_POINT_SIZE,
		    &fontPropertyValue)
	    || (fontPropertyValue != 180UL)
	    || !XGetFontProperty(queryFontStruct, XA_RESOLUTION,
		    &fontPropertyValue)
	    || (fontPropertyValue != 96UL)
	    || !XGetFontProperty(queryFontStruct, XA_UNDERLINE_POSITION,
		    &fontPropertyValue)
	    || (fontPropertyValue != 2UL)
	    || !XGetFontProperty(queryFontStruct, XA_UNDERLINE_THICKNESS,
		    &fontPropertyValue)
	    || (fontPropertyValue != 3UL)
	    || !XGetFontProperty(queryFontStruct, XA_CAP_HEIGHT,
		    &fontPropertyValue)
	    || (fontPropertyValue != 14UL)
	    || XGetFontProperty(queryFontStruct,
		    XInternAtom(&x11wasm_browserDisplay.display,
			    "X11_WASM_UNKNOWN_FONT_PROPERTY", False),
		    &fontPropertyValue)) {
	goto cleanup;
    }
    if (!XGetFontProperty(queryFontStruct, XA_FAMILY_NAME,
	    &fontPropertyValue)) {
	goto cleanup;
    }
    fontAtomName = XGetAtomName(&x11wasm_browserDisplay.display,
	    (Atom)fontPropertyValue);
    if ((fontAtomName == NULL) || (strcmp(fontAtomName, "Helvetica") != 0)) {
	goto cleanup;
    }
    XFree(fontAtomName);
    fontAtomName = NULL;
    latin1TextWidth = XTextWidth(queryFontStruct, latin1Text, 4);
    latin1TextWidth16 = XTextWidth16(queryFontStruct, latin1Text16, 4);
    memset(&latin1TextExtents, 0, sizeof(latin1TextExtents));
    memset(&latin1TextExtents16, 0, sizeof(latin1TextExtents16));
    memset(&fontStructTextExtents, 0, sizeof(fontStructTextExtents));
    textDirection = 0;
    textAscent = 0;
    textDescent = 0;
    if ((latin1TextWidth <= 0)
	    || (latin1TextWidth != latin1TextWidth16)
	    || (XQueryTextExtents(&x11wasm_browserDisplay.display,
		    queryFontStruct->fid, latin1Text, 4, &textDirection,
		    &textAscent, &textDescent, &latin1TextExtents) != True)
	    || (textDirection != FontLeftToRight)
	    || (latin1TextExtents.width != latin1TextWidth)
	    || (latin1TextExtents.rbearing != latin1TextWidth)
	    || (latin1TextExtents.ascent != textAscent)
	    || (latin1TextExtents.descent != textDescent)) {
	goto cleanup;
    }
    if ((XTextExtents(queryFontStruct, latin1Text, 4, &textDirection,
		    &textAscent, &textDescent, &fontStructTextExtents)
		    != Success)
	    || (textDirection != FontLeftToRight)
	    || (fontStructTextExtents.width != latin1TextWidth)
	    || (fontStructTextExtents.rbearing != latin1TextWidth)
	    || (fontStructTextExtents.ascent != textAscent)
	    || (fontStructTextExtents.descent != textDescent)
	    || (XTextExtents16(queryFontStruct, latin1Text16, 4,
		    &textDirection, &textAscent, &textDescent,
		    &latin1TextExtents16) != Success)
	    || (textDirection != FontLeftToRight)
	    || (latin1TextExtents16.width != latin1TextWidth16)
	    || (latin1TextExtents16.rbearing != latin1TextWidth16)
	    || (latin1TextExtents16.ascent != textAscent)
	    || (latin1TextExtents16.descent != textDescent)
	    || (XQueryTextExtents16(&x11wasm_browserDisplay.display,
		    queryFontStruct->fid, latin1Text16, 4, &textDirection,
		    &textAscent, &textDescent, &latin1TextExtents16)
		    != True)
	    || (textDirection != FontLeftToRight)
	    || (latin1TextExtents16.width != latin1TextWidth16)
	    || (latin1TextExtents16.rbearing != latin1TextWidth16)
	    || (latin1TextExtents16.ascent != textAscent)
	    || (latin1TextExtents16.descent != textDescent)) {
	goto cleanup;
    }
    queryFontInfo = XQueryFont(&x11wasm_browserDisplay.display, queryFontStruct->fid);
    if ((queryFontInfo == NULL)
	    || (queryFontInfo->fid != queryFontStruct->fid)
	    || (queryFontInfo->ascent != queryFontStruct->ascent)
	    || (queryFontInfo->descent != queryFontStruct->descent)
	    || !XGetFontProperty(queryFontInfo, pixelSizeAtom,
		    &fontPropertyValue)
	    || (fontPropertyValue != 18UL)
	    || !XGetFontProperty(queryFontInfo, XA_POINT_SIZE,
		    &fontPropertyValue)
	    || (fontPropertyValue != 180UL)
	    || (XTextWidth(queryFontInfo, latin1Text, 4) != latin1TextWidth)) {
	goto cleanup;
    }
    /* Local XFontStruct metrics take precedence even if its fid is live. */
    XFontStruct clientMetrics = {
        .fid = queryFontStruct->fid, .min_char_or_byte2 = 'A', .max_char_or_byte2 = 'A',
        .min_bounds = { .width = -3, .lbearing = -5, .rbearing = 1 }
    };
    XCharStruct clientExtents;
    XTextExtents(&clientMetrics, "AA", 2, NULL, NULL, NULL, &clientExtents);
    if (clientExtents.width != -6 || clientExtents.lbearing != -8 || clientExtents.rbearing != 1)
        goto cleanup;
    XFreeFontInfo(NULL, queryFontInfo, 1);
    queryFontInfo = NULL;
    if (XQueryTextExtents(&x11wasm_browserDisplay.display, queryFontStruct->fid,
	    latin1Text, 4, &textDirection, &textAscent, &textDescent,
	    &textExtents) != True) {
	goto cleanup;
    }
    memset(longText, 'W', sizeof(longText));
    memset(&textExtents, 0, sizeof(textExtents));
    if ((XQueryTextExtents(&x11wasm_browserDisplay.display, queryFontStruct->fid,
		    longText, (int)sizeof(longText), &textDirection,
		    &textAscent, &textDescent, &textExtents) != True)
	    || (textExtents.width != SHRT_MAX)
	    || (textExtents.rbearing != SHRT_MAX)
	    || (textExtents.ascent != textAscent)
	    || (textExtents.descent != textDescent)) {
	goto cleanup;
    }
    XFreeFont(&x11wasm_browserDisplay.display, queryFontStruct);
    queryFontStruct = NULL;

    queryFont = XLoadFont(&x11wasm_browserDisplay.display, "Helvetica 18");
    if ((queryFont == None)
	    || (XQueryTextExtents(&x11wasm_browserDisplay.display, queryFont,
		    "extent", 6, &textDirection, &textAscent, &textDescent,
		    &textExtents) != True)
	    || (textDirection != FontLeftToRight)
	    || (textAscent <= 0) || (textDescent < 0)
	    || (textExtents.width <= 0)
	    || (textExtents.rbearing != textExtents.width)
	    || (textExtents.ascent != textAscent)
	    || (textExtents.descent != textDescent)) {
	goto cleanup;
    }
    queryGC = XCreateGC(&x11wasm_browserDisplay.display, (Drawable)pixmap, 0, NULL);
    if ((queryGC == NULL)
	    || (XGetGCValues(&x11wasm_browserDisplay.display, queryGC, GCLineWidth,
		    &stateGCValues) != True)
	    || (stateGCValues.line_width != 0)
	    || (XSetFont(&x11wasm_browserDisplay.display, queryGC, queryFont)
		    != Success)) {
	goto cleanup;
    }
    queryGContext = XGContextFromGC(queryGC);
    if (XDrawString(&x11wasm_browserDisplay.display, (Drawable)pixmap, queryGC, 0, 0,
	    latin1Text, 4) != Success) {
	goto cleanup;
    }
    if ((XDrawImageString(&x11wasm_browserDisplay.display, (Drawable)pixmap, queryGC,
		    0, textAscent, latin1Text, 4) != Success)
	    || (XDrawImageString16(&x11wasm_browserDisplay.display, (Drawable)pixmap,
		    queryGC, 0, textAscent * 2, latin1Text16, 4) != Success)) {
	goto cleanup;
    }
    textItemFont = XLoadFont(&x11wasm_browserDisplay.display, "Helvetica 12");
    if (textItemFont == None) {
	goto cleanup;
    }
    memset(textItems, 0, sizeof(textItems));
    textItems[0].chars = (char *)latin1Text;
    textItems[0].nchars = 2;
    textItems[0].delta = 0;
    textItems[0].font = None;
    textItems[1].chars = NULL;
    textItems[1].nchars = 0;
    textItems[1].delta = 3;
    textItems[1].font = textItemFont;
    textItems[2].chars = (char *)latin1Text + 2;
    textItems[2].nchars = 2;
    textItems[2].delta = 4;
    textItems[2].font = None;
    memset(textItems16, 0, sizeof(textItems16));
    textItems16[0].chars = latin1Text16;
    textItems16[0].nchars = 2;
    textItems16[0].delta = 0;
    textItems16[0].font = textItemFont;
    textItems16[1].chars = latin1Text16 + 2;
    textItems16[1].nchars = 2;
    textItems16[1].delta = 2;
    textItems16[1].font = None;
    if ((XDrawText(&x11wasm_browserDisplay.display, (Drawable)pixmap, queryGC,
		    0, textAscent * 3, textItems, 3) != Success)
	    || (queryGC->font != textItemFont)
	    || (XDrawText16(&x11wasm_browserDisplay.display, (Drawable)pixmap, queryGC,
		    0, textAscent * 4, textItems16, 2) != Success)
	    || (queryGC->font != textItemFont)) {
	goto cleanup;
    }
    XSetFont(&x11wasm_browserDisplay.display, queryGC, queryFont);
    (void)XUnloadFont(&x11wasm_browserDisplay.display, textItemFont);
    textItemFont = None;
    memset(&textExtents, 0, sizeof(textExtents));
    textDirection = 0;
    textAscent = 0;
    textDescent = 0;
    if ((XQueryTextExtents(&x11wasm_browserDisplay.display,
		    (XID)(uintptr_t)queryGC, "gc", 2, &textDirection,
		    &textAscent, &textDescent, &textExtents) != True)
	    || (textDirection != FontLeftToRight)
	    || (textAscent <= 0) || (textDescent < 0)
	    || (textExtents.width <= 0)
	    || (textExtents.ascent != textAscent)
	    || (textExtents.descent != textDescent)) {
	goto cleanup;
    }
    queryGCFontInfo = XQueryFont(&x11wasm_browserDisplay.display,
	    (XID)(uintptr_t)queryGC);
    if ((queryGCFontInfo == NULL)
	    || (queryGCFontInfo->fid != (Font)queryGContext)
	    || (queryGCFontInfo->ascent != textAscent)
	    || (queryGCFontInfo->descent != textDescent)
	    || (XTextWidth(queryGCFontInfo, "gc", 2) != textExtents.width)) {
	goto cleanup;
    }
    XFreeFontInfo(NULL, queryGCFontInfo, 1);
    queryGCFontInfo = NULL;
    if ((XQueryTextExtents(&x11wasm_browserDisplay.display, queryFont, "gc", 2,
		    &textDirection, &textAscent, &textDescent, &textExtents)
		    != True)
	    || (XDrawString(&x11wasm_browserDisplay.display, (Drawable)pixmap,
		    queryGC, 0, textAscent * 5, "gc", 2) != Success)) {
	goto cleanup;
    }
    if (XCopyArea(&x11wasm_browserDisplay.display, (Drawable)pixmap,
	    (Drawable)pixmap, queryGC, 0, 0, 1, 1, 0, 0) != Success) {
	goto cleanup;
    }
    XWindowEvent(&x11wasm_browserDisplay.display, (Window)pixmap, ExposureMask,
	    &exposureEvent);
    if ((exposureEvent.type != NoExpose)
	    || (exposureEvent.xnoexpose.drawable != (Drawable)pixmap)
	    || (exposureEvent.xnoexpose.major_code
		    != X11_WASM_XREQ_COPY_AREA)) {
	goto cleanup;
    }
    memset(&exposureEvent, 0, sizeof(exposureEvent));
    BrowserClearEventQueue();
    if (XCopyArea(&x11wasm_browserDisplay.display, (Drawable)copyExposurePixmap,
	    (Drawable)copyExposurePixmap, queryGC, -1, 1, 3, 2, 0, 0)
	    != Success) {
	goto cleanup;
    }
    XWindowEvent(&x11wasm_browserDisplay.display, (Window)copyExposurePixmap,
	    ExposureMask, &exposureEvent);
    if ((exposureEvent.type != GraphicsExpose)
	    || (exposureEvent.xgraphicsexpose.drawable
		    != (Drawable)copyExposurePixmap)
	    || (exposureEvent.xgraphicsexpose.x != 0)
	    || (exposureEvent.xgraphicsexpose.y != 0)
	    || (exposureEvent.xgraphicsexpose.width != 1)
	    || (exposureEvent.xgraphicsexpose.height != 2)
	    || (exposureEvent.xgraphicsexpose.count != 0)
	    || (exposureEvent.xgraphicsexpose.major_code
		    != X11_WASM_XREQ_COPY_AREA)
	    || (XEventsQueued(&x11wasm_browserDisplay.display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    memset(&exposureEvent, 0, sizeof(exposureEvent));
    BrowserClearEventQueue();
    if (XCopyPlane(&x11wasm_browserDisplay.display, (Drawable)pixmap,
	    (Drawable)pixmap, queryGC, 0, 0, 1, 1, 0, 0, 1) != Success) {
	goto cleanup;
    }
    XWindowEvent(&x11wasm_browserDisplay.display, (Window)pixmap, ExposureMask,
	    &exposureEvent);
    if ((exposureEvent.type != NoExpose)
	    || (exposureEvent.xnoexpose.drawable != (Drawable)pixmap)
	    || (exposureEvent.xnoexpose.major_code
		    != X11_WASM_XREQ_COPY_PLANE)) {
	goto cleanup;
    }
    memset(&exposureEvent, 0, sizeof(exposureEvent));
    BrowserClearEventQueue();
    if (XCopyPlane(&x11wasm_browserDisplay.display, (Drawable)copyExposurePixmap,
	    (Drawable)copyExposurePixmap, queryGC, 0, -1, 2, 3, 0, 0, 1)
	    != Success) {
	goto cleanup;
    }
    XWindowEvent(&x11wasm_browserDisplay.display, (Window)copyExposurePixmap,
	    ExposureMask, &exposureEvent);
    if ((exposureEvent.type != GraphicsExpose)
	    || (exposureEvent.xgraphicsexpose.drawable
		    != (Drawable)copyExposurePixmap)
	    || (exposureEvent.xgraphicsexpose.x != 0)
	    || (exposureEvent.xgraphicsexpose.y != 0)
	    || (exposureEvent.xgraphicsexpose.width != 2)
	    || (exposureEvent.xgraphicsexpose.height != 1)
	    || (exposureEvent.xgraphicsexpose.count != 0)
	    || (exposureEvent.xgraphicsexpose.major_code
		    != X11_WASM_XREQ_COPY_PLANE)
	    || (XEventsQueued(&x11wasm_browserDisplay.display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    (void)XFreeGC(&x11wasm_browserDisplay.display, queryGC);
    queryGC = NULL;
    (void)XMapRaised(&x11wasm_browserDisplay.display, window);
    testCursor = XCreateGlyphCursor(&x11wasm_browserDisplay.display, queryFont, None,
	    XC_watch, XC_watch, NULL, NULL);
    if ((testCursor == None)
	    || (XDefineCursor(&x11wasm_browserDisplay.display, window, testCursor)
		    != Success)
	    || (XUndefineCursor(&x11wasm_browserDisplay.display, window) != Success)
	    || (X11WasmFindResource(window)->atts.cursor != None)) {
	goto cleanup;
    }
    (void)XFreeCursor(&x11wasm_browserDisplay.display, testCursor);
    testCursor = None;
    testCursor = XCreateFontCursor(&x11wasm_browserDisplay.display, XC_watch);
    if ((testCursor == None)
	    || (BrowserCursorShape(testCursor) != XC_watch)
	    || (XDefineCursor(&x11wasm_browserDisplay.display, window, testCursor)
		    != Success)
	    || (X11WasmFindResource(window)->atts.cursor != testCursor)) {
	goto cleanup;
    }
    parsedColor.red = 0xffff;
    parsedColor.green = 0;
    parsedColor.blue = 0;
    exactColor.red = 0;
    exactColor.green = 0;
    exactColor.blue = 0xffff;
    if ((XRecolorCursor(&x11wasm_browserDisplay.display, testCursor, &parsedColor,
		    &exactColor) != Success)
	    || !X11WasmFindResource(testCursor)->hasCursorImage
	    || (BrowserCursorShape(testCursor) != BrowserJsXId(testCursor))
	    || (X11WasmFindResource(window)->atts.cursor != testCursor)) {
	goto cleanup;
    }
    memset(&parsedColor, 0, sizeof(parsedColor));
    memset(&exactColor, 0, sizeof(exactColor));
    exactColor.red = 0xffff;
    exactColor.green = 0xffff;
    exactColor.blue = 0xffff;
    if ((XRecolorCursor(&x11wasm_browserDisplay.display, testCursor, &parsedColor,
		    &exactColor) != Success)
	    || X11WasmFindResource(testCursor)->hasCursorImage
	    || (BrowserCursorShape(testCursor) != XC_watch)
	    || (X11WasmFindResource(window)->atts.cursor != testCursor)) {
	goto cleanup;
    }
    if ((XFreeCursor(&x11wasm_browserDisplay.display, testCursor) != Success)
	    || (X11WasmFindResource(testCursor) == NULL)
	    || (BrowserCursorShape(testCursor) != XC_watch)
	    || (X11WasmFindResource(window)->atts.cursor != testCursor)) {
	goto cleanup;
    }
    if ((XUndefineCursor(&x11wasm_browserDisplay.display, window) != Success)
	    || (X11WasmFindResource(window)->atts.cursor != None)
	    || (X11WasmFindResource(testCursor) != NULL)) {
	goto cleanup;
    }
    testCursor = None;
    cursorWindow = XCreateSimpleWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 1, 1, 0, 0, 0);
    testCursor = XCreateFontCursor(&x11wasm_browserDisplay.display, XC_watch);
    if ((cursorWindow == None) || (testCursor == None)
	    || (XDefineCursor(&x11wasm_browserDisplay.display, cursorWindow,
		    testCursor) != Success)
	    || (X11WasmFindResource(cursorWindow)->atts.cursor != testCursor)) {
	goto cleanup;
    }
    releasedCursor = testCursor;
    if ((XFreeCursor(&x11wasm_browserDisplay.display, releasedCursor) != Success)
	    || (X11WasmFindResource(releasedCursor) == NULL)) {
	goto cleanup;
    }
    testCursor = None;
    destroyedWindow = cursorWindow;
    if (XDestroyWindow(&x11wasm_browserDisplay.display, cursorWindow) != Success) {
	goto cleanup;
    }
    cursorWindow = None;
    if ((X11WasmFindResource(destroyedWindow) != NULL)
	    || (X11WasmFindResource(releasedCursor) != NULL)) {
	goto cleanup;
    }
    destroyedWindow = None;
    releasedCursor = None;
    cursorFont = XLoadFont(&x11wasm_browserDisplay.display, "cursor");
    cursorMaskFont = XLoadFont(&x11wasm_browserDisplay.display, "cursor");
    parsedColor.red = 0xffff;
    parsedColor.green = 0;
    parsedColor.blue = 0;
    exactColor.red = 0;
    exactColor.green = 0;
    exactColor.blue = 0xffff;
    testCursor = XCreateGlyphCursor(&x11wasm_browserDisplay.display, cursorFont,
	    cursorMaskFont, XC_watch, XC_watch + 1U, &parsedColor,
	    &exactColor);
    if ((cursorFont == None) || (cursorMaskFont == None)
	    || (testCursor == None)
	    || (X11WasmFindResource(testCursor) == NULL)
	    || !X11WasmFindResource(testCursor)->hasCursorImage
	    || (BrowserCursorShape(testCursor) != BrowserJsXId(testCursor))) {
	goto cleanup;
    }
    (void)XFreeCursor(&x11wasm_browserDisplay.display, testCursor);
    testCursor = None;
    cursorSourcePixmap = XCreateBitmapFromData(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, cursorSourceData, 1, 1);
    cursorMaskPixmap = XCreateBitmapFromData(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, cursorMaskData, 1, 1);
    parsedColor.red = 0xffff;
    parsedColor.green = 0;
    parsedColor.blue = 0;
    exactColor.red = 0;
    exactColor.green = 0xffff;
    exactColor.blue = 0;
    testCursor = XCreatePixmapCursor(&x11wasm_browserDisplay.display,
	    cursorSourcePixmap, cursorMaskPixmap, &parsedColor, &exactColor,
	    0, 0);
    if ((cursorSourcePixmap == None) || (cursorMaskPixmap == None)
	    || (testCursor == None)
	    || (X11WasmFindResource(testCursor) == NULL)
	    || !X11WasmFindResource(testCursor)->hasCursorImage
	    || (BrowserCursorShape(testCursor) != BrowserJsXId(testCursor))) {
	goto cleanup;
    }
    (void)XFreePixmap(&x11wasm_browserDisplay.display, cursorSourcePixmap);
    cursorSourcePixmap = None;
    (void)XFreePixmap(&x11wasm_browserDisplay.display, cursorMaskPixmap);
    cursorMaskPixmap = None;
    parsedColor.red = 0;
    parsedColor.green = 0;
    parsedColor.blue = 0xffff;
    exactColor.red = 0xffff;
    exactColor.green = 0xffff;
    exactColor.blue = 0;
    if ((XRecolorCursor(&x11wasm_browserDisplay.display, testCursor, &parsedColor,
		    &exactColor) != Success)
	    || (X11WasmFindResource(testCursor) == NULL)
	    || !X11WasmFindResource(testCursor)->hasCursorImage
	    || (BrowserCursorShape(testCursor) != BrowserJsXId(testCursor))) {
	goto cleanup;
    }
    (void)XFreeCursor(&x11wasm_browserDisplay.display, testCursor);
    testCursor = None;
    (void)XUnloadFont(&x11wasm_browserDisplay.display, cursorFont);
    cursorFont = None;
    (void)XUnloadFont(&x11wasm_browserDisplay.display, cursorMaskFont);
    cursorMaskFont = None;
    (void)XUnloadFont(&x11wasm_browserDisplay.display, queryFont);
    queryFont = None;

    result = 60;
    if (!XParseColor(&x11wasm_browserDisplay.display, firstColormap,
	    "rgb:1/22/333", &parsedColor)
	    || (parsedColor.red != 0x1111)
	    || (parsedColor.green != 0x2222)
	    || (parsedColor.blue != 0x3333)
	    || (parsedColor.pixel != 0x112233UL)) {
	goto cleanup;
    }
    if (!XAllocNamedColor(&x11wasm_browserDisplay.display, firstColormap,
	    "rgbi:0.5/1/0", &screenColor, &exactColor)
	    || (exactColor.red != 0x8000)
	    || (exactColor.green != 0xffff)
	    || (exactColor.blue != 0)
	    || (screenColor.red != 0x8080)
	    || (screenColor.pixel != 0x80ff00UL)) {
	goto cleanup;
    }
    if (!XParseColor(&x11wasm_browserDisplay.display, firstColormap,
	    "gray75", &parsedColor)
	    || (parsedColor.red != 0xbfbf)
	    || (parsedColor.green != 0xbfbf)
	    || (parsedColor.blue != 0xbfbf)
	    || (parsedColor.pixel != 0xbfbfbfUL)) {
	goto cleanup;
    }
    if (!XLookupColor(&x11wasm_browserDisplay.display, firstColormap,
	    "Dark Slate Gray", &exactColor, &screenColor)
	    || (exactColor.red != 0x2f2f)
	    || (exactColor.green != 0x4f4f)
	    || (exactColor.blue != 0x4f4f)
	    || (screenColor.pixel != 0x2f4f4fUL)) {
	goto cleanup;
    }
    if (!XLookupColor(&x11wasm_browserDisplay.display, firstColormap,
	    "alice blue", &exactColor, &screenColor)
	    || (exactColor.red != 0xf0f0)
	    || (exactColor.green != 0xf8f8)
	    || (exactColor.blue != 0xffff)
	    || (screenColor.pixel != 0xf0f8ffUL)) {
	goto cleanup;
    }
    if (!XLookupColor(&x11wasm_browserDisplay.display, firstColormap,
	    "DodgerBlue", &exactColor, &screenColor)
	    || (exactColor.red != 0x1e1e)
	    || (exactColor.green != 0x9090)
	    || (exactColor.blue != 0xffff)
	    || (screenColor.pixel != 0x1e90ffUL)) {
	goto cleanup;
    }
    if (!XLookupColor(&x11wasm_browserDisplay.display, firstColormap,
	    "green", &exactColor, &screenColor)
	    || (exactColor.red != 0x0000)
	    || (exactColor.green != 0x8080)
	    || (exactColor.blue != 0x0000)
	    || (screenColor.pixel != 0x008000UL)) {
	goto cleanup;
    }
    if (!XLookupColor(&x11wasm_browserDisplay.display, firstColormap,
	    "lime", &exactColor, &screenColor)
	    || (exactColor.red != 0x0000)
	    || (exactColor.green != 0xffff)
	    || (exactColor.blue != 0x0000)
	    || (screenColor.pixel != 0x00ff00UL)) {
	goto cleanup;
    }
    if ((XParseColor(&x11wasm_browserDisplay.display, firstColormap,
	    "rgb:12345/0/0", &parsedColor) != False)
	    || (XParseColor(&x11wasm_browserDisplay.display, firstColormap,
		    "rgbi:1.1/0/0", &parsedColor) != False)
	    || (XParseColor(&x11wasm_browserDisplay.display, firstColormap,
		    "gray101", &parsedColor) != False)) {
	goto cleanup;
    }

    if (XParseColor(&x11wasm_browserDisplay.display, (Colormap)0x7fffffebUL, "red",
	    NULL) != False) {
	goto cleanup;
    }
    result = 70;
    XSetAuthorization(NULL, 0, NULL, 0);
    if ((XChangeSaveSet(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
		    SetModeInsert) != Success)
	    || (XAddToSaveSet(&x11wasm_browserDisplay.display,
		    x11wasm_browserDisplay.rootWindow) != Success)
	    || (XRemoveFromSaveSet(&x11wasm_browserDisplay.display,
		    x11wasm_browserDisplay.rootWindow) != Success)
	    || (XSetCloseDownMode(&x11wasm_browserDisplay.display, DestroyAll)
		    != Success)
	    || (XSetCloseDownMode(&x11wasm_browserDisplay.display, RetainPermanent)
		    != Success)
	    || (XSetCloseDownMode(&x11wasm_browserDisplay.display, RetainTemporary)
		    != Success)
	    || (XKillClient(&x11wasm_browserDisplay.display, AllTemporary)
		    != Success)
	    || (XKillClient(&x11wasm_browserDisplay.display,
		    x11wasm_browserDisplay.rootWindow) != Success)
	    || (XActivateScreenSaver(&x11wasm_browserDisplay.display) != Success)
	    || (XResetScreenSaver(&x11wasm_browserDisplay.display) != Success)) {
	goto cleanup;
    }
    result = 71;
    if ((XGrabButton(&x11wasm_browserDisplay.display, Button1, AnyModifier,
		    x11wasm_browserDisplay.rootWindow, False, ButtonPressMask,
		    GrabModeAsync, GrabModeAsync, None, None) != Success)
	    || (XUngrabButton(&x11wasm_browserDisplay.display, AnyButton,
		    AnyModifier, x11wasm_browserDisplay.rootWindow) != Success)
	    || (XGrabKey(&x11wasm_browserDisplay.display, AnyKey, AnyModifier,
		    x11wasm_browserDisplay.rootWindow, False, GrabModeAsync,
		    GrabModeAsync) != Success)
		    || (XUngrabKey(&x11wasm_browserDisplay.display, AnyKey, AnyModifier,
			    x11wasm_browserDisplay.rootWindow) != Success)) {
		goto cleanup;
	    }
	    passiveGrabKeycode = XKeysymToKeycode(&x11wasm_browserDisplay.display, XK_a);
	    if ((passiveGrabKeycode == 0)
		    || (XGrabButton(&x11wasm_browserDisplay.display, Button1, ShiftMask,
			    x11wasm_browserDisplay.rootWindow, False,
			    ButtonPressMask | ButtonReleaseMask, GrabModeSync,
			    GrabModeAsync, None, None) != Success)
		    || !X11WasmQueuePointerEvent(ButtonPress,
			    x11wasm_browserDisplay.rootWindow, Button1, ShiftMask, 7, 9,
			    1200)
		    || (x11wasm_browserDisplay.pointerGrabWindow
			    != x11wasm_browserDisplay.rootWindow)
		    || !x11wasm_browserDisplay.pointerGrabPassive
		    || (x11wasm_browserDisplay.pointerGrabPointerMode != GrabModeSync)
		    || (x11wasm_browserDisplay.pointerGrabKeyboardMode != GrabModeAsync)
		    || !X11WasmQueuePointerEvent(ButtonRelease,
			    x11wasm_browserDisplay.rootWindow, Button1,
			    ShiftMask | Button1Mask, 7, 9, 1201)
		    || !x11wasm_browserDisplay.pointerGrabPassive
		    || (XAllowEvents(&x11wasm_browserDisplay.display, AsyncPointer,
			    CurrentTime) != Success)
		    || (x11wasm_browserDisplay.pointerGrabWindow != None)
		    || x11wasm_browserDisplay.pointerGrabPassive
		    || (XUngrabButton(&x11wasm_browserDisplay.display, Button1,
			    ShiftMask, x11wasm_browserDisplay.rootWindow) != Success)
		    || (XGrabKey(&x11wasm_browserDisplay.display, passiveGrabKeycode,
			    ShiftMask, x11wasm_browserDisplay.rootWindow, False,
			    GrabModeAsync, GrabModeSync) != Success)
		    || !BrowserQueueKeyEventFields(KeyPress,
			    x11wasm_browserDisplay.rootWindow, passiveGrabKeycode, XK_a,
			    ShiftMask, 7, 9, 1210, 0)
		    || (x11wasm_browserDisplay.keyboardGrabWindow
			    != x11wasm_browserDisplay.rootWindow)
		    || !x11wasm_browserDisplay.keyboardGrabPassive
		    || (x11wasm_browserDisplay.keyboardGrabPointerMode != GrabModeAsync)
		    || (x11wasm_browserDisplay.keyboardGrabKeyboardMode != GrabModeSync)
		    || !BrowserQueueKeyEventFields(KeyRelease,
			    x11wasm_browserDisplay.rootWindow, passiveGrabKeycode, XK_a,
			    ShiftMask, 7, 9, 1211, 0)
		    || !x11wasm_browserDisplay.keyboardGrabPassive
		    || (XAllowEvents(&x11wasm_browserDisplay.display, AsyncKeyboard,
			    CurrentTime) != Success)
		    || (x11wasm_browserDisplay.keyboardGrabWindow != None)
		    || x11wasm_browserDisplay.keyboardGrabPassive
		    || (XUngrabKey(&x11wasm_browserDisplay.display, passiveGrabKeycode,
			    ShiftMask, x11wasm_browserDisplay.rootWindow) != Success)) {
		goto cleanup;
	    }
	    BrowserClearEventQueue();
	    result = 72;
    if ((XGrabPointer(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
		    False, ButtonPressMask, GrabModeSync, GrabModeSync,
		    None, None, CurrentTime) != GrabSuccess)
	    || (XChangeActivePointerGrab(&x11wasm_browserDisplay.display,
		    PointerMotionMask, None, CurrentTime) != Success)
	    || (x11wasm_browserDisplay.pointerGrabEventMask != PointerMotionMask)
	    || (XAllowEvents(&x11wasm_browserDisplay.display, AsyncBoth, CurrentTime)
		    != Success)
	    || (x11wasm_browserDisplay.pointerGrabPointerMode != GrabModeAsync)
	    || (x11wasm_browserDisplay.pointerGrabKeyboardMode != GrabModeAsync)
	    || (XUngrabPointer(&x11wasm_browserDisplay.display, CurrentTime)
		    != Success)) {
	goto cleanup;
    }
    result = 73;
    if ((XGrabKeyboard(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
		    False, GrabModeSync, GrabModeSync, CurrentTime)
		    != GrabSuccess)
	    || (XAllowEvents(&x11wasm_browserDisplay.display, AsyncBoth, CurrentTime)
		    != Success)
	    || (x11wasm_browserDisplay.keyboardGrabPointerMode != GrabModeAsync)
	    || (x11wasm_browserDisplay.keyboardGrabKeyboardMode != GrabModeAsync)
	    || (XUngrabKeyboard(&x11wasm_browserDisplay.display, CurrentTime)
		    != Success)) {
	goto cleanup;
    }
    result = 74;

    if ((x11wasm_browserDisplay.serverGrabDepth != 0)
	    || (x11wasm_primaryClient.synchronize != 0)
	    || (x11wasm_primaryClient.afterFunction != NULL)) {
	goto cleanup;
    }
    if ((XGetScreenSaver(&x11wasm_browserDisplay.display, &screenSaverTimeout,
	    &screenSaverInterval, &screenSaverPreferBlanking,
	    &screenSaverAllowExposures) != Success)
	    || (screenSaverTimeout != X11_WASM_DEFAULT_SCREEN_SAVER_TIMEOUT)
	    || (screenSaverInterval != X11_WASM_DEFAULT_SCREEN_SAVER_INTERVAL)
	    || (screenSaverPreferBlanking != DefaultBlanking)
	    || (screenSaverAllowExposures != DefaultExposures)) {
	goto cleanup;
    }
    (void)XSetScreenSaver(&x11wasm_browserDisplay.display, 120, 30,
	    PreferBlanking, AllowExposures);
    if ((XGetScreenSaver(&x11wasm_browserDisplay.display, &screenSaverTimeout,
	    &screenSaverInterval, &screenSaverPreferBlanking,
	    &screenSaverAllowExposures) != Success)
	    || (screenSaverTimeout != 120)
	    || (screenSaverInterval != 30)
	    || (screenSaverPreferBlanking != PreferBlanking)
	    || (screenSaverAllowExposures != AllowExposures)) {
	goto cleanup;
    }
    if ((XSetScreenSaver(&x11wasm_browserDisplay.display, -1, -1,
		    DefaultBlanking, DefaultExposures) != Success)
	    || (XGetScreenSaver(&x11wasm_browserDisplay.display, &screenSaverTimeout,
		    &screenSaverInterval, &screenSaverPreferBlanking,
		    &screenSaverAllowExposures) != Success)
	    || (screenSaverTimeout != X11_WASM_DEFAULT_SCREEN_SAVER_TIMEOUT)
	    || (screenSaverInterval != X11_WASM_DEFAULT_SCREEN_SAVER_INTERVAL)
	    || (screenSaverPreferBlanking != DefaultBlanking)
	    || (screenSaverAllowExposures != DefaultExposures)) {
	goto cleanup;
    }
    (void)XSetScreenSaver(&x11wasm_browserDisplay.display, 120, 30,
	    PreferBlanking, AllowExposures);
    result = 75;
    screenSaverInfo = XScreenSaverAllocInfo();
    if (screenSaverInfo == NULL) {
	goto cleanup;
    }
    result = 751;
    if (XScreenSaverQueryInfo(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, screenSaverInfo) != True) {
	goto cleanup;
    }
    result = 752;
    if (screenSaverInfo->window != x11wasm_browserDisplay.rootWindow) {
	goto cleanup;
    }
    result = 753;
    if (screenSaverInfo->state != ScreenSaverOff) {
	goto cleanup;
    }
    result = 754;
    if (screenSaverInfo->kind != ScreenSaverInternal) {
	goto cleanup;
    }
    result = 755;
    if (screenSaverInfo->til_or_since > 120000UL) {
	goto cleanup;
    }
    result = 76;
    (void)XGrabServer(&x11wasm_browserDisplay.display);
    if (x11wasm_browserDisplay.serverGrabDepth != 1) {
	goto cleanup;
    }
    (void)XGrabServer(&x11wasm_browserDisplay.display);
    if (x11wasm_browserDisplay.serverGrabDepth != 2) {
	goto cleanup;
    }
    (void)XUngrabServer(&x11wasm_browserDisplay.display);
    if (x11wasm_browserDisplay.serverGrabDepth != 1) {
	goto cleanup;
    }
    (void)XUngrabServer(&x11wasm_browserDisplay.display);
    if (x11wasm_browserDisplay.serverGrabDepth != 0) {
	goto cleanup;
    }
    (void)XUngrabServer(&x11wasm_browserDisplay.display);
    if (x11wasm_browserDisplay.serverGrabDepth != 0) {
	goto cleanup;
    }
    result = 77;
    oldFlushSerial = x11wasm_browserDisplay.flushSerial;
    oldSyncSerial = x11wasm_browserDisplay.syncSerial;
    oldAfterFunction = XSynchronize(&x11wasm_browserDisplay.display, True);
    if ((oldAfterFunction != NULL)
	    || (x11wasm_primaryClient.synchronize != 1)
	    || (x11wasm_primaryClient.afterFunction != BrowserSynchronizedAfterFunction)
	    || (x11wasm_browserDisplay.flushSerial <= oldFlushSerial)
	    || (x11wasm_browserDisplay.syncSerial <= oldSyncSerial)) {
	goto cleanup;
    }
    oldFlushSerial = x11wasm_browserDisplay.flushSerial;
    oldSyncSerial = x11wasm_browserDisplay.syncSerial;
    oldAfterFunction = XSynchronize(&x11wasm_browserDisplay.display, True);
    if ((oldAfterFunction != BrowserSynchronizedAfterFunction)
	    || (x11wasm_primaryClient.synchronize != 1)
	    || (x11wasm_primaryClient.afterFunction != BrowserSynchronizedAfterFunction)
	    || (x11wasm_browserDisplay.flushSerial <= oldFlushSerial)
	    || (x11wasm_browserDisplay.syncSerial <= oldSyncSerial)) {
	goto cleanup;
    }
    oldAfterFunction = XSynchronize(&x11wasm_browserDisplay.display, False);
    if ((oldAfterFunction != BrowserSynchronizedAfterFunction)
	    || (x11wasm_primaryClient.synchronize != 0)
	    || (x11wasm_primaryClient.afterFunction != NULL)
	    || (XSynchronize(&x11wasm_browserDisplay.display, False) != NULL)) {
	goto cleanup;
    }
    browserTestAfterFunctionCount = 0;
    oldAfterFunction = XSetAfterFunction(&x11wasm_browserDisplay.display,
	    BrowserTestAfterFunction);
    if ((oldAfterFunction != NULL) || (x11wasm_primaryClient.synchronize != 0)
	    || (x11wasm_primaryClient.afterFunction != BrowserTestAfterFunction)
	    || (XNoOp(&x11wasm_browserDisplay.display) != Success)
	    || (browserTestAfterFunctionCount != 1)) {
	goto cleanup;
    }
    oldAfterFunction = XSetAfterFunction(&x11wasm_browserDisplay.display, NULL);
    if ((oldAfterFunction != BrowserTestAfterFunction)
	    || (x11wasm_primaryClient.synchronize != 0)
	    || (x11wasm_primaryClient.afterFunction != NULL)
	    || (browserTestAfterFunctionCount != 1)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    if (modifierBusyKeyPressed) {
	(void)BrowserQueueKeyEventFields(KeyRelease, x11wasm_browserDisplay.rootWindow,
		(KeyCode)X11_WASM_KEYCODE_EQUAL, XK_equal, 0, 0, 0,
		CurrentTime, 0);
	BrowserClearEventQueue();
    }
    (void)XDeleteContext(&x11wasm_browserDisplay.display, contextRidOne, contextOne);
    (void)XDeleteContext(&x11wasm_browserDisplay.display, contextRidOne, contextTwo);
    (void)XDeleteContext(&x11wasm_browserDisplay.display, contextRidTwo, contextOne);
    if (extensionList != NULL) {
	XFreeExtensionList(extensionList);
    }
    if (screenSaverInfo != NULL) {
	XFree(screenSaverInfo);
    }
    if (stringList != NULL) {
	XFreeStringList(stringList);
    }
    if (listedFontNames != NULL) {
	XFreeFontNames(listedFontNames);
    }
    if ((listedFontInfoNames != NULL) || (listedFontInfo != NULL)) {
	XFreeFontInfo(listedFontInfoNames, listedFontInfo,
		listedFontInfoCount);
    }
    if (fontPathList != NULL) {
	XFreeFontPath(fontPathList);
    }
    BrowserClearFontPath();
    if (hostList != NULL) {
	XFree(hostList);
    }
    if (wideList != NULL) {
	XwcFreeStringList(wideList);
    }
    if (missingCharsets != NULL) {
	XFreeStringList(missingCharsets);
    }
    if (fontSet != NULL) {
	XFreeFontSet(&x11wasm_browserDisplay.display, fontSet);
    }
    if (listProp.value != NULL) {
	XFree(listProp.value);
    }
    if (titleProp.value != NULL) {
	XFree(titleProp.value);
    }
    if (iconProp.value != NULL) {
	XFree(iconProp.value);
    }
    if (machineProp.value != NULL) {
	XFree(machineProp.value);
    }
    if (customProp.value != NULL) {
	XFree(customProp.value);
    }
    if (mbProp.value != NULL) {
	XFree(mbProp.value);
    }
    if (utf8Prop.value != NULL) {
	XFree(utf8Prop.value);
    }
    if (stdProp.value != NULL) {
	XFree(stdProp.value);
    }
    if (wideProp.value != NULL) {
	XFree(wideProp.value);
    }
    if (readProp.value != NULL) {
	XFree(readProp.value);
    }
    if (propertyAtoms != NULL) {
	XFree(propertyAtoms);
    }
    if (rotatePropertyData != NULL) {
	XFree(rotatePropertyData);
    }
    if (fetchedCutBuffer != NULL) {
	XFree(fetchedCutBuffer);
    }
    if (fetchedName != NULL) {
	XFree(fetchedName);
    }
    if (fetchedIconName != NULL) {
	XFree(fetchedIconName);
    }
    if (fontAtomName != NULL) {
	XFree(fontAtomName);
    }
    for (atomNameIndex = 0; atomNameIndex < 3; atomNameIndex++) {
	if (batchAtomNameReturns[atomNameIndex] != NULL) {
	    XFree(batchAtomNameReturns[atomNameIndex]);
	}
    }
    if (fontLongPerCharLogical != NULL) {
	ckfree(fontLongPerCharLogical);
    }
    if (queryFontStruct != NULL) {
	XFreeFont(&x11wasm_browserDisplay.display, queryFontStruct);
    }
    if (queryFontInfo != NULL) {
	XFreeFontInfo(NULL, queryFontInfo, 1);
    }
    if (queryGCFontInfo != NULL) {
	XFreeFontInfo(NULL, queryGCFontInfo, 1);
    }
    if (keyboardMapping != NULL) {
	XFree(keyboardMapping);
    }
    if (modifierMap != NULL) {
	XFreeModifiermap(modifierMap);
    }
    if (testCursor != None) {
	(void)XFreeCursor(&x11wasm_browserDisplay.display, testCursor);
    }
    if (inputOnlyGC != NULL) {
	(void)XFreeGC(&x11wasm_browserDisplay.display, inputOnlyGC);
    }
    if (queryGC != NULL) {
	(void)XFreeGC(&x11wasm_browserDisplay.display, queryGC);
    }
    if (queryFont != None) {
	(void)XUnloadFont(&x11wasm_browserDisplay.display, queryFont);
    }
    if (textItemFont != None) {
	(void)XUnloadFont(&x11wasm_browserDisplay.display, textItemFont);
    }
    if (cursorFont != None) {
	(void)XUnloadFont(&x11wasm_browserDisplay.display, cursorFont);
    }
    if (cursorMaskFont != None) {
	(void)XUnloadFont(&x11wasm_browserDisplay.display, cursorMaskFont);
    }
    if (classHintReturn.res_name != NULL) {
	XFree(classHintReturn.res_name);
    }
    if (classHintReturn.res_class != NULL) {
	XFree(classHintReturn.res_class);
    }
    if (commandArgvReturn != NULL) {
	XFreeStringList(commandArgvReturn);
    }
    if (wmHintsReturn != NULL) {
	XFree(wmHintsReturn);
    }
    if (iconSizesReturn != NULL) {
	XFree(iconSizesReturn);
    }
    if (allocatedIconSize != NULL) {
	XFree(allocatedIconSize);
    }
    if (allocatedStandardColormap != NULL) {
	XFree(allocatedStandardColormap);
    }
    if (standardColormapsReturn != NULL) {
	XFree(standardColormapsReturn);
    }
    if (pixmapFormats != NULL) {
	XFree(pixmapFormats);
    }
    if (depthList != NULL) {
	XFree(depthList);
    }
    if (visualInfoList != NULL) {
	XFree(visualInfoList);
    }
    if (colormapWindowsReturn != NULL) {
	XFree(colormapWindowsReturn);
    }
    if (protocolAtomsReturn != NULL) {
	XFree(protocolAtomsReturn);
    }
    if (transientForData != NULL) {
	XFree(transientForData);
    }
    if (reparentChildrenReturn != NULL) {
	XFree(reparentChildrenReturn);
    }
    if (image16 != NULL) {
	(void)XDestroyImage(image16);
    }
    if (invalidFormatImage != NULL) {
	(void)XDestroyImage(invalidFormatImage);
    }
    if (invalidDepthImage != NULL) {
	(void)XDestroyImage(invalidDepthImage);
    }
    if (invalidXYBitmapDepthImage != NULL) {
	(void)XDestroyImage(invalidXYBitmapDepthImage);
    }
    if (invalidOffsetImage != NULL) {
	(void)XDestroyImage(invalidOffsetImage);
    }
    if (invalidBitmapPadImage != NULL) {
	(void)XDestroyImage(invalidBitmapPadImage);
    }
    if (shortStrideImage != NULL) {
	(void)XDestroyImage(shortStrideImage);
    }
    if (bitmapImage != NULL) {
	(void)XDestroyImage(bitmapImage);
    }
    if (subImage16 != NULL) {
	(void)XDestroyImage(subImage16);
    }
    if (subBitmapImage != NULL) {
	(void)XDestroyImage(subBitmapImage);
    }
    if (xyPixmapImage != NULL) {
	(void)XDestroyImage(xyPixmapImage);
    }
    if (subXYPixmapImage != NULL) {
	(void)XDestroyImage(subXYPixmapImage);
    }
    if (xyBitmapReadback != NULL) {
	(void)XDestroyImage(xyBitmapReadback);
    }
    if (xyPixmapReadback != NULL) {
	(void)XDestroyImage(xyPixmapReadback);
    }
    if (xyPixmapWindowReadback != NULL) {
	(void)XDestroyImage(xyPixmapWindowReadback);
    }
    if (xyBitmapSubImage != NULL) {
	(void)XDestroyImage(xyBitmapSubImage);
    }
    if (bitmapDataReadback != NULL) {
	(void)XDestroyImage(bitmapDataReadback);
    }
    if (stackImageReadback != NULL) {
	(void)XDestroyImage(stackImageReadback);
    }
    if (xyBitmapImage != NULL) {
	(void)XDestroyImage(xyBitmapImage);
    }
    if (textReadback != NULL) {
	(void)XDestroyImage(textReadback);
    }
    if (xyBitmapGC != NULL) {
	(void)XFreeGC(&x11wasm_browserDisplay.display, xyBitmapGC);
    }
    if (xyPixmapWindowGC != NULL) {
	(void)XFreeGC(&x11wasm_browserDisplay.display, xyPixmapWindowGC);
    }
    if (textGC != NULL) {
	(void)XFreeGC(&x11wasm_browserDisplay.display, textGC);
    }
    if (xyPixmapWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, xyPixmapWindow);
    }
    if (xyBitmapPixmap != None) {
	(void)XFreePixmap(&x11wasm_browserDisplay.display, xyBitmapPixmap);
    }
    if (bitmapDataPixmap != None) {
	(void)XFreePixmap(&x11wasm_browserDisplay.display, bitmapDataPixmap);
    }
    if (stackImagePixmap != None) {
	(void)XFreePixmap(&x11wasm_browserDisplay.display, stackImagePixmap);
    }
    if (cursorSourcePixmap != None) {
	(void)XFreePixmap(&x11wasm_browserDisplay.display, cursorSourcePixmap);
    }
    if (cursorMaskPixmap != None) {
	(void)XFreePixmap(&x11wasm_browserDisplay.display, cursorMaskPixmap);
    }
    if (textPixmap != None) {
	(void)XFreePixmap(&x11wasm_browserDisplay.display, textPixmap);
    }
    if (regionA != NULL) {
	XDestroyRegion(regionA);
    }
    if (regionB != NULL) {
	XDestroyRegion(regionB);
    }
    if (regionC != NULL) {
	XDestroyRegion(regionC);
    }
    if (polygonRegion != NULL) {
	XDestroyRegion(polygonRegion);
    }
    XFree(preeditSpotReturn);
    XFree(preeditAreaReturn);
    XFree(preeditAreaNeededReturn);
    XFree(statusAreaReturn);
    if (preeditAttributes != NULL) {
	XFree(preeditAttributes);
    }
    if (statusAttributes != NULL) {
	XFree(statusAttributes);
    }
    if (inputContext != NULL) {
	XDestroyIC(inputContext);
    }
    if (inputMethod != NULL) {
	(void)XCloseIM(inputMethod);
    }
    x11wasm_ioErrorHandler = savedIOErrorHandler;
    if (x11wasm_localeModifiers != NULL) {
	ckfree(x11wasm_localeModifiers);
    }
    x11wasm_localeModifiers = savedLocaleModifiers;
    x11wasm_browserDisplay.serverGrabDepth = 0;
    BrowserSyncServerGrabState();
    x11wasm_primaryClient.synchronize = 0;
    x11wasm_primaryClient.afterFunction = NULL;
    x11wasm_primaryClient.runningAfterFunction = 0;
    BrowserSyncSynchronizeState(&x11wasm_browserDisplay.display);
    x11wasm_browserDisplay.screenSaverTimeout = X11_WASM_DEFAULT_SCREEN_SAVER_TIMEOUT;
    x11wasm_browserDisplay.screenSaverInterval = X11_WASM_DEFAULT_SCREEN_SAVER_INTERVAL;
    x11wasm_browserDisplay.screenSaverPreferBlanking = DefaultBlanking;
    x11wasm_browserDisplay.screenSaverAllowExposures = DefaultExposures;
    (void)X11WasmJsSetScreenSaverSettings(
	    X11_WASM_DEFAULT_SCREEN_SAVER_TIMEOUT,
	    X11_WASM_DEFAULT_SCREEN_SAVER_INTERVAL, DefaultBlanking,
	    DefaultExposures);
    BrowserResetHostAccessControl();
    if (copyExposurePixmap != None) {
	(void)XFreePixmap(&x11wasm_browserDisplay.display, copyExposurePixmap);
    }
    if (widePixmap != None) {
	(void)XFreePixmap(&x11wasm_browserDisplay.display, widePixmap);
    }
    if (pixmap != None) {
	(void)XFreePixmap(&x11wasm_browserDisplay.display, pixmap);
    }
    if (window != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, window);
    }
    if (notifyWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, notifyWindow);
    }
    if (destroyGrandchildWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, destroyGrandchildWindow);
    }
    if (destroyChildWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, destroyChildWindow);
    }
    if (destroyParentWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, destroyParentWindow);
    }
    if (simpleWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, simpleWindow);
    }
    if (inputOnlyWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, inputOnlyWindow);
    }
    if (cursorWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, cursorWindow);
    }
    if (invalidInputOnlyWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, invalidInputOnlyWindow);
    }
    if (gravitySouthEastWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, gravitySouthEastWindow);
    }
    if (gravityCenterWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, gravityCenterWindow);
    }
    if (gravityUnmapWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, gravityUnmapWindow);
    }
    if (gravityParentWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, gravityParentWindow);
    }
    if (mapSubTopWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, mapSubTopWindow);
    }
    if (mapSubMiddleWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, mapSubMiddleWindow);
    }
    if (mapSubBottomWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, mapSubBottomWindow);
    }
    if (mapSubParentWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, mapSubParentWindow);
    }
    if (reparentChildWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, reparentChildWindow);
    }
    if (reparentNewParentWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, reparentNewParentWindow);
    }
    if (reparentOldParentWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, reparentOldParentWindow);
    }
    if (firstColormap != None) {
	(void)XFreeColormap(&x11wasm_browserDisplay.display, firstColormap);
    }
    if (secondColormap != None) {
	(void)XFreeColormap(&x11wasm_browserDisplay.display, secondColormap);
    }
    return result;
}
