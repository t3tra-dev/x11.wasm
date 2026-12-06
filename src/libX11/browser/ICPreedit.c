#include "XlibInt.h"

void
BrowserClearICPreeditText(
    XIC inputContext)
{
    if (inputContext == NULL) {
	return;
    }
    if (inputContext->preeditText != NULL) {
	ckfree(inputContext->preeditText);
    }
    inputContext->preeditText = NULL;
    inputContext->preeditTextLength = 0;
}

static void
BrowserSetICPreeditText(
    XIC inputContext,
    const char *utf8,
    int utf8Length)
{
    BrowserClearICPreeditText(inputContext);
    if ((inputContext == NULL) || (utf8 == NULL) || (utf8Length <= 0)) {
	return;
    }
    inputContext->preeditText = (char *)ckalloc((size_t)utf8Length + 1U);
    memcpy(inputContext->preeditText, utf8, (size_t)utf8Length);
    inputContext->preeditText[utf8Length] = '\0';
    inputContext->preeditTextLength = utf8Length;
}

static int
BrowserCompositionQueuedEvent(
    Display *display,
    XEvent *eventPtr,
    XPointer arg)
{
    Window target = (Window)(uintptr_t)arg;
    int phase;
    const char *eventName;

    if ((eventPtr == NULL) || (eventPtr->type != ClientMessage)
	    || (BrowserEventWindow(eventPtr) != target)) {
	return 0;
    }
    phase = (int)eventPtr->xclient.data.l[0];
    eventName = BrowserCompositionEventName(phase);
    return (eventName != NULL)
	    && (eventPtr->xclient.message_type == XInternAtom(display,
		    eventName, False));
}

void
BrowserDiscardICCompositionEvents(
    XIC inputContext)
{
    Window target = BrowserInputContextWindow(inputContext);
    XEvent event;

    if (target == None) {
	return;
    }
    while (BrowserTakeQueuedEvent(&x11wasm_browserDisplay.display,
	    BrowserCompositionQueuedEvent, (XPointer)(uintptr_t)target, 1,
	    &event, NULL, NULL)) {
	BrowserForgetCompositionPayload((unsigned long)event.xclient.data.l[2]);
    }
}

void
BrowserUpdateFocusedICPreedit(
    Window target,
    int phase,
    const char *utf8,
    int utf8Length)
{
    Window focusWindow;

    if ((x11wasm_focusedInputContext == NULL) || !x11wasm_focusedInputContext->focused) {
	return;
    }
    focusWindow = BrowserInputContextWindow(x11wasm_focusedInputContext);
    if ((focusWindow == None) || (target != focusWindow)) {
	return;
    }
    if (phase == X11_WASM_COMPOSITION_END) {
	BrowserClearICPreeditText(x11wasm_focusedInputContext);
    } else if ((phase == X11_WASM_COMPOSITION_START)
	    || (phase == X11_WASM_COMPOSITION_UPDATE)) {
	BrowserSetICPreeditText(x11wasm_focusedInputContext, utf8, utf8Length);
    }
}

const char *
BrowserCompositionEventName(
    int phase)
{
    switch (phase) {
    case X11_WASM_COMPOSITION_START:
	return "X11WasmCompositionStart";
    case X11_WASM_COMPOSITION_UPDATE:
	return "X11WasmCompositionUpdate";
    case X11_WASM_COMPOSITION_END:
	return "X11WasmCompositionEnd";
    default:
	return NULL;
    }
}
