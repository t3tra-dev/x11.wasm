#include "XlibInt.h"

XClassHint *
XAllocClassHint(void)
{
    XClassHint *hintPtr = (XClassHint *)ckalloc(sizeof(XClassHint));
    memset(hintPtr, 0, sizeof(XClassHint));
    return hintPtr;
}

XSizeHints *
XAllocSizeHints(void)
{
    XSizeHints *hintPtr = (XSizeHints *)ckalloc(sizeof(XSizeHints));
    memset(hintPtr, 0, sizeof(XSizeHints));
    return hintPtr;
}

XWMHints *
XAllocWMHints(void)
{
    XWMHints *hintPtr = (XWMHints *)ckalloc(sizeof(XWMHints));
    memset(hintPtr, 0, sizeof(XWMHints));
    return hintPtr;
}

XIconSize *
XAllocIconSize(void)
{
    XIconSize *hintPtr = (XIconSize *)ckalloc(sizeof(XIconSize));

    memset(hintPtr, 0, sizeof(XIconSize));
    return hintPtr;
}

XStandardColormap *
XAllocStandardColormap(void)
{
    XStandardColormap *colormapPtr =
	    (XStandardColormap *)ckalloc(sizeof(XStandardColormap));

    memset(colormapPtr, 0, sizeof(XStandardColormap));
    return colormapPtr;
}
