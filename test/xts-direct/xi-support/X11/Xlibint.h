/* XTS XTestExt.c includes this private header for its non-XTEST fallback.
 * With XTEST enabled it calls only public Xlib and XTest entry points. */
#ifndef XTESTEXTENSION
#error XTestExt.c must use the public XTEST extension
#endif
#include <X11/Xlib.h>
