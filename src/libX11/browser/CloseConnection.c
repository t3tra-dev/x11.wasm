#include "XlibInt.h"
#include "extensions/XiInt.h"
#include "extensions/XIDevice.h"
#include "extensions/XIFeedback.h"

int
BrowserCloseClientDisplay(BrowserClient *client)
{
    if (client->closing) return Success;
    Display *display = client->display;
    client->closePending = False;
    client->closing = 1;
    int status = XSync(display, False);
    BrowserForgetIMInstantiateCallbacks(display);
    if (x11wasm_focusedInputContext && x11wasm_focusedInputContext->inputMethod->display == display) {
        x11wasm_focusedInputContext = NULL;
    }
    int reset = BrowserIsLastConnection(client) && client->closeMode == DestroyAll;
    BrowserCloseConnection(client);
    if (reset) {
        BrowserDeleteRetainedResources(False);
        BrowserResetAtomsAndProperties();
        BrowserXiCorePointer = BROWSER_XI_CORE_POINTER;
        BrowserXiCoreKeyboard = BROWSER_XI_CORE_KEYBOARD;
        BrowserXIDeviceReset();
        BrowserXIResetFeedback();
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
