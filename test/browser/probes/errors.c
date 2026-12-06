#include "XlibInt.h"
#include "callbacks.h"

EMSCRIPTEN_KEEPALIVE int
X11WasmTestXErrorHandler(void)
{
    XErrorHandler oldHandler;
    Window invalidWindow = (Window)0x7ffffffeUL;
    unsigned long initialSerial;
    int result;
    int getResult;
    int attributesResult;
    int geometryResult;
    int translateSourceResult;
    int translateDestinationResult;
    int warpPointerSizeResult;
    int queryPointerResult;
    int clearAreaExposuresResult;
    int clearAreaSizeResult;
    int invalidSendEventTypeResult;
    int sendEventPropagateResult;
    int sendEventResult;
    Atom invalidInternAtomResult;
    int selectionValidationResultSum;
    int freePixmapResult;
    int putImageResult;
    int copyAreaSourceResult;
    int copyAreaTargetResult;
    int copyAreaSizeResult;
    int copyPlaneSourceResult;
    int copyPlaneTargetResult;
    int copyPlaneSizeResult;
    int copyPlaneZeroPlaneResult;
    int copyPlaneMultiplePlaneResult;
    int copyPlaneOutOfRangePlaneResult;
    int copyAreaDepthMismatchResult;
    int drawGCDepthMismatchResult;
    int copyPlaneGCDepthMismatchResult;
    int putImageGCDepthMismatchResult;
    int drawResultSum;
    int drawValueValidationResultSum;
    int gcResultSum;
    int getGCValuesInvalidResult;
    int freeTemporaryGCResult;
    int cursorResultSum;
    int gcReferenceResultSum;
    int invalidDrawGCResultSum;
    int invalidFreeColormapResult;
    int invalidAllocColorResult;
    int invalidAllocNamedColorResult;
    int invalidAllocColorCellsResult;
    int invalidAllocColorPlanesResult;
    int invalidLookupColorResult;
    int invalidQueryColorResult;
    int invalidQueryColorsResultSum;
    int invalidFreeColorsResult;
    int invalidFreeColorsListResultSum;
    int validRootPixmapResultSum;
    int rootPixmapErrorCount;
    int invalidWindowAttributeResultSum;
    int configureValidationResultSum;
    int reconfigureValidResult;
    int reconfigureInvalidScreenResult;
    int iconifyValidResult;
    int iconifyInvalidScreenResult;
    int withdrawValidResult;
    int withdrawInvalidScreenResult;
    int focusValidationResultSum;
    int grabKeyboardModeResult;
    int grabKeyboardOwnerEventsResult;
    int grabKeyboardWindowResult;
    int grabPointerModeResult;
    int grabPointerOwnerEventsResult;
    int grabPointerEventMaskResult;
    int grabPointerWindowResult;
    int grabPointerConfineResult;
    int grabPointerCursorResult;
    int passiveGrabValidationResultSum;
    int sawCopyPlaneZeroBadValue;
    int sawCopyPlaneMultipleBadValue;
    int sawCopyPlaneOutOfRangeBadValue;
    int sawDrawGCDepthBadMatch;
    int sawCopyPlaneGCDepthBadMatch;
    int sawPutImageGCDepthBadMatch;
    int sawGrabButtonBadValue;
    int sawGrabButtonBadWindow;
    int sawGrabKeyBadValue;
    int sawUngrabKeyBadWindow;
    int sawAllowEventsBadValue;
    int sawChangeActivePointerGrabBadValue;
    int sawChangeActivePointerGrabBadCursor;
    int sawRecolorCursorBadCursor;
    int queryTextExtentsResultSum;
    int sawQueryTextExtentsBadFont;
    int sawQueryTextExtents16BadFont;
    int invalidSetFontPathResult;
    int sawSetFontPathBadValue;
    int invalidPointerMapLengthResult;
    int duplicatePointerMapResult;
    int sawPointerMapLengthBadValue;
    int sawPointerMapDuplicateBadValue;
    XModifierKeymap *duplicateModifierMap = NULL;
    int duplicateModifierMapResult;
    int sawModifierMapDuplicateBadValue;
    int bellValidationResult;
    int propertyValidationResultSum;
    int invalidWMColormapCountResult;
    int invalidWMColormapListResult;
    int changePixmapPropertyResult;
    int getPixmapPropertyResult;
    int deletePixmapPropertyResult;
    int queryPixmapResult;
    int getInvalidAtomResult;
    int getNegativeOffsetResult;
    int getNegativeLengthResult;
    int getLargeOffsetResult;
    int getDeletePropertyResult;
    int rotateWindowValidationResultSum;
    int sawRotateWindowBadMatch;
    int sawRotateWindowDuplicateBadMatch;
    int storeBufferValidationResult;
    int cutBufferErrorCount;
    int sawStoreBufferNoError;
    int invalidFetchBufferLength = -1;
    char *invalidFetchBuffer = NULL;
    int sawFetchBufferNoError;
    int invalidAtomNamesResult;
    int sawGeometryBadDrawable;
    int sawGetSubImageBadMatch;
    int sawWarpPointerBadValue;
    int warpPointerZeroWidthX;
    int warpPointerZeroWidthY;
    int warpPointerZeroHeightX;
    int warpPointerZeroHeightY;
    int sawClearAreaBadValue;
    int sawConfigureBadMatch;
    int reparentInputOnlyResult;
    int sawReparentInputOnlyBadMatch;
    int sawReconfigureBadValue;
    int sawIconifyBadValue;
    int sawWithdrawBadValue;
    Window focusBeforeValidation = None;
    Window focusAfterValidation = None;
    int revertBeforeValidation = 0;
    int revertAfterValidation = 0;
    Window invalidCreateWindowResult;
    Pixmap createPixmapResult;
    Pixmap invalidCreatePixmapWidthResult;
    Pixmap invalidCreatePixmapHeightResult;
    Pixmap invalidCreatePixmapSizeResult;
    Pixmap invalidCreatePixmapDepthResult;
    Pixmap colorPixmap;
    Pixmap depthOnePixmap;
    Pixmap propertyPixmap;
    Colormap validColormap;
    Colormap invalidCreateColormapResult;
    Colormap invalidVisualColormapResult;
    GC createGCResult;
    GC createInvalidValueGCResult;
    GC createInvalidMaskGCResult;
    GC defaultGC;
    GC temporaryGC;
    GC referenceGC;
    GC depthOneGC;
    GC invalidGC;
    GContext defaultGContext;
    GContext nextTemporaryGContext;
    GContext temporaryGContext;
    Font validFont;
    Cursor validCursor;
    Cursor invalidPixmapCursorResult;
    Cursor badMatchCursorResult;
    Cursor invalidGlyphFontCursorResult;
    Cursor invalidGlyphValueCursorResult;
    XImage *getImageResult;
    XImage *invalidFormatGetImageResult;
    XImage *xyBitmapGetImageResult;
    XImage *oversizeGetImageResult;
    XImage *outOfBoundsGetImageResult;
    XImage *getSubImageDepthMismatchResult;
    XImage *unviewableGetImageResult = NULL;
    XImage invalidFormatPutImage;
    XImage depthMismatchPutImage;
    XImage depthMismatchSubImage;
    int invalidFormatPutImageResult;
    int depthMismatchPutImageResult;
    unsigned char *propertyData = NULL;
    unsigned char *largeLengthPropertyData = NULL;
    Window invalidSelectionOwnerResult;
    Atom actualType = None;
    Atom largeLengthActualType = None;
    int actualFormat = -1;
    int largeLengthActualFormat = -1;
    unsigned long itemCount = 1;
    unsigned long largeLengthItemCount = 0;
    unsigned long bytesAfter = 1;
    unsigned long largeLengthBytesAfter = 1;
    char *invalidAtomName = NULL;
    char *invalidAtomNames[2];
    Window root = None;
    Window child = None;
    Window configureWindow = None;
    Window inputOnlyParentWindow = None;
    int x = -1;
    int y = -1;
    unsigned int width = 1;
    unsigned int height = 1;
    unsigned int borderWidth = 1;
    unsigned int depth = 1;
    const unsigned char value[] = "x";
    XWindowChanges changes;
    XSetWindowAttributes attributes;
    XWindowAttributes windowAttributes;
    XGCValues gcValues;
    XColor color;
    XColor exactColor;
    XColor screenColor;
    XIconSize oversizedIconSize;
    XStandardColormap oversizedStandardColormap;
    XRectangle clipRect;
    Visual mismatchedVisual;
    XEvent event;
    XPoint points[3];
    XSegment segment;
    XChar2b text16[1];
    XTextItem textItems[1];
    XTextItem16 textItems16[1];
    const char zeroDash[] = {'\0'};
    const unsigned char pointerMap[5] = {
	Button1, Button2, Button3, Button4, Button5
    };
    const unsigned char duplicatePointerMap[5] = {
	Button1, Button2, Button2, Button4, Button5
    };
    Atom validProperty;
    Atom validSelection;
    Atom invalidAtom = (Atom)0x7fffffedUL;
    Atom invalidAtomList[2];
    Atom rotateErrorAtoms[2];
    Atom atomPropertyValue = XA_WM_NAME;
    unsigned long colorPixel = 0;
    unsigned long colorPlaneMasks[1];
    unsigned long colorPlanePixels[1];
    unsigned long colorPlaneRedMask = 0;
    unsigned long colorPlaneGreenMask = 0;
    unsigned long colorPlaneBlueMask = 0;
    unsigned long invalidGCMask = 1UL << 30;
    unsigned long invalidWindowAttributeMask = 1UL << 30;
    unsigned long invalidCopyPlaneOutOfRange = 0UL;
    unsigned int expectedRequestCodeSum;
    unsigned long long expectedRequestCodeMask;
    Window invalidCreateSizeResult;
    Window invalidCreateLargeWindowResult;
    Window invalidCreateSimpleWindowResult;
    Window invalidCreateDepthWindowResult;
    Window invalidCreateVisualWindowResult;
    Window invalidCreateParentClassWindowResult;
    Window invalidCreateAttributeMaskWindowResult;
    int largeLengthGetResult;
    int largeLengthGetOk = 0;

    BrowserInitDisplay();
    invalidCopyPlaneOutOfRange =
	    BrowserDepthPlaneMask((unsigned int)DefaultDepth(
		    &x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display))) + 1UL;
    memset(&changes, 0, sizeof(changes));
    memset(&attributes, 0, sizeof(attributes));
    memset(&gcValues, 0, sizeof(gcValues));
    memset(&color, 0, sizeof(color));
    memset(&exactColor, 0, sizeof(exactColor));
    memset(&screenColor, 0, sizeof(screenColor));
    memset(&oversizedIconSize, 0, sizeof(oversizedIconSize));
    memset(&oversizedStandardColormap, 0, sizeof(oversizedStandardColormap));
    memset(&clipRect, 0, sizeof(clipRect));
    memset(&event, 0, sizeof(event));
    memset(&invalidFormatPutImage, 0, sizeof(invalidFormatPutImage));
    memset(&depthMismatchPutImage, 0, sizeof(depthMismatchPutImage));
    memset(&depthMismatchSubImage, 0, sizeof(depthMismatchSubImage));
    memset(colorPlaneMasks, 0, sizeof(colorPlaneMasks));
    memset(colorPlanePixels, 0, sizeof(colorPlanePixels));
    memset(points, 0, sizeof(points));
    memset(&segment, 0, sizeof(segment));
    memset(text16, 0, sizeof(text16));
    memset(invalidAtomNames, 0, sizeof(invalidAtomNames));
    invalidAtomList[0] = XA_WM_NAME;
    invalidAtomList[1] = invalidAtom;
    event.type = KeyPress;
    invalidFormatPutImage.format = 99;
    depthMismatchPutImage.format = ZPixmap;
    depthMismatchPutImage.depth = DefaultDepth(&x11wasm_browserDisplay.display,
	    DefaultScreen(&x11wasm_browserDisplay.display));
    depthMismatchSubImage.format = ZPixmap;
    depthMismatchSubImage.depth = 1;
    points[1].x = 1;
    points[2].y = 1;
    segment.x2 = 1;
    text16[0].byte2 = 'x';
    gcValues.foreground = 1;
    clipRect.width = 1;
    clipRect.height = 1;
    defaultGC = DefaultGC(&x11wasm_browserDisplay.display,
	    DefaultScreen(&x11wasm_browserDisplay.display));
    defaultGContext = XGContextFromGC(defaultGC);
    invalidGC = (GC)(uintptr_t)invalidWindow;
    initialSerial = LastKnownRequestProcessed(&x11wasm_browserDisplay.display);
    x11wasm_browserTestXErrorCount = 0;
    x11wasm_browserTestLastErrorCode = Success;
    x11wasm_browserTestLastRequestCode = 0;
    x11wasm_browserTestLastResourceId = None;
    x11wasm_browserTestLastSerial = 0;
    x11wasm_browserTestRequestCodeSum = 0;
    x11wasm_browserTestRequestCodeMask = 0;
    sawConfigureBadMatch = 0;
    reparentInputOnlyResult = !Success;
    sawReparentInputOnlyBadMatch = 0;
    sawReconfigureBadValue = 0;
    sawIconifyBadValue = 0;
    sawWithdrawBadValue = 0;
    sawSetFontPathBadValue = 0;
    sawPointerMapLengthBadValue = 0;
    sawPointerMapDuplicateBadValue = 0;
    duplicateModifierMapResult = MappingFailed;
    sawModifierMapDuplicateBadValue = 0;
    sawCopyPlaneZeroBadValue = 0;
    sawCopyPlaneMultipleBadValue = 0;
    sawCopyPlaneOutOfRangeBadValue = 0;
    sawDrawGCDepthBadMatch = 0;
    sawCopyPlaneGCDepthBadMatch = 0;
    sawPutImageGCDepthBadMatch = 0;
    sawQueryTextExtentsBadFont = 0;
    sawQueryTextExtents16BadFont = 0;
    sawStoreBufferNoError = 0;
    sawFetchBufferNoError = 0;
    validRootPixmapResultSum = Success;
    rootPixmapErrorCount = 0;
    sawGetSubImageBadMatch = 0;
    warpPointerZeroWidthX = -1;
    warpPointerZeroWidthY = -1;
    warpPointerZeroHeightX = -1;
    warpPointerZeroHeightY = -1;

    oldHandler = XSetErrorHandler(BrowserTestXErrorHandler);
    createPixmapResult = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, 1, 1, 1);
    invalidCreatePixmapWidthResult = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 0, 1,
	    (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)));
    invalidCreatePixmapHeightResult = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 1, 0,
	    (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)));
    invalidCreatePixmapSizeResult = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, (unsigned int)USHRT_MAX + 1U,
	    1, (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)));
    invalidCreatePixmapDepthResult = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 1, 1,
	    (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)) + 1U);
    freePixmapResult = XFreePixmap(&x11wasm_browserDisplay.display,
	    (Pixmap)invalidWindow);
    createGCResult = XCreateGC(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, 0, NULL);
    getImageResult = XGetImage(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, 0, 0, 1, 1, AllPlanes, ZPixmap);
    invalidFormatGetImageResult = XGetImage(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 0, 0, 1, 1, AllPlanes, 99);
    xyBitmapGetImageResult = XGetImage(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 0, 0, 1, 1, AllPlanes,
	    XYBitmap);
    oversizeGetImageResult = XGetImage(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 0, 0,
	    (unsigned int)USHRT_MAX + 1U, 1, AllPlanes, ZPixmap);
    outOfBoundsGetImageResult = XGetImage(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, -1, 0, 1, 1, AllPlanes,
	    ZPixmap);
    getSubImageDepthMismatchResult = XGetSubImage(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 0, 0, 1, 1, AllPlanes,
	    ZPixmap, &depthMismatchSubImage, 0, 0);
    sawGetSubImageBadMatch = (x11wasm_browserTestLastErrorCode == BadMatch)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_GET_IMAGE)
	    && (x11wasm_browserTestLastResourceId == (XID)x11wasm_browserDisplay.rootWindow);
    putImageResult = XPutImage(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, NULL, 0, 0, 0, 0, 1, 1);
    invalidFormatPutImageResult = XPutImage(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, &invalidFormatPutImage,
	    0, 0, 0, 0, 1, 1);
    putImageResult += XPutImage(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, &depthMismatchPutImage,
	    0, 0, 0, 0, (unsigned int)USHRT_MAX + 1U, 1);
    copyAreaSourceResult = XCopyArea(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, (Drawable)x11wasm_browserDisplay.rootWindow,
	    NULL, 0, 0, 1, 1, 0, 0);
    copyAreaTargetResult = XCopyArea(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, (Drawable)invalidWindow,
	    NULL, 0, 0, 1, 1, 0, 0);
    copyAreaSizeResult = XCopyArea(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, 0, 0,
	    (unsigned int)USHRT_MAX + 1U, 1, 0, 0);
    copyPlaneSourceResult = XCopyPlane(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, (Drawable)x11wasm_browserDisplay.rootWindow,
	    NULL, 0, 0, 1, 1, 0, 0, 1);
    copyPlaneTargetResult = XCopyPlane(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, (Drawable)invalidWindow,
	    NULL, 0, 0, 1, 1, 0, 0, 1);
    copyPlaneSizeResult = XCopyPlane(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, 0, 0, 1,
	    (unsigned int)USHRT_MAX + 1U, 0, 0, 1);
    copyPlaneZeroPlaneResult = XCopyPlane(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, 0, 0, 1, 1, 0, 0, 0UL);
    sawCopyPlaneZeroBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_COPY_PLANE)
	    && (x11wasm_browserTestLastResourceId == (XID)0UL);
    copyPlaneMultiplePlaneResult = XCopyPlane(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, 0, 0, 1, 1, 0, 0, 3UL);
    sawCopyPlaneMultipleBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_COPY_PLANE)
	    && (x11wasm_browserTestLastResourceId == (XID)3UL);
    copyPlaneOutOfRangePlaneResult = XCopyPlane(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, 0, 0, 1, 1, 0, 0,
	    invalidCopyPlaneOutOfRange);
    sawCopyPlaneOutOfRangeBadValue =
	    (x11wasm_browserTestLastErrorCode == BadValue)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_COPY_PLANE)
	    && (x11wasm_browserTestLastResourceId == (XID)invalidCopyPlaneOutOfRange);
    drawResultSum = XDrawPoint(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, 0, 0);
    drawResultSum += XDrawLine(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, 0, 0, 1, 1);
    drawResultSum += XDrawSegments(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, &segment, 1);
    drawResultSum += XDrawRectangle(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, 0, 0, 1, 1);
    drawResultSum += XDrawArc(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, 0, 0, 1, 1, 0, 360 * 64);
    drawResultSum += XFillPolygon(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, points, 3, Convex,
	    CoordModeOrigin);
    drawResultSum += XFillRectangle(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, 0, 0, 1, 1);
    drawResultSum += XFillArc(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, 0, 0, 1, 1, 0, 360 * 64);
    drawResultSum += XDrawString(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, 0, 0, "x", 1);
    drawResultSum += XDrawString16(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, 0, 0, text16, 1);
    memset(textItems, 0, sizeof(textItems));
    textItems[0].chars = (char *)"x";
    textItems[0].nchars = 1;
    memset(textItems16, 0, sizeof(textItems16));
    textItems16[0].chars = text16;
    textItems16[0].nchars = 1;
    drawResultSum += XDrawText(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, 0, 0, textItems, 1);
    drawResultSum += XDrawText16(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, 0, 0, textItems16, 1);
    drawResultSum += XDrawImageString(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, 0, 0, "x", 1);
    drawResultSum += XDrawImageString16(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, NULL, 0, 0, text16, 1);
    queryTextExtentsResultSum = XQueryTextExtents(&x11wasm_browserDisplay.display,
	    (XID)x11wasm_browserDisplay.rootWindow, "x", 1, NULL, NULL, NULL, NULL);
    sawQueryTextExtentsBadFont =
	    (x11wasm_browserTestLastErrorCode == BadFont)
	    && (x11wasm_browserTestLastRequestCode
		    == X11_WASM_XREQ_QUERY_TEXT_EXTENTS)
	    && (x11wasm_browserTestLastResourceId
		    == (XID)x11wasm_browserDisplay.rootWindow);
    queryTextExtentsResultSum += XQueryTextExtents16(
	    &x11wasm_browserDisplay.display, (XID)invalidWindow, text16, 1, NULL,
	    NULL, NULL, NULL);
    sawQueryTextExtents16BadFont =
	    (x11wasm_browserTestLastErrorCode == BadFont)
	    && (x11wasm_browserTestLastRequestCode
		    == X11_WASM_XREQ_QUERY_TEXT_EXTENTS)
	    && (x11wasm_browserTestLastResourceId == (XID)invalidWindow);
    drawValueValidationResultSum = XDrawLines(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, points, 2,
	    CoordModePrevious + 1);
    drawValueValidationResultSum += XDrawPoints(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, points, 1,
	    CoordModePrevious + 1);
    drawValueValidationResultSum += XFillPolygon(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, points, 3, Convex + 1,
	    CoordModeOrigin);
    drawValueValidationResultSum += XFillPolygon(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, points, 3, Convex,
	    CoordModePrevious + 1);
    drawValueValidationResultSum += XDrawRectangle(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, 0, 0,
	    (unsigned int)USHRT_MAX + 1U, 1);
    drawValueValidationResultSum += XDrawArc(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, 0, 0,
	    (unsigned int)USHRT_MAX + 1U, 1, 0, 360 * 64);
    drawValueValidationResultSum += XFillRectangle(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, 0, 0, 1,
	    (unsigned int)USHRT_MAX + 1U);
    drawValueValidationResultSum += XFillArc(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, NULL, 0, 0, 1,
	    (unsigned int)USHRT_MAX + 1U, 0, 360 * 64);
    nextTemporaryGContext = (GContext)x11wasm_browserDisplay.nextXId;
    temporaryGC = XCreateGC(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 0, NULL);
    temporaryGContext = XGContextFromGC(temporaryGC);
    freeTemporaryGCResult = (temporaryGC != NULL)
	    ? XFreeGC(&x11wasm_browserDisplay.display, temporaryGC) : !Success;
    gcResultSum = XChangeGC(&x11wasm_browserDisplay.display, NULL,
	    GCForeground, &gcValues);
    gcResultSum += XCopyGC(&x11wasm_browserDisplay.display, NULL, GCForeground,
	    defaultGC);
    gcResultSum += XCopyGC(&x11wasm_browserDisplay.display, defaultGC, GCForeground,
	    NULL);
    gcResultSum += XSetForeground(&x11wasm_browserDisplay.display, NULL, 1);
    gcResultSum += XSetDashes(&x11wasm_browserDisplay.display, NULL, 0, "\1", 1);
    gcResultSum += XSetClipRectangles(&x11wasm_browserDisplay.display, NULL, 0, 0,
	    &clipRect, 1, Unsorted);
    gcResultSum += XSetRegion(&x11wasm_browserDisplay.display, NULL, NULL);
    gcResultSum += XFreeGC(&x11wasm_browserDisplay.display, NULL);
    gcResultSum += XSetForeground(&x11wasm_browserDisplay.display, temporaryGC, 1);
    getGCValuesInvalidResult = XGetGCValues(&x11wasm_browserDisplay.display, NULL,
	    GCForeground, &gcValues);
    validFont = XLoadFont(&x11wasm_browserDisplay.display, "fixed");
    validCursor = XCreateGlyphCursor(&x11wasm_browserDisplay.display, validFont,
	    None, XC_left_ptr, 0, NULL, NULL);
    colorPixmap = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 1, 1,
	    (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)));
    invalidPixmapCursorResult = XCreatePixmapCursor(&x11wasm_browserDisplay.display,
	    (Pixmap)invalidWindow, None, NULL, NULL, 0, 0);
    badMatchCursorResult = XCreatePixmapCursor(&x11wasm_browserDisplay.display,
	    colorPixmap, None, NULL, NULL, 0, 0);
    invalidGlyphFontCursorResult = XCreateGlyphCursor(&x11wasm_browserDisplay.display,
	    (Font)invalidWindow, None, XC_left_ptr, 0, NULL, NULL);
    invalidGlyphValueCursorResult = XCreateGlyphCursor(&x11wasm_browserDisplay.display,
	    validFont, None, 256, 0, NULL, NULL);
    cursorResultSum = XDefineCursor(&x11wasm_browserDisplay.display, invalidWindow,
	    validCursor);
    cursorResultSum += XDefineCursor(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, (Cursor)invalidWindow);
    cursorResultSum += XFreeCursor(&x11wasm_browserDisplay.display,
	    (Cursor)invalidWindow);
    cursorResultSum += XRecolorCursor(&x11wasm_browserDisplay.display,
	    (Cursor)invalidWindow, NULL, NULL);
    sawRecolorCursorBadCursor = (x11wasm_browserTestLastErrorCode == BadCursor)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_RECOLOR_CURSOR)
	    && (x11wasm_browserTestLastResourceId == (XID)invalidWindow);
    cursorResultSum += XUnloadFont(&x11wasm_browserDisplay.display,
	    (Font)invalidWindow);
    invalidSetFontPathResult = XSetFontPath(&x11wasm_browserDisplay.display, NULL,
	    -1);
    sawSetFontPathBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_SET_FONT_PATH);
    depthOnePixmap = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 1, 1, 1);
    validColormap = XCreateColormap(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), AllocNone);
    gcValues.tile = (Pixmap)invalidWindow;
    createInvalidValueGCResult = XCreateGC(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, GCTile, &gcValues);
    createInvalidMaskGCResult = XCreateGC(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, invalidGCMask, &gcValues);
    referenceGC = XCreateGC(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 0, NULL);
    copyAreaDepthMismatchResult = XCopyArea(&x11wasm_browserDisplay.display,
	    (Drawable)depthOnePixmap, (Drawable)x11wasm_browserDisplay.rootWindow,
	    referenceGC, 0, 0, 1, 1, 0, 0);
    depthOneGC = XCreateGC(&x11wasm_browserDisplay.display,
	    (Drawable)depthOnePixmap, 0, NULL);
    drawGCDepthMismatchResult = XDrawPoint(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, depthOneGC, 0, 0);
    sawDrawGCDepthBadMatch = (x11wasm_browserTestLastErrorCode == BadMatch)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_POLY_POINT)
	    && (x11wasm_browserTestLastResourceId == (XID)x11wasm_browserDisplay.rootWindow);
    copyPlaneGCDepthMismatchResult = XCopyPlane(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow,
	    (Drawable)x11wasm_browserDisplay.rootWindow, depthOneGC, 0, 0, 1, 1, 0, 0,
	    1UL);
    sawCopyPlaneGCDepthBadMatch = (x11wasm_browserTestLastErrorCode == BadMatch)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_COPY_PLANE)
	    && (x11wasm_browserTestLastResourceId == (XID)x11wasm_browserDisplay.rootWindow);
    putImageGCDepthMismatchResult = XPutImage(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, depthOneGC,
	    &depthMismatchPutImage, 0, 0, 0, 0, 1, 1);
    sawPutImageGCDepthBadMatch = (x11wasm_browserTestLastErrorCode == BadMatch)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_PUT_IMAGE)
	    && (x11wasm_browserTestLastResourceId == (XID)x11wasm_browserDisplay.rootWindow);
    depthMismatchPutImageResult = XPutImage(&x11wasm_browserDisplay.display,
	    depthOnePixmap, depthOneGC, &depthMismatchPutImage,
	    0, 0, 0, 0, 1, 1);
    gcValues.font = (Font)invalidWindow;
    gcReferenceResultSum = XChangeGC(&x11wasm_browserDisplay.display, referenceGC,
	    GCFont, &gcValues);
    gcReferenceResultSum += XChangeGC(&x11wasm_browserDisplay.display, referenceGC,
	    invalidGCMask, &gcValues);
    gcValues.font = validFont;
    gcReferenceResultSum += XChangeGC(&x11wasm_browserDisplay.display, referenceGC,
	    GCFont, &gcValues);
    gcValues.tile = (Pixmap)invalidWindow;
    gcReferenceResultSum += XChangeGC(&x11wasm_browserDisplay.display, referenceGC,
	    GCTile, &gcValues);
    gcValues.tile = depthOnePixmap;
    gcReferenceResultSum += XChangeGC(&x11wasm_browserDisplay.display, referenceGC,
	    GCTile, &gcValues);
    gcReferenceResultSum += XSetTile(&x11wasm_browserDisplay.display, referenceGC,
	    (Pixmap)invalidWindow);
    gcReferenceResultSum += XSetStipple(&x11wasm_browserDisplay.display,
	    referenceGC, colorPixmap);
    gcReferenceResultSum += XSetClipMask(&x11wasm_browserDisplay.display,
	    referenceGC, colorPixmap);
    gcReferenceResultSum += XSetFont(&x11wasm_browserDisplay.display, referenceGC,
	    (Font)invalidWindow);
    gcReferenceResultSum += XCopyGC(&x11wasm_browserDisplay.display, referenceGC,
	    invalidGCMask, referenceGC);
    gcReferenceResultSum += XCopyGC(&x11wasm_browserDisplay.display, referenceGC,
	    GCForeground, depthOneGC);
    gcValues.function = GXset + 1;
    gcReferenceResultSum += XChangeGC(&x11wasm_browserDisplay.display, referenceGC,
	    GCFunction, &gcValues);
    gcValues.line_width = (int)USHRT_MAX + 1;
    gcReferenceResultSum += XChangeGC(&x11wasm_browserDisplay.display, referenceGC,
	    GCLineWidth, &gcValues);
    gcValues.line_style = LineDoubleDash + 1;
    gcReferenceResultSum += XChangeGC(&x11wasm_browserDisplay.display, referenceGC,
	    GCLineStyle, &gcValues);
    gcValues.graphics_exposures = 2;
    gcReferenceResultSum += XChangeGC(&x11wasm_browserDisplay.display, referenceGC,
	    GCGraphicsExposures, &gcValues);
    gcValues.dash_offset = -1;
    gcReferenceResultSum += XChangeGC(&x11wasm_browserDisplay.display, referenceGC,
	    GCDashOffset, &gcValues);
    gcValues.dashes = 0;
    gcReferenceResultSum += XChangeGC(&x11wasm_browserDisplay.display, referenceGC,
	    GCDashList, &gcValues);
    gcReferenceResultSum += XSetFunction(&x11wasm_browserDisplay.display,
	    referenceGC, GXset + 1);
    gcReferenceResultSum += XSetState(&x11wasm_browserDisplay.display, referenceGC,
	    1, 0, GXset + 1, AllPlanes);
    gcReferenceResultSum += XSetGraphicsExposures(&x11wasm_browserDisplay.display,
	    referenceGC, 2);
    gcReferenceResultSum += XSetSubwindowMode(&x11wasm_browserDisplay.display,
	    referenceGC, IncludeInferiors + 1);
    gcReferenceResultSum += XSetFillStyle(&x11wasm_browserDisplay.display,
	    referenceGC, FillOpaqueStippled + 1);
    gcReferenceResultSum += XSetFillRule(&x11wasm_browserDisplay.display,
	    referenceGC, WindingRule + 1);
    gcReferenceResultSum += XSetArcMode(&x11wasm_browserDisplay.display,
	    referenceGC, ArcPieSlice + 1);
    gcReferenceResultSum += XSetLineAttributes(&x11wasm_browserDisplay.display,
	    referenceGC, (unsigned int)USHRT_MAX + 1U, LineSolid, CapButt,
	    JoinMiter);
    gcReferenceResultSum += XSetLineAttributes(&x11wasm_browserDisplay.display,
	    referenceGC, 1, LineDoubleDash + 1, CapButt, JoinMiter);
    gcReferenceResultSum += XSetDashes(&x11wasm_browserDisplay.display, referenceGC,
	    (int)USHRT_MAX + 1, "\1", 1);
    gcReferenceResultSum += XSetDashes(&x11wasm_browserDisplay.display, referenceGC,
	    0, NULL, 0);
    gcReferenceResultSum += XSetDashes(&x11wasm_browserDisplay.display, referenceGC,
	    0, zeroDash, 1);
    gcReferenceResultSum += XSetClipRectangles(&x11wasm_browserDisplay.display,
	    referenceGC, 0, 0, &clipRect, 1, YXBanded + 1);
    gcReferenceResultSum += XSetClipRectangles(&x11wasm_browserDisplay.display,
	    referenceGC, 0, 0, &clipRect, -1, Unsorted);
    gcReferenceResultSum += XSetClipRectangles(&x11wasm_browserDisplay.display,
	    referenceGC, 0, 0, NULL, 1, Unsorted);
    invalidDrawGCResultSum = XDrawPoint(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, invalidGC, 0, 0);
    invalidDrawGCResultSum += XCopyArea(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow,
	    (Drawable)x11wasm_browserDisplay.rootWindow, invalidGC, 0, 0, 1, 1, 0, 0);
    invalidDrawGCResultSum += XPutImage(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, invalidGC, NULL,
	    0, 0, 0, 0, 1, 1);
    invalidDrawGCResultSum += XDrawString(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, invalidGC, 0, 0, "x", 1);
    invalidDrawGCResultSum += XDrawImageString(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, invalidGC, 0, 0, "x", 1);
    invalidDrawGCResultSum += XDrawImageString16(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, invalidGC, 0, 0, text16, 1);
    invalidCreateWindowResult = XCreateWindow(&x11wasm_browserDisplay.display,
	    invalidWindow, 0, 0, 1, 1, 0, CopyFromParent, InputOutput,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 0, NULL);
    invalidCreateSizeResult = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 0, 1, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 0, NULL);
    invalidCreateLargeWindowResult = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, (unsigned int)USHRT_MAX + 1U, 1,
	    0, CopyFromParent, InputOutput,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 0, NULL);
    invalidCreateSimpleWindowResult = XCreateSimpleWindow(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, 0, 0, 1, 0,
	    0, 0, 0);
    mismatchedVisual = *DefaultVisual(&x11wasm_browserDisplay.display,
	    DefaultScreen(&x11wasm_browserDisplay.display));
    mismatchedVisual.visualid++;
    invalidCreateDepthWindowResult = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 1, 1, 0,
	    DefaultDepth(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)) + 1,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 0, NULL);
    invalidCreateVisualWindowResult = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 1, 1, 0, CopyFromParent,
	    InputOutput, &mismatchedVisual, 0, NULL);
    inputOnlyParentWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 1, 1, 0, CopyFromParent,
	    InputOnly, (Visual *)CopyFromParent, 0, NULL);
    invalidCreateParentClassWindowResult = XCreateWindow(
	    &x11wasm_browserDisplay.display, inputOnlyParentWindow, 0, 0, 1, 1, 0,
	    CopyFromParent, InputOutput, DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 0, NULL);
    invalidCreateAttributeMaskWindowResult = XCreateWindow(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, 0, 0, 1, 1,
	    0, CopyFromParent, InputOutput,
	    DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)),
	    invalidWindowAttributeMask, NULL);
    invalidCreateColormapResult = XCreateColormap(&x11wasm_browserDisplay.display,
	    invalidWindow, DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), AllocNone);
    invalidVisualColormapResult = XCreateColormap(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, &mismatchedVisual, AllocNone);
    invalidFreeColormapResult = XFreeColormap(&x11wasm_browserDisplay.display,
	    (Colormap)invalidWindow);
    invalidAllocColorResult = XAllocColor(&x11wasm_browserDisplay.display,
	    (Colormap)invalidWindow, &color);
    invalidAllocNamedColorResult = XAllocNamedColor(&x11wasm_browserDisplay.display,
	    (Colormap)invalidWindow, "red", &screenColor, &exactColor);
    invalidAllocColorCellsResult = XAllocColorCells(&x11wasm_browserDisplay.display,
	    validColormap, False, colorPlaneMasks, 0, colorPlanePixels, 0);
    invalidAllocColorPlanesResult = XAllocColorPlanes(&x11wasm_browserDisplay.display,
	    validColormap, False, colorPlanePixels, 0, 0, 0, 0,
	    &colorPlaneRedMask, &colorPlaneGreenMask, &colorPlaneBlueMask);
    invalidLookupColorResult = XLookupColor(&x11wasm_browserDisplay.display,
	    (Colormap)invalidWindow, "red", &exactColor, &screenColor);
    invalidQueryColorResult = XQueryColor(&x11wasm_browserDisplay.display,
	    (Colormap)invalidWindow, &color);
    invalidQueryColorsResultSum = XQueryColors(&x11wasm_browserDisplay.display,
	    validColormap, NULL, -1);
    invalidQueryColorsResultSum += XQueryColors(&x11wasm_browserDisplay.display,
	    validColormap, NULL, 1);
    invalidFreeColorsResult = XFreeColors(&x11wasm_browserDisplay.display,
	    (Colormap)invalidWindow, &colorPixel, 1, 0);
    invalidFreeColorsListResultSum = XFreeColors(&x11wasm_browserDisplay.display,
	    validColormap, NULL, -1, 0);
    invalidFreeColorsListResultSum += XFreeColors(&x11wasm_browserDisplay.display,
	    validColormap, NULL, 1, 0);
    rootPixmapErrorCount = x11wasm_browserTestXErrorCount;
    validRootPixmapResultSum +=
	    XSetWindowBackgroundPixmap(&x11wasm_browserDisplay.display,
		    x11wasm_browserDisplay.rootWindow, (Pixmap)ParentRelative);
    validRootPixmapResultSum +=
	    XSetWindowBackgroundPixmap(&x11wasm_browserDisplay.display,
		    x11wasm_browserDisplay.rootWindow, None);
    attributes.background_pixmap = (Pixmap)ParentRelative;
    validRootPixmapResultSum += XChangeWindowAttributes(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, CWBackPixmap,
	    &attributes);
    attributes.background_pixmap = None;
    validRootPixmapResultSum += XChangeWindowAttributes(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, CWBackPixmap,
	    &attributes);
    validRootPixmapResultSum +=
	    XSetWindowBorderPixmap(&x11wasm_browserDisplay.display,
		    x11wasm_browserDisplay.rootWindow, (Pixmap)CopyFromParent);
    attributes.border_pixmap = (Pixmap)CopyFromParent;
    validRootPixmapResultSum += XChangeWindowAttributes(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, CWBorderPixmap,
	    &attributes);
    rootPixmapErrorCount = x11wasm_browserTestXErrorCount - rootPixmapErrorCount;
    invalidWindowAttributeResultSum =
	    XSetWindowBackgroundPixmap(&x11wasm_browserDisplay.display,
		    x11wasm_browserDisplay.rootWindow, (Pixmap)invalidWindow);
    invalidWindowAttributeResultSum +=
	    XSetWindowBackgroundPixmap(&x11wasm_browserDisplay.display,
		    x11wasm_browserDisplay.rootWindow, depthOnePixmap);
    invalidWindowAttributeResultSum += XSetWindowColormap(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    (Colormap)invalidWindow);
    attributes.cursor = (Cursor)invalidWindow;
    invalidWindowAttributeResultSum += XChangeWindowAttributes(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, CWCursor,
	    &attributes);
    attributes.bit_gravity = StaticGravity + 1;
    invalidWindowAttributeResultSum += XChangeWindowAttributes(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, CWBitGravity,
	    &attributes);
    attributes.win_gravity = StaticGravity + 1;
    invalidWindowAttributeResultSum += XChangeWindowAttributes(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, CWWinGravity,
	    &attributes);
    attributes.backing_store = Always + 1;
    invalidWindowAttributeResultSum += XChangeWindowAttributes(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, CWBackingStore,
	    &attributes);
    attributes.override_redirect = 2;
    invalidWindowAttributeResultSum += XChangeWindowAttributes(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    CWOverrideRedirect, &attributes);
    attributes.save_under = 2;
    invalidWindowAttributeResultSum += XChangeWindowAttributes(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, CWSaveUnder,
	    &attributes);
    attributes.event_mask = OwnerGrabButtonMask << 1;
    invalidWindowAttributeResultSum += XChangeWindowAttributes(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, CWEventMask,
	    &attributes);
    attributes.do_not_propagate_mask = ExposureMask;
    invalidWindowAttributeResultSum += XChangeWindowAttributes(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    CWDontPropagate, &attributes);
    invalidWindowAttributeResultSum += XChangeWindowAttributes(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    invalidWindowAttributeMask, NULL);
    invalidWindowAttributeResultSum += XSelectInput(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    OwnerGrabButtonMask << 1);
    configureWindow = XCreateWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 16, 12, 0, CopyFromParent,
	    InputOutput, DefaultVisual(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)), 0, NULL);
    configureValidationResultSum = (configureWindow != None)
	    ? Success : !Success;
    if (configureWindow != None) {
	changes.width = 0;
	configureValidationResultSum += XConfigureWindow(&x11wasm_browserDisplay.display,
		configureWindow, CWWidth, &changes);
	changes.width = (int)USHRT_MAX + 1;
	configureValidationResultSum += XConfigureWindow(&x11wasm_browserDisplay.display,
		configureWindow, CWWidth, &changes);
	changes.width = 16;
	changes.height = 0;
	configureValidationResultSum += XConfigureWindow(&x11wasm_browserDisplay.display,
		configureWindow, CWHeight, &changes);
	changes.height = 12;
	changes.border_width = -1;
	configureValidationResultSum += XConfigureWindow(&x11wasm_browserDisplay.display,
		configureWindow, CWBorderWidth, &changes);
	changes.border_width = (int)USHRT_MAX + 1;
	configureValidationResultSum += XConfigureWindow(&x11wasm_browserDisplay.display,
		configureWindow, CWBorderWidth, &changes);
	changes.border_width = 0;
	changes.stack_mode = Opposite + 1;
	configureValidationResultSum += XConfigureWindow(&x11wasm_browserDisplay.display,
		configureWindow, CWStackMode, &changes);
	configureValidationResultSum += XConfigureWindow(&x11wasm_browserDisplay.display,
		configureWindow, (unsigned int)(1U << 30), &changes);
	changes.sibling = invalidWindow;
	configureValidationResultSum += XConfigureWindow(&x11wasm_browserDisplay.display,
		configureWindow, CWSibling, &changes);
	changes.sibling = configureWindow;
	configureValidationResultSum += XConfigureWindow(&x11wasm_browserDisplay.display,
		configureWindow, CWSibling, &changes);
	sawConfigureBadMatch = (x11wasm_browserTestLastErrorCode == BadMatch)
		&& (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_CONFIGURE_WINDOW)
		&& (x11wasm_browserTestLastResourceId == (XID)configureWindow);
	changes.x = 3;
	changes.y = 5;
	reconfigureValidResult = XReconfigureWMWindow(&x11wasm_browserDisplay.display,
		configureWindow, DefaultScreen(&x11wasm_browserDisplay.display),
		CWX | CWY, &changes);
	reconfigureInvalidScreenResult = XReconfigureWMWindow(
		&x11wasm_browserDisplay.display, configureWindow,
		ScreenCount(&x11wasm_browserDisplay.display), CWX, &changes);
	sawReconfigureBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
		&& (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_CONFIGURE_WINDOW)
		&& (x11wasm_browserTestLastResourceId
			== (XID)ScreenCount(&x11wasm_browserDisplay.display));
	iconifyValidResult = XIconifyWindow(&x11wasm_browserDisplay.display,
		configureWindow, DefaultScreen(&x11wasm_browserDisplay.display));
	iconifyInvalidScreenResult = XIconifyWindow(&x11wasm_browserDisplay.display,
		configureWindow, ScreenCount(&x11wasm_browserDisplay.display));
	sawIconifyBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
		&& (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_UNMAP_WINDOW)
		&& (x11wasm_browserTestLastResourceId
			== (XID)ScreenCount(&x11wasm_browserDisplay.display));
	withdrawValidResult = XWithdrawWindow(&x11wasm_browserDisplay.display,
		configureWindow, DefaultScreen(&x11wasm_browserDisplay.display));
	withdrawInvalidScreenResult = XWithdrawWindow(&x11wasm_browserDisplay.display,
		configureWindow, ScreenCount(&x11wasm_browserDisplay.display));
	sawWithdrawBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
		&& (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_UNMAP_WINDOW)
		&& (x11wasm_browserTestLastResourceId
			== (XID)ScreenCount(&x11wasm_browserDisplay.display));
	unviewableGetImageResult = XGetImage(&x11wasm_browserDisplay.display,
		(Drawable)configureWindow, 0, 0, 1, 1, AllPlanes,
		ZPixmap);
	reparentInputOnlyResult = XReparentWindow(&x11wasm_browserDisplay.display,
		configureWindow, inputOnlyParentWindow, 0, 0);
	sawReparentInputOnlyBadMatch = (x11wasm_browserTestLastErrorCode == BadMatch)
		&& (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_REPARENT_WINDOW)
		&& (x11wasm_browserTestLastResourceId == (XID)inputOnlyParentWindow);
    } else {
	reconfigureValidResult = False;
	reconfigureInvalidScreenResult = True;
	iconifyValidResult = False;
	iconifyInvalidScreenResult = True;
	withdrawValidResult = False;
	withdrawInvalidScreenResult = True;
    }
    (void)XGetInputFocus(&x11wasm_browserDisplay.display, &focusBeforeValidation,
	    &revertBeforeValidation);
    focusValidationResultSum = XSetInputFocus(&x11wasm_browserDisplay.display,
	    invalidWindow, RevertToParent, CurrentTime);
    focusValidationResultSum += XSetInputFocus(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, RevertToParent + 1, CurrentTime);
    focusValidationResultSum += XSetInputFocus(&x11wasm_browserDisplay.display,
	    configureWindow, RevertToParent, CurrentTime);
    (void)XGetInputFocus(&x11wasm_browserDisplay.display, &focusAfterValidation,
	    &revertAfterValidation);
    grabKeyboardModeResult = XGrabKeyboard(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, False, GrabModeAsync + 1,
	    GrabModeAsync, CurrentTime);
    grabKeyboardOwnerEventsResult = XGrabKeyboard(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 2, GrabModeAsync, GrabModeAsync,
	    CurrentTime);
    grabKeyboardWindowResult = XGrabKeyboard(&x11wasm_browserDisplay.display,
	    invalidWindow, False, GrabModeAsync, GrabModeAsync,
	    CurrentTime);
    grabPointerModeResult = XGrabPointer(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, False, 0, GrabModeAsync + 1,
	    GrabModeAsync, None, None, CurrentTime);
    grabPointerOwnerEventsResult = XGrabPointer(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 2, 0, GrabModeAsync, GrabModeAsync,
	    None, None, CurrentTime);
    grabPointerEventMaskResult = XGrabPointer(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, False, ExposureMask, GrabModeAsync,
	    GrabModeAsync, None, None, CurrentTime);
    grabPointerWindowResult = XGrabPointer(&x11wasm_browserDisplay.display,
	    invalidWindow, False, 0, GrabModeAsync, GrabModeAsync,
	    None, None, CurrentTime);
    grabPointerConfineResult = XGrabPointer(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, False, 0, GrabModeAsync, GrabModeAsync,
	    invalidWindow, None, CurrentTime);
    grabPointerCursorResult = XGrabPointer(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, False, 0, GrabModeAsync, GrabModeAsync,
	    None, (Cursor)invalidWindow, CurrentTime);
    passiveGrabValidationResultSum = XGrabButton(&x11wasm_browserDisplay.display,
	    256U, 0, x11wasm_browserDisplay.rootWindow, False, 0, GrabModeAsync,
	    GrabModeAsync, None, None);
    sawGrabButtonBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_GRAB_BUTTON)
	    && (x11wasm_browserTestLastResourceId == (XID)256U);
    passiveGrabValidationResultSum += XGrabButton(&x11wasm_browserDisplay.display,
	    Button1, 0, invalidWindow, False, 0, GrabModeAsync,
	    GrabModeAsync, None, None);
    sawGrabButtonBadWindow = (x11wasm_browserTestLastErrorCode == BadWindow)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_GRAB_BUTTON)
	    && (x11wasm_browserTestLastResourceId == (XID)invalidWindow);
    passiveGrabValidationResultSum += XGrabKey(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.display.min_keycode - 1, 0,
	    x11wasm_browserDisplay.rootWindow, False, GrabModeAsync, GrabModeAsync);
    sawGrabKeyBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_GRAB_KEY)
	    && (x11wasm_browserTestLastResourceId
		    == (XID)(x11wasm_browserDisplay.display.min_keycode - 1));
    passiveGrabValidationResultSum += XUngrabKey(&x11wasm_browserDisplay.display,
	    AnyKey, 0, invalidWindow);
    sawUngrabKeyBadWindow = (x11wasm_browserTestLastErrorCode == BadWindow)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_UNGRAB_KEY)
	    && (x11wasm_browserTestLastResourceId == (XID)invalidWindow);
    passiveGrabValidationResultSum += XAllowEvents(&x11wasm_browserDisplay.display,
	    SyncBoth + 1, CurrentTime);
    sawAllowEventsBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_ALLOW_EVENTS)
	    && (x11wasm_browserTestLastResourceId == (XID)(SyncBoth + 1));
    passiveGrabValidationResultSum += XChangeActivePointerGrab(
	    &x11wasm_browserDisplay.display, ExposureMask, None, CurrentTime);
    sawChangeActivePointerGrabBadValue =
	    (x11wasm_browserTestLastErrorCode == BadValue)
	    && (x11wasm_browserTestLastRequestCode
		    == X11_WASM_XREQ_CHANGE_ACTIVE_POINTER_GRAB)
	    && (x11wasm_browserTestLastResourceId == (XID)ExposureMask);
    passiveGrabValidationResultSum += XChangeActivePointerGrab(
	    &x11wasm_browserDisplay.display, 0, (Cursor)invalidWindow, CurrentTime);
    sawChangeActivePointerGrabBadCursor =
	    (x11wasm_browserTestLastErrorCode == BadCursor)
	    && (x11wasm_browserTestLastRequestCode
		    == X11_WASM_XREQ_CHANGE_ACTIVE_POINTER_GRAB)
	    && (x11wasm_browserTestLastResourceId == (XID)invalidWindow);
    invalidPointerMapLengthResult = XSetPointerMapping(&x11wasm_browserDisplay.display,
	    pointerMap, 4);
    sawPointerMapLengthBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
	    && (x11wasm_browserTestLastRequestCode
		    == X11_WASM_XREQ_SET_POINTER_MAPPING)
	    && (x11wasm_browserTestLastResourceId == (XID)4);
    duplicatePointerMapResult = XSetPointerMapping(&x11wasm_browserDisplay.display,
	    duplicatePointerMap, 5);
    sawPointerMapDuplicateBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
	    && (x11wasm_browserTestLastRequestCode
		    == X11_WASM_XREQ_SET_POINTER_MAPPING)
	    && (x11wasm_browserTestLastResourceId == (XID)Button2);
    duplicateModifierMap = XNewModifiermap(1);
    if (duplicateModifierMap != NULL) {
	duplicateModifierMap->modifiermap[ShiftMapIndex] =
		X11_WASM_KEYCODE_SHIFT;
	duplicateModifierMap->modifiermap[ControlMapIndex] =
		X11_WASM_KEYCODE_SHIFT;
	duplicateModifierMapResult = XSetModifierMapping(
		&x11wasm_browserDisplay.display, duplicateModifierMap);
	sawModifierMapDuplicateBadValue =
		(x11wasm_browserTestLastErrorCode == BadValue)
		&& (x11wasm_browserTestLastRequestCode
			== X11_WASM_XREQ_SET_MODIFIER_MAPPING)
		&& (x11wasm_browserTestLastResourceId
			== (XID)X11_WASM_KEYCODE_SHIFT);
	XFreeModifiermap(duplicateModifierMap);
	duplicateModifierMap = NULL;
    }
    bellValidationResult = XBell(&x11wasm_browserDisplay.display, 101);
    (void)XSetScreenSaver(&x11wasm_browserDisplay.display, -2, 30,
	    PreferBlanking, AllowExposures);
    (void)XForceScreenSaver(&x11wasm_browserDisplay.display, ScreenSaverActive + 1);
    if (configureWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, configureWindow);
    }
    if (inputOnlyParentWindow != None) {
	(void)XDestroyWindow(&x11wasm_browserDisplay.display, inputOnlyParentWindow);
    }
    if (validCursor != None) {
	(void)XFreeCursor(&x11wasm_browserDisplay.display, validCursor);
    }
    if (referenceGC != NULL) {
	(void)XFreeGC(&x11wasm_browserDisplay.display, referenceGC);
    }
    if (depthOneGC != NULL) {
	(void)XFreeGC(&x11wasm_browserDisplay.display, depthOneGC);
    }
    if (colorPixmap != None) {
	(void)XFreePixmap(&x11wasm_browserDisplay.display, colorPixmap);
    }
    if (depthOnePixmap != None) {
	(void)XFreePixmap(&x11wasm_browserDisplay.display, depthOnePixmap);
    }
    if (validColormap != None) {
	(void)XFreeColormap(&x11wasm_browserDisplay.display, validColormap);
    }
    if (validFont != None) {
	(void)XUnloadFont(&x11wasm_browserDisplay.display, validFont);
    }
    attributesResult = XGetWindowAttributes(&x11wasm_browserDisplay.display,
	    invalidWindow, &windowAttributes);
    geometryResult = XGetGeometry(&x11wasm_browserDisplay.display,
	    (Drawable)invalidWindow, &root, &x, &y, &width, &height,
	    &borderWidth, &depth);
    sawGeometryBadDrawable = (x11wasm_browserTestLastErrorCode == BadDrawable)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_GET_GEOMETRY)
	    && (x11wasm_browserTestLastResourceId == (XID)invalidWindow);
    translateSourceResult = XTranslateCoordinates(&x11wasm_browserDisplay.display,
	    invalidWindow, x11wasm_browserDisplay.rootWindow, 1, 2, &x, &y, &child);
    translateDestinationResult = XTranslateCoordinates(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, invalidWindow, 1, 2, &x, &y, &child);
    (void)XWarpPointer(&x11wasm_browserDisplay.display, invalidWindow, None,
	    0, 0, 0, 0, 1, 2);
    (void)XWarpPointer(&x11wasm_browserDisplay.display, None, invalidWindow,
	    0, 0, 0, 0, 1, 2);
    warpPointerSizeResult = XWarpPointer(&x11wasm_browserDisplay.display, None, None,
	    0, 0, (unsigned int)USHRT_MAX + 1U, 1, 1, 2);
    sawWarpPointerBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_WARP_POINTER);
    BrowserUpdatePointerState(x11wasm_browserDisplay.rootWindow, 4, 4, 0);
    (void)XWarpPointer(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    None, 10, 0, 0, 0, 100, 0);
    (void)XQueryPointer(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    &root, &child, &warpPointerZeroWidthX, &warpPointerZeroWidthY,
	    &x, &y, NULL);
    BrowserUpdatePointerState(x11wasm_browserDisplay.rootWindow, 4, 4, 0);
    (void)XWarpPointer(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    None, 0, 10, 0, 0, 0, 100);
    (void)XQueryPointer(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    &root, &child, &warpPointerZeroHeightX,
	    &warpPointerZeroHeightY, &x, &y, NULL);
    queryPointerResult = XQueryPointer(&x11wasm_browserDisplay.display,
	    invalidWindow, &root, &child, &x, &y, &x, &y, NULL);
    clearAreaExposuresResult = XClearArea(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0, 1, 1, 2);
    clearAreaSizeResult = XClearArea(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 0, 0,
	    (unsigned int)USHRT_MAX + 1U, 1, False);
    sawClearAreaBadValue = (x11wasm_browserTestLastErrorCode == BadValue)
	    && (x11wasm_browserTestLastRequestCode == X11_WASM_XREQ_CLEAR_AREA);
    event.type = LASTEvent + 1;
    invalidSendEventTypeResult = XSendEvent(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, False, KeyPressMask, &event);
    event.type = KeyPress;
    sendEventPropagateResult = XSendEvent(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, 2, KeyPressMask, &event);
    sendEventResult = XSendEvent(&x11wasm_browserDisplay.display, invalidWindow,
	    False, KeyPressMask, &event);
    invalidInternAtomResult = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_INVALID_BOOL_ATOM", 2);
    validSelection = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_TEST_SELECTION", False);
    validProperty = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_TEST_PROPERTY", False);
    changePixmapPropertyResult = !Success;
    getPixmapPropertyResult = !BadWindow;
    deletePixmapPropertyResult = !Success;
    queryPixmapResult = !False;
    propertyPixmap = XCreatePixmap(&x11wasm_browserDisplay.display,
	    (Drawable)x11wasm_browserDisplay.rootWindow, 1, 1,
	    (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display,
		    DefaultScreen(&x11wasm_browserDisplay.display)));
    if (propertyPixmap != None) {
	changePixmapPropertyResult = XChangeProperty(&x11wasm_browserDisplay.display,
		(Window)propertyPixmap, validProperty, XA_STRING, 8,
		PropModeReplace, value, 1);
	getPixmapPropertyResult = XGetWindowProperty(&x11wasm_browserDisplay.display,
		(Window)propertyPixmap, validProperty, 0, 1, False,
		AnyPropertyType, NULL, NULL, NULL, NULL, NULL);
	deletePixmapPropertyResult = XDeleteProperty(&x11wasm_browserDisplay.display,
		(Window)propertyPixmap, validProperty);
	queryPixmapResult = XQueryTree(&x11wasm_browserDisplay.display,
		(Window)propertyPixmap, NULL, NULL, NULL, NULL);
	(void)XFreePixmap(&x11wasm_browserDisplay.display, propertyPixmap);
    }
    invalidSelectionOwnerResult = XGetSelectionOwner(&x11wasm_browserDisplay.display,
	    invalidAtom);
    selectionValidationResultSum = XSetSelectionOwner(&x11wasm_browserDisplay.display,
	    invalidAtom, x11wasm_browserDisplay.rootWindow, CurrentTime);
    selectionValidationResultSum += XSetSelectionOwner(&x11wasm_browserDisplay.display,
	    validSelection, invalidWindow, CurrentTime);
    selectionValidationResultSum += XConvertSelection(&x11wasm_browserDisplay.display,
	    invalidAtom, XA_STRING, validProperty, x11wasm_browserDisplay.rootWindow,
	    CurrentTime);
    selectionValidationResultSum += XConvertSelection(&x11wasm_browserDisplay.display,
	    validSelection, invalidAtom, validProperty, x11wasm_browserDisplay.rootWindow,
	    CurrentTime);
    selectionValidationResultSum += XConvertSelection(&x11wasm_browserDisplay.display,
	    validSelection, XA_STRING, invalidAtom, x11wasm_browserDisplay.rootWindow,
	    CurrentTime);
    selectionValidationResultSum += XConvertSelection(&x11wasm_browserDisplay.display,
	    validSelection, XA_STRING, validProperty, invalidWindow,
	    CurrentTime);
    propertyValidationResultSum = XChangeProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, None, XA_STRING, 8, PropModeReplace,
	    value, 1);
    propertyValidationResultSum += XChangeProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, validProperty, invalidAtom, 8,
	    PropModeReplace, value, 1);
    propertyValidationResultSum += XChangeProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, validProperty, XA_STRING, 7,
	    PropModeReplace, value, 1);
    propertyValidationResultSum += XChangeProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, validProperty, XA_STRING, 8, 99,
	    value, 1);
    propertyValidationResultSum += XChangeProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, validProperty, XA_STRING, 32,
	    PropModeReplace, value, INT_MAX);
    propertyValidationResultSum += XChangeProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, validProperty, XA_STRING, 8,
	    PropModeReplace, value, 1);
    propertyValidationResultSum += XChangeProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, validProperty, XA_ATOM, 32,
	    PropModeAppend, (const unsigned char *)&atomPropertyValue, 1);
    largeLengthGetResult = XGetWindowProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, validProperty, 0, LONG_MAX, False,
	    AnyPropertyType, &largeLengthActualType, &largeLengthActualFormat,
	    &largeLengthItemCount, &largeLengthBytesAfter,
	    &largeLengthPropertyData);
    largeLengthGetOk = (largeLengthGetResult == Success)
	    && (largeLengthActualType == XA_STRING)
	    && (largeLengthActualFormat == 8)
	    && (largeLengthItemCount == 1)
	    && (largeLengthBytesAfter == 0)
	    && (largeLengthPropertyData != NULL)
	    && (largeLengthPropertyData[0] == 'x');
    if (largeLengthPropertyData != NULL) {
	XFree(largeLengthPropertyData);
	largeLengthPropertyData = NULL;
    }
    getLargeOffsetResult = XGetWindowProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, validProperty, 1, 1, False,
	    AnyPropertyType, NULL, NULL, NULL, NULL, NULL);
    rotateErrorAtoms[0] = validProperty;
    rotateErrorAtoms[1] = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_MISSING_ROTATE_PROPERTY", False);
    rotateWindowValidationResultSum = XRotateWindowProperties(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    rotateErrorAtoms, 2, 1);
    sawRotateWindowBadMatch = (x11wasm_browserTestLastErrorCode == BadMatch)
	    && (x11wasm_browserTestLastRequestCode
		    == X11_WASM_XREQ_ROTATE_PROPERTIES)
	    && (x11wasm_browserTestLastResourceId == (XID)rotateErrorAtoms[1]);
    rotateErrorAtoms[1] = validProperty;
    rotateWindowValidationResultSum += XRotateWindowProperties(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    rotateErrorAtoms, 2, 1);
    sawRotateWindowDuplicateBadMatch =
	    (x11wasm_browserTestLastErrorCode == BadMatch)
	    && (x11wasm_browserTestLastRequestCode
		    == X11_WASM_XREQ_ROTATE_PROPERTIES)
	    && (x11wasm_browserTestLastResourceId == (XID)validProperty);
    cutBufferErrorCount = x11wasm_browserTestXErrorCount;
    storeBufferValidationResult = XStoreBuffer(&x11wasm_browserDisplay.display,
	    "invalid", 7, 8);
    sawStoreBufferNoError = x11wasm_browserTestXErrorCount == cutBufferErrorCount;
    invalidFetchBuffer = XFetchBuffer(&x11wasm_browserDisplay.display,
	    &invalidFetchBufferLength, 8);
    sawFetchBufferNoError = (invalidFetchBuffer == NULL)
	    && (invalidFetchBufferLength == 0)
	    && (x11wasm_browserTestXErrorCount == cutBufferErrorCount);
    if (invalidFetchBuffer != NULL) {
	XFree(invalidFetchBuffer);
	invalidFetchBuffer = NULL;
    }
    propertyValidationResultSum += XChangeProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, BrowserWmProtocolsAtom(), XA_ATOM, 32,
	    PropModeReplace, (const unsigned char *)&invalidAtom, 1);
    propertyValidationResultSum += XDeleteProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, BrowserWmProtocolsAtom());
    propertyValidationResultSum += XDeleteProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, validProperty);
    propertyValidationResultSum += XDeleteProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, invalidAtom);
    propertyValidationResultSum += XSetIconSizes(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, NULL, -1);
    propertyValidationResultSum += XSetIconSizes(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, NULL, 1);
    propertyValidationResultSum += XSetIconSizes(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, &oversizedIconSize, INT_MAX);
    XSetRGBColormaps(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    NULL, -1, validProperty);
    XSetRGBColormaps(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    NULL, 1, validProperty);
    XSetRGBColormaps(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    &oversizedStandardColormap, INT_MAX, validProperty);
    invalidWMColormapCountResult = XSetWMColormapWindows(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, NULL, -1);
    invalidWMColormapListResult = XSetWMColormapWindows(
	    &x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow, NULL, 1);
    getInvalidAtomResult = XGetWindowProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, invalidAtom, 0, 1, False,
	    AnyPropertyType, NULL, NULL, NULL, NULL, NULL);
    getNegativeOffsetResult = XGetWindowProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, validProperty, -1, 1, False,
	    AnyPropertyType, NULL, NULL, NULL, NULL, NULL);
    getNegativeLengthResult = XGetWindowProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, validProperty, 0, -1, False,
	    AnyPropertyType, NULL, NULL, NULL, NULL, NULL);
    getDeletePropertyResult = XGetWindowProperty(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, validProperty, 0, 1, 2,
	    AnyPropertyType, NULL, NULL, NULL, NULL, NULL);
    invalidAtomName = XGetAtomName(&x11wasm_browserDisplay.display, invalidAtom);
    invalidAtomNamesResult = XGetAtomNames(&x11wasm_browserDisplay.display,
	    invalidAtomList, 2, invalidAtomNames);
    result = XQueryTree(&x11wasm_browserDisplay.display, invalidWindow, NULL, NULL,
	    NULL, NULL);
    (void)XChangeProperty(&x11wasm_browserDisplay.display, invalidWindow, XA_WM_NAME,
	    XA_STRING, 8, PropModeReplace, value, 1);
    getResult = XGetWindowProperty(&x11wasm_browserDisplay.display, invalidWindow,
	    XA_WM_NAME, 0, 1, False, AnyPropertyType, &actualType,
	    &actualFormat, &itemCount, &bytesAfter, &propertyData);
    (void)XDeleteProperty(&x11wasm_browserDisplay.display, invalidWindow, XA_WM_NAME);
    (void)XMapWindow(&x11wasm_browserDisplay.display, invalidWindow);
    (void)XUnmapWindow(&x11wasm_browserDisplay.display, invalidWindow);
    (void)XConfigureWindow(&x11wasm_browserDisplay.display, invalidWindow,
	    CWX | CWY, &changes);
    (void)XChangeWindowAttributes(&x11wasm_browserDisplay.display, invalidWindow,
	    CWEventMask, &attributes);
    (void)XSelectInput(&x11wasm_browserDisplay.display, invalidWindow,
	    ExposureMask);
    (void)XRaiseWindow(&x11wasm_browserDisplay.display, invalidWindow);
    (void)XLowerWindow(&x11wasm_browserDisplay.display, invalidWindow);
    (void)XReparentWindow(&x11wasm_browserDisplay.display,
	    x11wasm_browserDisplay.rootWindow, invalidWindow, 0, 0);
    (void)XReparentWindow(&x11wasm_browserDisplay.display, invalidWindow,
	    x11wasm_browserDisplay.rootWindow, 0, 0);
    (void)XClearArea(&x11wasm_browserDisplay.display, invalidWindow, 0, 0, 1, 1,
	    False);
    (void)XDestroyWindow(&x11wasm_browserDisplay.display, invalidWindow);
    (void)XSetErrorHandler(oldHandler);

    if (result != False) {
	return 0;
    }
    if ((attributesResult != False) || (geometryResult != False)
	    || (translateSourceResult != False)
	    || (translateDestinationResult != False)
	    || (warpPointerSizeResult != Success)
	    || (queryPointerResult != False)
	    || (clearAreaExposuresResult != Success)
	    || (clearAreaSizeResult != Success)
	    || (invalidSendEventTypeResult != True)
	    || (sendEventPropagateResult != True)
	    || (sendEventResult != True)
	    || (invalidInternAtomResult != None)
	    || (validSelection == None)
	    || (invalidSelectionOwnerResult != None)
	    || (selectionValidationResultSum != Success)
	    || (createPixmapResult != None)
	    || (invalidCreatePixmapWidthResult != None)
	    || (invalidCreatePixmapHeightResult != None)
	    || (invalidCreatePixmapSizeResult != None)
	    || (invalidCreatePixmapDepthResult != None)
	    || (freePixmapResult != Success)
	    || (createGCResult != NULL)
	    || (getImageResult != NULL)
	    || (invalidFormatGetImageResult != NULL)
	    || (xyBitmapGetImageResult != NULL)
	    || (oversizeGetImageResult != NULL)
	    || (outOfBoundsGetImageResult != NULL)
	    || (getSubImageDepthMismatchResult != NULL)
	    || !sawGetSubImageBadMatch
	    || (unviewableGetImageResult != NULL)
	    || (putImageResult != Success)
	    || (invalidFormatPutImageResult != Success)
	    || (depthMismatchPutImageResult != Success)
	    || (copyAreaSourceResult != Success)
	    || (copyAreaTargetResult != Success)
	    || (copyAreaSizeResult != Success)
	    || (copyPlaneSourceResult != Success)
	    || (copyPlaneTargetResult != Success)
	    || (copyPlaneSizeResult != Success)
	    || (copyPlaneZeroPlaneResult != Success)
	    || (copyPlaneMultiplePlaneResult != Success)
	    || (copyPlaneOutOfRangePlaneResult != Success)
	    || !sawCopyPlaneZeroBadValue
	    || !sawCopyPlaneMultipleBadValue
	    || !sawCopyPlaneOutOfRangeBadValue
	    || (drawResultSum != Success)
	    || (drawValueValidationResultSum != Success)
	    || (defaultGContext == None)
	    || (XGContextFromGC(NULL) != None)
	    || (XGContextFromGC(invalidGC) != None)
	    || (temporaryGC == NULL)
	    || (temporaryGContext != nextTemporaryGContext)
	    || (temporaryGContext == defaultGContext)
	    || (freeTemporaryGCResult != Success)
	    || (gcResultSum != Success)
	    || (getGCValuesInvalidResult != False)
	    || (queryTextExtentsResultSum != Success)
	    || !sawQueryTextExtentsBadFont
	    || !sawQueryTextExtents16BadFont
	    || (validFont == None)
	    || (validCursor == None)
	    || (colorPixmap == None)
	    || (invalidPixmapCursorResult != None)
	    || (badMatchCursorResult != None)
	    || (invalidGlyphFontCursorResult != None)
	    || (invalidGlyphValueCursorResult != None)
	    || (cursorResultSum != Success)
	    || (depthOnePixmap == None)
	    || (validColormap == None)
	    || (createInvalidValueGCResult != NULL)
	    || (createInvalidMaskGCResult != NULL)
	    || (referenceGC == NULL)
	    || (depthOneGC == NULL)
	    || (copyAreaDepthMismatchResult != Success)
	    || (drawGCDepthMismatchResult != Success)
	    || (copyPlaneGCDepthMismatchResult != Success)
	    || (putImageGCDepthMismatchResult != Success)
	    || !sawDrawGCDepthBadMatch
	    || !sawCopyPlaneGCDepthBadMatch
	    || !sawPutImageGCDepthBadMatch
	    || (gcReferenceResultSum != Success)
	    || (invalidDrawGCResultSum != Success)
	    || (invalidCreateWindowResult != None)
	    || (invalidCreateSizeResult != None)
	    || (invalidCreateLargeWindowResult != None)
	    || (invalidCreateSimpleWindowResult != None)
	    || (invalidCreateDepthWindowResult != None)
	    || (invalidCreateVisualWindowResult != None)
	    || (inputOnlyParentWindow == None)
	    || (invalidCreateParentClassWindowResult != None)
	    || (invalidCreateAttributeMaskWindowResult != None)
	    || (invalidCreateColormapResult != None)
	    || (invalidVisualColormapResult != None)
	    || (invalidFreeColormapResult != Success)
	    || (invalidAllocColorResult != False)
	    || (invalidAllocNamedColorResult != False)
	    || (invalidAllocColorCellsResult != False)
	    || (invalidAllocColorPlanesResult != False)
	    || (invalidLookupColorResult != False)
	    || (invalidQueryColorResult != Success)
	    || (invalidQueryColorsResultSum != Success)
	    || (invalidFreeColorsResult != Success)
	    || (invalidFreeColorsListResultSum != Success)
	    || (validRootPixmapResultSum != Success)
	    || (rootPixmapErrorCount != 0)
	    || (invalidWindowAttributeResultSum != Success)
	    || (configureValidationResultSum != Success)
	    || (reparentInputOnlyResult != Success)
	    || !sawReparentInputOnlyBadMatch
	    || (reconfigureValidResult != True)
	    || (reconfigureInvalidScreenResult != False)
	    || (iconifyValidResult != True)
	    || (iconifyInvalidScreenResult != False)
	    || (withdrawValidResult != True)
	    || (withdrawInvalidScreenResult != False)
	    || (focusValidationResultSum != Success)
	    || (focusAfterValidation != focusBeforeValidation)
	    || (revertAfterValidation != revertBeforeValidation)
	    || (grabKeyboardModeResult != GrabSuccess)
	    || (grabKeyboardOwnerEventsResult != GrabSuccess)
	    || (grabKeyboardWindowResult != GrabSuccess)
	    || (grabPointerModeResult != GrabSuccess)
	    || (grabPointerOwnerEventsResult != GrabSuccess)
	    || (grabPointerEventMaskResult != GrabSuccess)
	    || (grabPointerWindowResult != GrabSuccess)
	    || (grabPointerConfineResult != GrabSuccess)
	    || (grabPointerCursorResult != GrabSuccess)
	    || (passiveGrabValidationResultSum != Success)
	    || !sawGrabButtonBadValue
	    || !sawGrabButtonBadWindow
	    || !sawGrabKeyBadValue
	    || !sawUngrabKeyBadWindow
	    || !sawAllowEventsBadValue
	    || !sawChangeActivePointerGrabBadValue
	    || !sawChangeActivePointerGrabBadCursor
	    || !sawRecolorCursorBadCursor
	    || (invalidSetFontPathResult != Success)
	    || !sawSetFontPathBadValue
	    || (invalidPointerMapLengthResult != MappingSuccess)
	    || (duplicatePointerMapResult != MappingSuccess)
	    || !sawPointerMapLengthBadValue
	    || !sawPointerMapDuplicateBadValue
	    || (duplicateModifierMapResult != MappingFailed)
	    || !sawModifierMapDuplicateBadValue
	    || (bellValidationResult != Success)
	    || (validProperty == None)
	    || (propertyPixmap == None)
	    || (changePixmapPropertyResult != Success)
	    || (getPixmapPropertyResult != BadWindow)
	    || (deletePixmapPropertyResult != Success)
	    || (queryPixmapResult != False)
	    || (propertyValidationResultSum != Success)
	    || !largeLengthGetOk
	    || (invalidWMColormapCountResult != False)
	    || (invalidWMColormapListResult != False)
	    || (getInvalidAtomResult != BadAtom)
	    || (getNegativeOffsetResult != BadValue)
	    || (getNegativeLengthResult != Success)
	    || (getLargeOffsetResult != BadValue)
	    || (getDeletePropertyResult != BadValue)
	    || (rotateWindowValidationResultSum != Success)
	    || !sawRotateWindowBadMatch
	    || !sawRotateWindowDuplicateBadMatch
	    || (storeBufferValidationResult != Success)
	    || !sawStoreBufferNoError
	    || !sawFetchBufferNoError
	    || (invalidAtomName != NULL)
	    || (invalidAtomNamesResult != False)
	    || (invalidAtomNames[0] != NULL)
	    || (invalidAtomNames[1] != NULL)
	    || !sawGeometryBadDrawable
	    || !sawWarpPointerBadValue
	    || (warpPointerZeroWidthX != 4)
	    || (warpPointerZeroWidthY != 4)
	    || (warpPointerZeroHeightX != 4)
	    || (warpPointerZeroHeightY != 4)
	    || !sawClearAreaBadValue
	    || !sawConfigureBadMatch
	    || !sawReconfigureBadValue
	    || !sawIconifyBadValue
	    || !sawWithdrawBadValue) {
	return 0;
    }
    if ((getResult != BadWindow) || (propertyData != NULL)
	    || (actualType != None) || (actualFormat != 0)
	    || (itemCount != 0) || (bytesAfter != 0)) {
	return 0;
    }
    expectedRequestCodeSum =
	    X11_WASM_XREQ_CREATE_PIXMAP
	    + X11_WASM_XREQ_CREATE_PIXMAP
	    + X11_WASM_XREQ_CREATE_PIXMAP
	    + X11_WASM_XREQ_CREATE_PIXMAP
	    + X11_WASM_XREQ_CREATE_PIXMAP
	    + X11_WASM_XREQ_FREE_PIXMAP
	    + X11_WASM_XREQ_CREATE_GC
	    + X11_WASM_XREQ_GET_IMAGE
	    + X11_WASM_XREQ_GET_IMAGE
	    + X11_WASM_XREQ_GET_IMAGE
	    + X11_WASM_XREQ_GET_IMAGE
	    + X11_WASM_XREQ_GET_IMAGE
	    + X11_WASM_XREQ_GET_IMAGE
	    + X11_WASM_XREQ_PUT_IMAGE
	    + X11_WASM_XREQ_PUT_IMAGE
	    + X11_WASM_XREQ_PUT_IMAGE
	    + X11_WASM_XREQ_PUT_IMAGE
	    + X11_WASM_XREQ_COPY_AREA
	    + X11_WASM_XREQ_COPY_AREA
	    + X11_WASM_XREQ_COPY_AREA
	    + X11_WASM_XREQ_COPY_PLANE
	    + X11_WASM_XREQ_COPY_PLANE
	    + X11_WASM_XREQ_COPY_PLANE
	    + X11_WASM_XREQ_COPY_PLANE
	    + X11_WASM_XREQ_COPY_PLANE
	    + X11_WASM_XREQ_COPY_PLANE
	    + X11_WASM_XREQ_POLY_POINT
	    + X11_WASM_XREQ_POLY_LINE
	    + X11_WASM_XREQ_POLY_SEGMENT
	    + X11_WASM_XREQ_POLY_RECTANGLE
	    + X11_WASM_XREQ_POLY_ARC
	    + X11_WASM_XREQ_FILL_POLY
	    + X11_WASM_XREQ_POLY_FILL_RECTANGLE
	    + X11_WASM_XREQ_POLY_FILL_ARC
	    + X11_WASM_XREQ_POLY_TEXT_8
	    + X11_WASM_XREQ_POLY_TEXT_16
	    + X11_WASM_XREQ_POLY_TEXT_8
	    + X11_WASM_XREQ_POLY_TEXT_16
	    + X11_WASM_XREQ_IMAGE_TEXT_8
	    + X11_WASM_XREQ_IMAGE_TEXT_16
	    + X11_WASM_XREQ_QUERY_TEXT_EXTENTS
	    + X11_WASM_XREQ_QUERY_TEXT_EXTENTS
	    + X11_WASM_XREQ_POLY_LINE
	    + X11_WASM_XREQ_POLY_POINT
	    + X11_WASM_XREQ_FILL_POLY
	    + X11_WASM_XREQ_FILL_POLY
	    + X11_WASM_XREQ_POLY_RECTANGLE
	    + X11_WASM_XREQ_POLY_ARC
	    + X11_WASM_XREQ_POLY_FILL_RECTANGLE
	    + X11_WASM_XREQ_POLY_FILL_ARC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_COPY_GC
	    + X11_WASM_XREQ_COPY_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_SET_DASHES
	    + X11_WASM_XREQ_SET_CLIP_RECTANGLES
	    + X11_WASM_XREQ_SET_CLIP_RECTANGLES
	    + X11_WASM_XREQ_FREE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CREATE_CURSOR
	    + X11_WASM_XREQ_CREATE_CURSOR
	    + X11_WASM_XREQ_CREATE_GLYPH_CURSOR
	    + X11_WASM_XREQ_CREATE_GLYPH_CURSOR
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_FREE_CURSOR
	    + X11_WASM_XREQ_RECOLOR_CURSOR
	    + X11_WASM_XREQ_CLOSE_FONT
	    + X11_WASM_XREQ_SET_FONT_PATH
	    + X11_WASM_XREQ_CREATE_GC
	    + X11_WASM_XREQ_CREATE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_COPY_AREA
	    + X11_WASM_XREQ_POLY_POINT
	    + X11_WASM_XREQ_COPY_PLANE
	    + X11_WASM_XREQ_PUT_IMAGE
	    + X11_WASM_XREQ_COPY_GC
	    + X11_WASM_XREQ_COPY_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_CHANGE_GC
	    + X11_WASM_XREQ_SET_DASHES
	    + X11_WASM_XREQ_SET_DASHES
	    + X11_WASM_XREQ_SET_DASHES
	    + X11_WASM_XREQ_SET_CLIP_RECTANGLES
	    + X11_WASM_XREQ_SET_CLIP_RECTANGLES
	    + X11_WASM_XREQ_SET_CLIP_RECTANGLES
	    + X11_WASM_XREQ_POLY_POINT
	    + X11_WASM_XREQ_COPY_AREA
	    + X11_WASM_XREQ_PUT_IMAGE
	    + X11_WASM_XREQ_POLY_TEXT_8
	    + X11_WASM_XREQ_IMAGE_TEXT_8
	    + X11_WASM_XREQ_IMAGE_TEXT_16
	    + X11_WASM_XREQ_CREATE_WINDOW
	    + X11_WASM_XREQ_CREATE_WINDOW
	    + X11_WASM_XREQ_CREATE_WINDOW
	    + X11_WASM_XREQ_CREATE_WINDOW
	    + X11_WASM_XREQ_CREATE_WINDOW
	    + X11_WASM_XREQ_CREATE_WINDOW
	    + X11_WASM_XREQ_CREATE_WINDOW
	    + X11_WASM_XREQ_CREATE_WINDOW
	    + X11_WASM_XREQ_CREATE_COLORMAP
	    + X11_WASM_XREQ_CREATE_COLORMAP
	    + X11_WASM_XREQ_FREE_COLORMAP
	    + X11_WASM_XREQ_ALLOC_COLOR
	    + X11_WASM_XREQ_ALLOC_NAMED_COLOR
	    + X11_WASM_XREQ_ALLOC_COLOR_CELLS
	    + X11_WASM_XREQ_ALLOC_COLOR_PLANES
	    + X11_WASM_XREQ_LOOKUP_COLOR
	    + X11_WASM_XREQ_QUERY_COLORS
	    + X11_WASM_XREQ_QUERY_COLORS
	    + X11_WASM_XREQ_QUERY_COLORS
	    + X11_WASM_XREQ_FREE_COLORS
	    + X11_WASM_XREQ_FREE_COLORS
	    + X11_WASM_XREQ_FREE_COLORS
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_REPARENT_WINDOW
	    + X11_WASM_XREQ_UNMAP_WINDOW
	    + X11_WASM_XREQ_UNMAP_WINDOW
	    + X11_WASM_XREQ_GET_IMAGE
	    + X11_WASM_XREQ_SET_INPUT_FOCUS
	    + X11_WASM_XREQ_SET_INPUT_FOCUS
	    + X11_WASM_XREQ_SET_INPUT_FOCUS
	    + X11_WASM_XREQ_GRAB_KEYBOARD
	    + X11_WASM_XREQ_GRAB_KEYBOARD
	    + X11_WASM_XREQ_GRAB_KEYBOARD
	    + X11_WASM_XREQ_GRAB_POINTER
	    + X11_WASM_XREQ_GRAB_POINTER
	    + X11_WASM_XREQ_GRAB_POINTER
	    + X11_WASM_XREQ_GRAB_POINTER
	    + X11_WASM_XREQ_GRAB_POINTER
	    + X11_WASM_XREQ_GRAB_POINTER
	    + X11_WASM_XREQ_GRAB_BUTTON
	    + X11_WASM_XREQ_GRAB_BUTTON
	    + X11_WASM_XREQ_GRAB_KEY
	    + X11_WASM_XREQ_UNGRAB_KEY
	    + X11_WASM_XREQ_ALLOW_EVENTS
	    + X11_WASM_XREQ_CHANGE_ACTIVE_POINTER_GRAB
	    + X11_WASM_XREQ_CHANGE_ACTIVE_POINTER_GRAB
	    + X11_WASM_XREQ_SET_POINTER_MAPPING
	    + X11_WASM_XREQ_SET_POINTER_MAPPING
	    + X11_WASM_XREQ_SET_MODIFIER_MAPPING
	    + X11_WASM_XREQ_BELL
	    + X11_WASM_XREQ_SET_SCREEN_SAVER
	    + X11_WASM_XREQ_FORCE_SCREEN_SAVER
	    + X11_WASM_XREQ_GET_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_GET_GEOMETRY
	    + X11_WASM_XREQ_TRANSLATE_COORDINATES
	    + X11_WASM_XREQ_TRANSLATE_COORDINATES
	    + X11_WASM_XREQ_WARP_POINTER
	    + X11_WASM_XREQ_WARP_POINTER
	    + X11_WASM_XREQ_WARP_POINTER
	    + X11_WASM_XREQ_QUERY_POINTER
	    + X11_WASM_XREQ_CLEAR_AREA
	    + X11_WASM_XREQ_CLEAR_AREA
	    + X11_WASM_XREQ_SEND_EVENT
	    + X11_WASM_XREQ_SEND_EVENT
	    + X11_WASM_XREQ_SEND_EVENT
	    + X11_WASM_XREQ_INTERN_ATOM
	    + X11_WASM_XREQ_GET_SELECTION_OWNER
	    + X11_WASM_XREQ_SET_SELECTION_OWNER
	    + X11_WASM_XREQ_SET_SELECTION_OWNER
	    + X11_WASM_XREQ_CONVERT_SELECTION
	    + X11_WASM_XREQ_CONVERT_SELECTION
	    + X11_WASM_XREQ_CONVERT_SELECTION
	    + X11_WASM_XREQ_CONVERT_SELECTION
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_GET_PROPERTY
	    + X11_WASM_XREQ_DELETE_PROPERTY
	    + X11_WASM_XREQ_QUERY_TREE
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_DELETE_PROPERTY
	    + X11_WASM_XREQ_GET_PROPERTY
	    + X11_WASM_XREQ_ROTATE_PROPERTIES
	    + X11_WASM_XREQ_ROTATE_PROPERTIES
	    + X11_WASM_XREQ_GET_PROPERTY
	    + X11_WASM_XREQ_GET_PROPERTY
	    + X11_WASM_XREQ_GET_PROPERTY
	    + X11_WASM_XREQ_GET_ATOM_NAME
	    + X11_WASM_XREQ_GET_ATOM_NAME
	    + X11_WASM_XREQ_QUERY_TREE
	    + X11_WASM_XREQ_CHANGE_PROPERTY
	    + X11_WASM_XREQ_GET_PROPERTY
	    + X11_WASM_XREQ_DELETE_PROPERTY
	    + X11_WASM_XREQ_MAP_WINDOW
	    + X11_WASM_XREQ_UNMAP_WINDOW
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_CONFIGURE_WINDOW
	    + X11_WASM_XREQ_REPARENT_WINDOW
	    + X11_WASM_XREQ_REPARENT_WINDOW
	    + X11_WASM_XREQ_CLEAR_AREA
	    + X11_WASM_XREQ_DESTROY_WINDOW;
    expectedRequestCodeMask =
	    (1ULL << X11_WASM_XREQ_CREATE_WINDOW)
	    | (1ULL << X11_WASM_XREQ_CREATE_PIXMAP)
	    | (1ULL << X11_WASM_XREQ_FREE_PIXMAP)
	    | (1ULL << X11_WASM_XREQ_CREATE_GC)
	    | (1ULL << X11_WASM_XREQ_COPY_AREA)
	    | (1ULL << X11_WASM_XREQ_COPY_PLANE)
	    | (1ULL << X11_WASM_XREQ_CHANGE_GC)
	    | (1ULL << X11_WASM_XREQ_COPY_GC)
	    | (1ULL << X11_WASM_XREQ_SET_DASHES)
	    | (1ULL << X11_WASM_XREQ_SET_CLIP_RECTANGLES)
	    | (1ULL << X11_WASM_XREQ_FREE_GC)
	    | (1ULL << X11_WASM_XREQ_CLOSE_FONT)
	    | (1ULL << X11_WASM_XREQ_QUERY_TEXT_EXTENTS)
	    | (1ULL << X11_WASM_XREQ_SET_FONT_PATH)
	    | (1ULL << X11_WASM_XREQ_GET_WINDOW_ATTRIBUTES)
	    | (1ULL << X11_WASM_XREQ_GET_GEOMETRY)
	    | (1ULL << X11_WASM_XREQ_TRANSLATE_COORDINATES)
	    | (1ULL << X11_WASM_XREQ_WARP_POINTER)
	    | (1ULL << X11_WASM_XREQ_SET_INPUT_FOCUS)
	    | (1ULL << X11_WASM_XREQ_GRAB_POINTER)
	    | (1ULL << X11_WASM_XREQ_GRAB_KEYBOARD)
	    | (1ULL << X11_WASM_XREQ_GRAB_BUTTON)
	    | (1ULL << X11_WASM_XREQ_GRAB_KEY)
	    | (1ULL << X11_WASM_XREQ_UNGRAB_KEY)
	    | (1ULL << X11_WASM_XREQ_ALLOW_EVENTS)
	    | (1ULL << X11_WASM_XREQ_CHANGE_ACTIVE_POINTER_GRAB)
	    | (1ULL << X11_WASM_XREQ_QUERY_POINTER)
	    | (1ULL << X11_WASM_XREQ_SEND_EVENT)
	    | (1ULL << X11_WASM_XREQ_SET_SELECTION_OWNER)
	    | (1ULL << X11_WASM_XREQ_GET_SELECTION_OWNER)
	    | (1ULL << X11_WASM_XREQ_CONVERT_SELECTION)
	    | (1ULL << X11_WASM_XREQ_QUERY_TREE)
	    | (1ULL << X11_WASM_XREQ_INTERN_ATOM)
	    | (1ULL << X11_WASM_XREQ_GET_ATOM_NAME)
	    | (1ULL << X11_WASM_XREQ_CHANGE_PROPERTY)
	    | (1ULL << X11_WASM_XREQ_GET_PROPERTY)
	    | (1ULL << X11_WASM_XREQ_DELETE_PROPERTY)
	    | (1ULL << X11_WASM_XREQ_MAP_WINDOW)
	    | (1ULL << X11_WASM_XREQ_UNMAP_WINDOW)
	    | (1ULL << X11_WASM_XREQ_CONFIGURE_WINDOW)
	    | (1ULL << X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES)
	    | (1ULL << X11_WASM_XREQ_REPARENT_WINDOW)
	    | (1ULL << X11_WASM_XREQ_CLEAR_AREA)
	    | (1ULL << X11_WASM_XREQ_DESTROY_WINDOW);
    if ((x11wasm_browserTestXErrorCount != 249)
	    || (x11wasm_browserTestLastErrorCode != BadWindow)
	    || (x11wasm_browserTestLastRequestCode != X11_WASM_XREQ_DESTROY_WINDOW)
	    || (x11wasm_browserTestLastResourceId != (XID)invalidWindow)
	    || (x11wasm_browserTestRequestCodeSum != expectedRequestCodeSum)
	    || (x11wasm_browserTestRequestCodeMask != expectedRequestCodeMask)) {
	return 0;
    }
    return 1;
}
