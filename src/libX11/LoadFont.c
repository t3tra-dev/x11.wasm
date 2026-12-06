#include "browser/CoreFont.h"

Font
XLoadFont(Display *display, const char *name)
{
    X11WasmResource *font = BrowserOpenFont(display, name);
    if (font) return font->id;
    (void)BrowserReportXError(display, BadName, 0, X11_WASM_XREQ_OPEN_FONT, 0);
    return None;
}
