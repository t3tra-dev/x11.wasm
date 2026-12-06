#ifndef X11_WASM_XTS_CORE_CLIENT_H
#define X11_WASM_XTS_CORE_CLIENT_H
#include "visual.h"
#include <X11/extensions/XTest.h>
#if defined(T_XSetErrorHandler) || defined(T_XSetIOErrorHandler)
#include "error-child.h"
#endif
#ifdef T_XSetErrorHandler
/* The CSS font path resolves unknown families by fallback. This test needs
 * a finite directory so its configured missing font really cannot open. */
static void errorStartup(void)
{
    startup();
    if (tet_thistest == 6 && Dsp) {
        char *path = "/";
        XSetFontPath(Dsp, &path, 1);
    }
}
#define startup errorStartup
#endif
Time gettime(Display *);
Font badfont(Display *);
Colormap makecolmap(Display *, Visual *, int);
#endif
