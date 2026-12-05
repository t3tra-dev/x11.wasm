#ifndef X11_WASM_XI_FEEDBACK_H
#define X11_WASM_XI_FEEDBACK_H
#include "XlibInt.h"

void BrowserXIResetFeedback(void);
void BrowserXISwitchCoreFeedback(XID previous, XID next);

#endif
