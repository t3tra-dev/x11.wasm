#include "XlibInt.h"
#include "browser/XInputHooks.h"

int
BrowserCloseClientDisplay(BrowserClient *client)
{
    if (client->closing) return Success;
    Display *display = client->display;
    client->closePending = False;
    client->closing = 1;
    int status = XSync(display, False);
    BrowserCloseXlibExtensions(client);
    BrowserForgetIMInstantiateCallbacks(display);
    if (x11wasm_focusedInputContext && x11wasm_focusedInputContext->inputMethod->display == display) {
        x11wasm_focusedInputContext = NULL;
    }
    int reset = BrowserIsLastConnection(client) && client->closeMode == DestroyAll;
    BrowserCloseConnection(client);
    if (reset) {
        BrowserDeleteRetainedResources(False);
        BrowserResetAtomsAndProperties();
        const BrowserXInputHooks *xi = BrowserXInputExtension();
        if (xi) xi->reset();
        x11wasm_browserDisplay.focusWindow = PointerRoot;
        x11wasm_browserDisplay.focusRevertTo = RevertToParent;
        x11wasm_browserDisplay.focusTime = CurrentTime;
        Window focus = BrowserGetFocusWindow();
        X11WasmJsSetInputFocus(focus != None, BrowserJsXId(focus));
        BrowserResetHostAccessControl();
        BrowserClearFontPath();
        x11wasm_browserDisplay.motionHistoryStart = 0;
        x11wasm_browserDisplay.motionHistoryCount = 0;
        x11wasm_browserDisplay.threadsInitialized = 0;
    }
    return status;
}
