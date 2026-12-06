/* Window hierarchy, stacking, geometry, visibility and attributes. */

#ifndef X11WASM_LIBX11_BROWSER_WINDOW_H
#define X11WASM_LIBX11_BROWSER_WINDOW_H

#include "Server.h"

#define X11_WASM_INPUT_ONLY_WINDOW_ATTR_MASK \
	(CWWinGravity | CWEventMask | CWDontPropagate | CWOverrideRedirect \
	| CWCursor)
#define X11_WASM_WINDOW_ATTR_MASK \
	(CWBackPixmap | CWBackPixel | CWBorderPixmap | CWBorderPixel \
	| CWBitGravity | CWWinGravity | CWBackingStore | CWBackingPlanes \
	| CWBackingPixel | CWOverrideRedirect | CWSaveUnder | CWEventMask \
	| CWDontPropagate | CWColormap | CWCursor)
#define X11_WASM_VISIBILITY_NOT_VIEWABLE -1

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

/* Tree traversal, coordinates and stacking. */
Window BrowserRootForWindow(Window window);
int BrowserIsRoot(const X11WasmResource *resource);
X11WasmResource *BrowserCirculateSubwindow(
    X11WasmResource *parentPtr,
    int direction,
    int *placePtr);
X11WasmResource *BrowserFindCirculateSubwindow(
    X11WasmResource *parentPtr,
    int direction,
    int *placePtr);
int BrowserDestroyWindowResource(
    X11WasmResource *resourcePtr);
X11WasmResource *BrowserFindTopVisibleChildAt(
    X11WasmResource *parentPtr,
    int x,
    int y);
Window BrowserHitTestRoot(
    int rootX,
    int rootY,
    int *xPtr,
    int *yPtr);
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
int BrowserSiblingPrecedes(
    X11WasmResource *resourcePtr,
    X11WasmResource *siblingPtr);
X11WasmResource *BrowserStackingResource(
    X11WasmResource *resourcePtr);
void BrowserSyncInheritedChildStyles(
    X11WasmResource *resourcePtr);
void BrowserSyncTransientStacking(void);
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
void BrowserUnlinkChild(
    X11WasmResource *resourcePtr);
int BrowserUnmapWindowResource(
    X11WasmResource *resourcePtr,
    Bool fromConfigure);
void BrowserWindowCoordinatesFromRoot(
    Window window,
    int rootX,
    int rootY,
    int *xPtr,
    int *yPtr);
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
int BrowserWindowTreeDepth(
    X11WasmResource *resourcePtr);
Window BrowserWindowTransientFor(
    X11WasmResource *resourcePtr);
int BrowserWindowIsRootToplevel(
    Window window);

/* Window shape and visibility. */
int BrowserVisibilityVisibleRect(X11WasmResource *resourcePtr, BrowserVisibilityRect *rectPtr, Bool includeBorder);
Region BrowserCopyWindowShape(X11WasmResource *window, GC gc);
void BrowserCaptureVisibilitySnapshot(
    X11WasmResource *resourcePtr,
    BrowserVisibilitySnapshot *snapshotPtr);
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
int BrowserResourceIsVisible(
    X11WasmResource *resourcePtr);
Region BrowserEffectiveShape(X11WasmResource *window, int kind);
void BrowserForgetShapeSelection(X11WasmResource *window, BrowserClient *client);
void BrowserFreeWindowShapes(X11WasmResource *window);

/* Window attributes, styles and geometry. */
void BrowserApplyChildWinGravity(
    X11WasmResource *parentPtr,
    unsigned int oldWidth,
    unsigned int oldHeight,
    int deltaX,
    int deltaY);
void BrowserApplyWindowAttributes(
    X11WasmResource *resourcePtr,
    unsigned long mask,
    XSetWindowAttributes *atts);
void BrowserSetWindowCursor(
    X11WasmResource *resourcePtr,
    Cursor cursor);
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
void BrowserRestackWindow(
    X11WasmResource *resourcePtr,
    unsigned int valueMask,
    XWindowChanges *changes);
int BrowserValidateConfigureWindowValues(
    Display **displayPtr,
    X11WasmResource *resourcePtr,
    unsigned int valueMask,
    XWindowChanges *changes,
    unsigned char requestCode,
    int *badMatch);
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
int BrowserValidateWindowAttributeValues(
    Display **displayPtr,
    unsigned int windowDepth,
    int screen,
    unsigned long mask,
    XSetWindowAttributes *atts,
    unsigned char requestCode);
int BrowserValidateWindowPixmapAttribute(
    Display **displayPtr,
    unsigned int windowDepth,
    int screen,
    Pixmap pixmap,
    unsigned char requestCode,
    int isBackground);
int BrowserWinGravityHorizontalOffset(
    int gravity,
    int deltaWidth);
int BrowserWinGravityVerticalOffset(
    int gravity,
    int deltaHeight);
int BrowserWindowClassOrError(
    Display **displayPtr,
    unsigned int clazz,
    unsigned int parentClass,
    unsigned char requestCode,
    unsigned int *classPtr);
int BrowserWindowInheritsStyle(
    X11WasmResource *resourcePtr);

#endif /* X11WASM_LIBX11_BROWSER_WINDOW_H */
