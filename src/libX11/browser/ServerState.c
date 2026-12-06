#include "XlibInt.h"

X11WasmDisplayState x11wasm_browserDisplay;
int x11wasm_browserDisplayInitialized;
X11WasmAtomName *x11wasm_atomList;
X11WasmSelectionOwner *x11wasm_selectionOwnerList;
X11WasmGCClip *x11wasm_gcClipList;
X11WasmGCDashes *x11wasm_gcDashList;
X11WasmTrackedGC *x11wasm_gcList;
X11WasmKeyBinding *x11wasm_keyBindingList;
X11WasmIMInstantiateCallback *x11wasm_imInstantiateCallbackList;
XIC x11wasm_focusedInputContext;
char *x11wasm_localeModifiers;
char *x11wasm_externalClipboardText;
int x11wasm_externalClipboardAvailable;
Time x11wasm_externalClipboardTime;
Atom x11wasm_nextAtom = XA_LAST_PREDEFINED;
XErrorHandler x11wasm_errorHandler;
XIOErrorHandler x11wasm_ioErrorHandler;
X11WasmCompositionPayload *x11wasm_compositionPayloadList;
unsigned long x11wasm_nextCompositionPayloadId = 1;
unsigned long x11wasm_eventSerial = 1;
unsigned long x11wasm_damageSerial = 1;
Time x11wasm_eventTime = 1;
