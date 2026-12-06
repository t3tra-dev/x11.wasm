#include "XlibInt.h"
#include "callbacks.h"

static Bool
BrowserTestClientMessageDataPredicate(
    Display *display,
    XEvent *eventPtr,
    XPointer arg)
{
    long value = *((long *)arg);

    (void)display;
    return ((eventPtr != NULL) && (eventPtr->type == ClientMessage)
	    && (eventPtr->xclient.data.l[0] == value)) ? True : False;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestEventQueueAndKeycodeApis(void)
{
    Display *display;
    XEvent firstEvent;
    XEvent secondEvent;
    XEvent exposeEvent;
    XEvent mapEvent;
    XEvent readEvent;
    XKeyboardControl keyboardControl;
    XKeyboardState keyboardState;
    XTimeCoord *motionEvents;
    Window motionWindow = None;
    char keymap[32];
    unsigned char pointerMap[5];
    unsigned char remappedPointerMap[5] = {
	Button2, Button1, Button3, Button4, Button5
    };
    unsigned char duplicatePointerMap[5] = {
	Button1, Button1, Button3, Button4, Button5
    };
    long predicateValue = 0;
    KeyCode testKeycode;
    unsigned int keyMask;
    unsigned int i;
    int accelNumerator = -1;
    int accelDenominator = -1;
    int motionEventCount = -1;
    Time firstMotionTime = 1000;
    Time secondMotionTime = 1010;
    Time borderMotionTime = 1015;
    Time thirdMotionTime = 1020;
    int pointerThreshold = -1;
    int minKeycode = -1;
    int maxKeycode = -1;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    BrowserClearEventQueue();
    x11wasm_browserDisplay.motionHistoryStart = 0;
    x11wasm_browserDisplay.motionHistoryCount = 0;

    if (XDisplayKeycodes(display, &minKeycode, &maxKeycode) != Success) {
	return 10;
    }
    if ((minKeycode != display->min_keycode)
	    || (maxKeycode != display->max_keycode)
	    || (minKeycode != 8) || (maxKeycode != 255)) {
	return 11;
    }
    if (XDisplayKeycodes(display, NULL, NULL) != Success) {
	return 12;
    }
    testKeycode = XKeysymToKeycode(display, XK_a);
    keyMask = 1U << (testKeycode & 7U);
    if (testKeycode == 0) {
	return 13;
    }

    memset(&keyboardState, 0, sizeof(keyboardState));
    if (XGetKeyboardControl(display, &keyboardState) != Success) {
	return 14;
    }
    if ((keyboardState.key_click_percent != 0)
	    || (keyboardState.bell_percent != 50)
	    || (keyboardState.bell_pitch != 400)
	    || (keyboardState.bell_duration != 100)
	    || (keyboardState.led_mask != 0)
	    || (keyboardState.global_auto_repeat != AutoRepeatModeOn)
	    || (((unsigned char)keyboardState.auto_repeats[testKeycode >> 3]
		    & keyMask) == 0)) {
	return 15;
    }

    memset(&keyboardControl, 0, sizeof(keyboardControl));
    keyboardControl.key_click_percent = 7;
    keyboardControl.bell_percent = 25;
    keyboardControl.bell_pitch = 880;
    keyboardControl.bell_duration = 120;
    keyboardControl.led = 3;
    keyboardControl.led_mode = LedModeOn;
    keyboardControl.auto_repeat_mode = AutoRepeatModeOff;
    if (XChangeKeyboardControl(display, KBKeyClickPercent | KBBellPercent
	    | KBBellPitch | KBBellDuration | KBLed | KBLedMode
	    | KBAutoRepeatMode, &keyboardControl) != Success) {
	return 16;
    }
    memset(&keyboardState, 0, sizeof(keyboardState));
    if ((XGetKeyboardControl(display, &keyboardState) != Success)
	    || (keyboardState.key_click_percent != 7)
	    || (keyboardState.bell_percent != 25)
	    || (keyboardState.bell_pitch != 880)
	    || (keyboardState.bell_duration != 120)
	    || (keyboardState.led_mask != (1UL << 2))
	    || (keyboardState.global_auto_repeat != AutoRepeatModeOff)) {
	return 17;
    }

    keyboardControl.key = testKeycode;
    keyboardControl.auto_repeat_mode = AutoRepeatModeOff;
    if (XChangeKeyboardControl(display, KBKey | KBAutoRepeatMode,
	    &keyboardControl) != Success) {
	return 18;
    }
    memset(&keyboardState, 0, sizeof(keyboardState));
    if ((XGetKeyboardControl(display, &keyboardState) != Success)
	    || (((unsigned char)keyboardState.auto_repeats[testKeycode >> 3]
		    & keyMask) != 0)) {
	return 19;
    }
    keyboardControl.auto_repeat_mode = AutoRepeatModeOn;
    if ((XChangeKeyboardControl(display, KBKey | KBAutoRepeatMode,
		    &keyboardControl) != Success)
	    || (XAutoRepeatOn(display) != Success)) {
	return 20;
    }
    memset(&keyboardState, 0, sizeof(keyboardState));
    if ((XGetKeyboardControl(display, &keyboardState) != Success)
	    || (((unsigned char)keyboardState.auto_repeats[testKeycode >> 3]
		    & keyMask) == 0)
	    || (keyboardState.global_auto_repeat != AutoRepeatModeOn)) {
	return 21;
    }

    memset(keymap, 0x7f, sizeof(keymap));
    if (XQueryKeymap(display, keymap) != Success) {
	return 22;
    }
    for (i = 0; i < sizeof(keymap); i++) {
	if (keymap[i] != 0) {
	    return 23;
	}
    }
    if (!BrowserQueueKeyEventFields(KeyPress, x11wasm_browserDisplay.rootWindow,
	    testKeycode, XK_a, 0, 1, 2, CurrentTime, 0)) {
	return 24;
    }
    memset(keymap, 0, sizeof(keymap));
    if ((XQueryKeymap(display, keymap) != Success)
	    || (((unsigned char)keymap[testKeycode >> 3] & keyMask) == 0)) {
	return 25;
    }
    if (!BrowserQueueKeyEventFields(KeyRelease, x11wasm_browserDisplay.rootWindow,
	    testKeycode, XK_a, 0, 1, 2, CurrentTime, 0)) {
	return 26;
    }
    memset(keymap, 0, sizeof(keymap));
    if ((XQueryKeymap(display, keymap) != Success)
	    || (((unsigned char)keymap[testKeycode >> 3] & keyMask) != 0)) {
	return 27;
    }
    BrowserClearEventQueue();

    if (XAutoRepeatOff(display) != Success) {
	return 28;
    }
    memset(&keyboardState, 0, sizeof(keyboardState));
    if ((XGetKeyboardControl(display, &keyboardState) != Success)
	    || (keyboardState.global_auto_repeat != AutoRepeatModeOff)) {
	return 29;
    }
    if (XAutoRepeatOn(display) != Success) {
	return 30;
    }
    memset(&keyboardControl, 0, sizeof(keyboardControl));
    keyboardControl.key_click_percent = 0;
    keyboardControl.bell_percent = 50;
    keyboardControl.bell_pitch = 400;
    keyboardControl.bell_duration = 100;
    keyboardControl.led = 3;
    keyboardControl.led_mode = LedModeOff;
    keyboardControl.auto_repeat_mode = AutoRepeatModeOn;
    if (XChangeKeyboardControl(display, KBKeyClickPercent | KBBellPercent
	    | KBBellPitch | KBBellDuration | KBLed | KBLedMode
	    | KBAutoRepeatMode, &keyboardControl) != Success) {
	return 31;
    }
    if ((XGetPointerControl(display, &accelNumerator, &accelDenominator,
		    &pointerThreshold) != Success)
	    || (accelNumerator != 1) || (accelDenominator != 1)
	    || (pointerThreshold != 0)) {
	return 90;
    }
    if (XChangePointerControl(display, True, True, 3, 2, 7) != Success) {
	return 91;
    }
    accelNumerator = accelDenominator = pointerThreshold = -1;
    if ((XGetPointerControl(display, &accelNumerator, &accelDenominator,
		    &pointerThreshold) != Success)
	    || (accelNumerator != 3) || (accelDenominator != 2)
	    || (pointerThreshold != 7)) {
	return 92;
    }
    if (XChangePointerControl(display, True, True, -1, -1, -1) != Success) {
	return 93;
    }
    accelNumerator = accelDenominator = pointerThreshold = -1;
    if ((XGetPointerControl(display, &accelNumerator, &accelDenominator,
		    &pointerThreshold) != Success)
	    || (accelNumerator != 1) || (accelDenominator != 1)
	    || (pointerThreshold != 0)) {
	return 94;
    }
    memset(pointerMap, 0, sizeof(pointerMap));
    if ((XGetPointerMapping(display, pointerMap, (int)sizeof(pointerMap))
		    != 5)
	    || (pointerMap[0] != Button1) || (pointerMap[1] != Button2)
	    || (pointerMap[2] != Button3) || (pointerMap[3] != Button4)
	    || (pointerMap[4] != Button5)) {
	return 95;
    }
    if (XSetPointerMapping(display, remappedPointerMap, 5)
	    != MappingSuccess) {
	return 96;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XNextEvent(display, &readEvent) != Success)
	    || (readEvent.type != MappingNotify)
	    || (readEvent.xmapping.request != MappingPointer)
	    || (readEvent.xmapping.first_keycode != 0)
	    || (readEvent.xmapping.count != 0)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 105;
    }
    memset(pointerMap, 0, sizeof(pointerMap));
    if ((XGetPointerMapping(display, pointerMap, (int)sizeof(pointerMap))
		    != 5)
	    || (memcmp(pointerMap, remappedPointerMap,
		    sizeof(pointerMap)) != 0)) {
	return 97;
    }
    BrowserClearEventQueue();
    if (!X11WasmQueuePointerEvent(ButtonPress, x11wasm_browserDisplay.rootWindow,
	    Button1, 0, 41, 43, 100)
	    || !BrowserPopMatchingEvent(x11wasm_browserDisplay.rootWindow,
		    ButtonPressMask, &readEvent)
	    || (readEvent.type != ButtonPress)
	    || (readEvent.xbutton.button != Button2)
	    || (readEvent.xbutton.state != 0)
	    || (x11wasm_browserDisplay.pointerState != Button2Mask)) {
	return 108;
    }
    if (!X11WasmQueuePointerEvent(ButtonRelease, x11wasm_browserDisplay.rootWindow,
	    Button1, Button1Mask, 41, 43, 101)
	    || !BrowserPopMatchingEvent(x11wasm_browserDisplay.rootWindow,
		    ButtonReleaseMask, &readEvent)
	    || (readEvent.type != ButtonRelease)
	    || (readEvent.xbutton.button != Button2)
	    || (readEvent.xbutton.state != Button2Mask)
	    || (x11wasm_browserDisplay.pointerState != 0)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 109;
    }
    if ((XSetPointerMapping(display, duplicatePointerMap, 5)
		    != MappingSuccess)
	    || (XGetPointerMapping(display, pointerMap, (int)sizeof(pointerMap))
		    != 5)
	    || (memcmp(pointerMap, remappedPointerMap,
		    sizeof(pointerMap)) != 0)) {
	return 98;
    }
    if ((XSetPointerMapping(display, pointerMap, 4) != MappingSuccess)
	    || (XSetPointerMapping(display, duplicatePointerMap, 0)
		    != MappingSuccess)) {
	return 99;
    }
    pointerMap[0] = Button1;
    pointerMap[1] = Button2;
    pointerMap[2] = Button3;
    pointerMap[3] = Button4;
    pointerMap[4] = Button5;
    BrowserUpdatePointerState(x11wasm_browserDisplay.rootWindow, 5, 7, Button2Mask);
    if ((XSetPointerMapping(display, pointerMap, 5) != MappingBusy)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || (XGetPointerMapping(display, pointerMap, (int)sizeof(pointerMap))
		    != 5)
	    || (memcmp(pointerMap, remappedPointerMap,
		    sizeof(pointerMap)) != 0)) {
	return 107;
    }
    BrowserUpdatePointerState(x11wasm_browserDisplay.rootWindow, 5, 7, 0);
    pointerMap[0] = Button1;
    pointerMap[1] = Button2;
    pointerMap[2] = Button3;
    pointerMap[3] = Button4;
    pointerMap[4] = Button5;
    if (XSetPointerMapping(display, pointerMap, 5) != MappingSuccess) {
	return 100;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XNextEvent(display, &readEvent) != Success)
	    || (readEvent.type != MappingNotify)
	    || (readEvent.xmapping.request != MappingPointer)
	    || (readEvent.xmapping.first_keycode != 0)
	    || (readEvent.xmapping.count != 0)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 106;
    }
    motionEvents = XGetMotionEvents(display, x11wasm_browserDisplay.rootWindow,
	    CurrentTime, CurrentTime, &motionEventCount);
    if ((motionEvents != NULL) || (motionEventCount != 0)) {
	return 101;
    }
    motionWindow = XCreateSimpleWindow(display, x11wasm_browserDisplay.rootWindow,
	    10, 20, 50, 40, 2, 0, 0);
    if (motionWindow == None) {
	return 110;
    }
    if (!X11WasmQueuePointerEvent(MotionNotify, x11wasm_browserDisplay.rootWindow, 0,
	    0, 11, 13, firstMotionTime)
	    || !X11WasmQueuePointerEvent(MotionNotify, x11wasm_browserDisplay.rootWindow,
		    0, 0, 21, 23, secondMotionTime)
	    || !X11WasmQueuePointerEvent(MotionNotify, x11wasm_browserDisplay.rootWindow,
		    0, 0, 10, 25, borderMotionTime)
	    || !X11WasmQueuePointerEvent(MotionNotify, x11wasm_browserDisplay.rootWindow,
		    0, 0, 31, 33, thirdMotionTime)) {
	(void)XDestroyWindow(display, motionWindow);
	return 102;
    }
    motionEventCount = -1;
    motionEvents = XGetMotionEvents(display, x11wasm_browserDisplay.rootWindow,
	    secondMotionTime, thirdMotionTime, &motionEventCount);
    if ((motionEvents == NULL) || (motionEventCount != 3)
	    || (motionEvents[0].time != secondMotionTime)
	    || (motionEvents[0].x != 21) || (motionEvents[0].y != 23)
	    || (motionEvents[1].time != borderMotionTime)
	    || (motionEvents[1].x != 10) || (motionEvents[1].y != 25)
	    || (motionEvents[2].time != thirdMotionTime)
	    || (motionEvents[2].x != 31) || (motionEvents[2].y != 33)) {
	if (motionEvents != NULL) {
	    XFree(motionEvents);
	}
	(void)XDestroyWindow(display, motionWindow);
	return 103;
    }
    XFree(motionEvents);
    motionEvents = NULL;
    motionEventCount = -1;
    motionEvents = XGetMotionEvents(display, motionWindow, secondMotionTime,
	    CurrentTime, &motionEventCount);
    if ((motionEvents == NULL) || (motionEventCount != 3)
	    || (motionEvents[0].time != secondMotionTime)
	    || (motionEvents[0].x != 9) || (motionEvents[0].y != 1)
	    || (motionEvents[1].time != borderMotionTime)
	    || (motionEvents[1].x != -2) || (motionEvents[1].y != 3)
	    || (motionEvents[2].time != thirdMotionTime)
	    || (motionEvents[2].x != 19) || (motionEvents[2].y != 11)) {
	if (motionEvents != NULL) {
	    XFree(motionEvents);
	}
	(void)XDestroyWindow(display, motionWindow);
	return 111;
    }
    XFree(motionEvents);
    motionEvents = NULL;
    motionEventCount = -1;
    motionEvents = XGetMotionEvents(display, x11wasm_browserDisplay.rootWindow,
	    firstMotionTime + 1, secondMotionTime - 1, &motionEventCount);
    if ((motionEvents != NULL) || (motionEventCount != 0)) {
	if (motionEvents != NULL) {
	    XFree(motionEvents);
	}
	(void)XDestroyWindow(display, motionWindow);
	return 104;
    }
    if (XDestroyWindow(display, motionWindow) != Success) {
	return 112;
    }
    BrowserClearEventQueue();

    memset(&firstEvent, 0, sizeof(firstEvent));
    firstEvent.type = ClientMessage;
    firstEvent.xclient.display = display;
    firstEvent.xclient.window = x11wasm_browserDisplay.rootWindow;
    firstEvent.xclient.format = 32;
    firstEvent.xclient.data.l[0] = 1001;

    memset(&secondEvent, 0, sizeof(secondEvent));
    secondEvent.type = ClientMessage;
    secondEvent.xclient.display = display;
    secondEvent.xclient.window = x11wasm_browserDisplay.rootWindow;
    secondEvent.xclient.format = 32;
    secondEvent.xclient.data.l[0] = 1002;

    if (!BrowserEnqueue(&x11wasm_primaryClient, &firstEvent, 0, 0) || !BrowserEnqueue(&x11wasm_primaryClient, &secondEvent, 0, 0)) {
	return 20;
    }
    if ((XEventsQueued(display, QueuedAlready) != 2)
	    || (XPending(display) != 2)) {
	return 21;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XPeekEvent(display, &readEvent) != Success)
	    || (readEvent.type != ClientMessage)
	    || (readEvent.xclient.data.l[0] != 1001)
	    || (XEventsQueued(display, QueuedAlready) != 2)) {
	return 22;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XNextEvent(display, &readEvent) != Success)
	    || (readEvent.type != ClientMessage)
	    || (readEvent.xclient.data.l[0] != 1001)
	    || (XEventsQueued(display, QueuedAlready) != 1)) {
	return 23;
    }
    if ((XPutBackEvent(display, &readEvent) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 2)) {
	return 24;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XNextEvent(display, &readEvent) != Success)
	    || (readEvent.type != ClientMessage)
	    || (readEvent.xclient.data.l[0] != 1001)) {
	return 25;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XNextEvent(display, &readEvent) != Success)
	    || (readEvent.type != ClientMessage)
	    || (readEvent.xclient.data.l[0] != 1002)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 26;
    }
    if ((XPutBackEvent(display, NULL) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 27;
    }
    if (!BrowserEnqueue(&x11wasm_primaryClient, &firstEvent, 0, 0)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || (XSync(display, True) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 28;
    }
    if (!BrowserEnqueue(&x11wasm_primaryClient, &firstEvent, 0, 0)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || (XSync(display, False) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)) {
	return 29;
    }
    BrowserClearEventQueue();

    if (!BrowserEnqueue(&x11wasm_primaryClient, &firstEvent, 0, 0) || !BrowserEnqueue(&x11wasm_primaryClient, &secondEvent, 0, 0)) {
	return 30;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XCheckTypedEvent(display, ClientMessage, &readEvent) != True)
	    || (readEvent.xclient.data.l[0] != 1001)
	    || (XEventsQueued(display, QueuedAlready) != 1)) {
	return 31;
    }
    predicateValue = 1002;
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XCheckIfEvent(display, &readEvent,
		    BrowserTestClientMessageDataPredicate,
		    (XPointer)&predicateValue) != True)
	    || (readEvent.xclient.data.l[0] != 1002)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 32;
    }
    predicateValue = 9999;
    memset(&readEvent, 0x7f, sizeof(readEvent));
    if ((XCheckIfEvent(display, &readEvent,
		    BrowserTestClientMessageDataPredicate,
		    (XPointer)&predicateValue) != False)
	    || (readEvent.type != 0)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 33;
    }

    firstEvent.xclient.window = x11wasm_browserDisplay.rootWindow;
    secondEvent.xclient.window = x11wasm_browserDisplay.rootWindow + 100;
    if (!BrowserEnqueue(&x11wasm_primaryClient, &firstEvent, 0, 0) || !BrowserEnqueue(&x11wasm_primaryClient, &secondEvent, 0, 0)) {
	return 40;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XCheckTypedWindowEvent(display, x11wasm_browserDisplay.rootWindow + 100,
		    ClientMessage, &readEvent) != True)
	    || (readEvent.xclient.data.l[0] != 1002)
	    || (XEventsQueued(display, QueuedAlready) != 1)) {
	return 41;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XCheckTypedWindowEvent(display, x11wasm_browserDisplay.rootWindow + 100,
		    ClientMessage, &readEvent) != False)
	    || (readEvent.type != 0)
	    || (XNextEvent(display, &readEvent) != Success)
	    || (readEvent.xclient.data.l[0] != 1001)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 42;
    }

    firstEvent.xclient.window = x11wasm_browserDisplay.rootWindow;
    secondEvent.xclient.window = x11wasm_browserDisplay.rootWindow;
    if (!BrowserEnqueue(&x11wasm_primaryClient, &firstEvent, 0, 0) || !BrowserEnqueue(&x11wasm_primaryClient, &secondEvent, 0, 0)) {
	return 50;
    }
    predicateValue = 1002;
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XPeekIfEvent(display, &readEvent,
		    BrowserTestClientMessageDataPredicate,
		    (XPointer)&predicateValue) != Success)
	    || (readEvent.xclient.data.l[0] != 1002)
	    || (XEventsQueued(display, QueuedAlready) != 2)) {
	return 51;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XIfEvent(display, &readEvent,
		    BrowserTestClientMessageDataPredicate,
		    (XPointer)&predicateValue) != Success)
	    || (readEvent.xclient.data.l[0] != 1002)
	    || (XEventsQueued(display, QueuedAlready) != 1)) {
	return 52;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XNextEvent(display, &readEvent) != Success)
	    || (readEvent.xclient.data.l[0] != 1001)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 53;
    }

    memset(&exposeEvent, 0, sizeof(exposeEvent));
    BrowserSetCommonEventFields(&exposeEvent, Expose,
	    x11wasm_browserDisplay.rootWindow, CurrentTime);
    exposeEvent.xexpose.window = x11wasm_browserDisplay.rootWindow;
    exposeEvent.xexpose.width = 5;
    exposeEvent.xexpose.height = 7;
    memset(&mapEvent, 0, sizeof(mapEvent));
    BrowserSetCommonEventFields(&mapEvent, MapNotify,
	    x11wasm_browserDisplay.rootWindow, CurrentTime);
    mapEvent.xmap.event = x11wasm_browserDisplay.rootWindow;
    mapEvent.xmap.window = x11wasm_browserDisplay.rootWindow;
    if (!BrowserEnqueue(&x11wasm_primaryClient, &firstEvent, 0, 0) || !BrowserEnqueue(&x11wasm_primaryClient, &exposeEvent, 0, 0)
	    || !BrowserEnqueue(&x11wasm_primaryClient, &mapEvent, 0, 0)) {
	return 60;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XCheckMaskEvent(display, ExposureMask, &readEvent) != True)
	    || (readEvent.type != Expose)
	    || (readEvent.xexpose.width != 5)
	    || (XEventsQueued(display, QueuedAlready) != 2)) {
	return 61;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XCheckWindowEvent(display, x11wasm_browserDisplay.rootWindow,
		    StructureNotifyMask, &readEvent) != True)
	    || (readEvent.type != MapNotify)
	    || (XEventsQueued(display, QueuedAlready) != 1)) {
	return 62;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XCheckWindowEvent(display, x11wasm_browserDisplay.rootWindow,
		    StructureNotifyMask, &readEvent) != False)
	    || (readEvent.type != 0)
	    || (XEventsQueued(display, QueuedAlready) != 1)) {
	return 63;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XNextEvent(display, &readEvent) != Success)
	    || (readEvent.type != ClientMessage)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 64;
    }
    if (!BrowserEnqueue(&x11wasm_primaryClient, &exposeEvent, 0, 0)) {
	return 65;
    }
    memset(&readEvent, 0, sizeof(readEvent));
    if ((XMaskEvent(display, ExposureMask, &readEvent) != Success)
	    || (readEvent.type != Expose)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 66;
    }
    BrowserClearEventQueue();
    return 1;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestGrowingEventQueue(void)
{
    Display *display;
    XEvent event;
    XEvent readEvent;
    long match = 2048;
    int internal;
    int i;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    BrowserClearEventQueue();
    BrowserSetCommonEventFields(&event, ClientMessage,
	    x11wasm_browserDisplay.rootWindow, CurrentTime);
    event.xclient.format = 32;

    for (i = 0; i < 256; i++) {
	event.xclient.data.l[0] = i;
	if (!BrowserEnqueue(&x11wasm_primaryClient, &event, i & 1, 0)) {
	    return 10;
	}
    }
    for (i = 0; i < 129; i++) {
	if (!BrowserPopEvent(&readEvent, &internal)
		|| (readEvent.xclient.data.l[0] != i)
		|| (internal != (i & 1))) {
	    return 11;
	}
    }
    for (i = 256; i < 8193; i++) {
	event.xclient.data.l[0] = i;
	if (!BrowserEnqueue(&x11wasm_primaryClient, &event, i & 1, 0)) {
	    return 12;
	}
    }
    if ((XEventsQueued(display, QueuedAlready) != 8064)
	    || (QLength(display) != 8064)
	    || (XPeekEvent(display, &readEvent) != Success)
	    || (readEvent.xclient.data.l[0] != 129)) {
	return 13;
    }
    if (!XCheckIfEvent(display, &readEvent,
	    BrowserTestClientMessageDataPredicate, (XPointer)&match)
	    || (readEvent.xclient.data.l[0] != match)) {
	return 14;
    }
    XSetSelectionOwner(display, XA_PRIMARY, x11wasm_browserDisplay.rootWindow, CurrentTime);
    if (!BrowserQueueSelectionRequest(&x11wasm_primaryClient, x11wasm_browserDisplay.rootWindow,
	    x11wasm_browserDisplay.rootWindow, XA_PRIMARY, XA_STRING, XA_CUT_BUFFER0,
	    CurrentTime)) {
	return 15;
    }
    BrowserFailQueuedSelectionRequestsForOwner(x11wasm_browserDisplay.rootWindow, XA_PRIMARY);
    BrowserDeleteSelectionOwner(XA_PRIMARY);
    if (!XCheckTypedEvent(display, SelectionNotify, &readEvent)
	    || (readEvent.xselection.property != None)
	    || (readEvent.xselection.requestor != x11wasm_browserDisplay.rootWindow)) {
	return 16;
    }
    BrowserSetCommonEventFields(&event, MapNotify,
	    x11wasm_browserDisplay.rootWindow, CurrentTime);
    event.xmap.event = x11wasm_browserDisplay.rootWindow;
    event.xmap.window = x11wasm_browserDisplay.rootWindow;
    if (!BrowserEnqueue(&x11wasm_primaryClient, &event, 0, 0)
	    || !XCheckWindowEvent(display, x11wasm_browserDisplay.rootWindow,
		    StructureNotifyMask, &readEvent)
	    || (readEvent.type != MapNotify)) {
	return 17;
    }
    for (i = 129; i < 8193; i++) {
	if (i == match) {
	    continue;
	}
	if (!BrowserPopEvent(&readEvent, &internal)
		|| (readEvent.type != ClientMessage)
		|| (readEvent.xclient.data.l[0] != i)
		|| (internal != (i & 1))) {
	    return 18;
	}
    }
    if ((XEventsQueued(display, QueuedAlready) != 0)
	    || (QLength(display) != 0)) {
	return 19;
    }
    return 1;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestPutBackEventQueueGrowth(void)
{
    Display *display;
    XEvent event;
    XEvent readEvent;
    int i;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    BrowserClearEventQueue();
    BrowserSetCommonEventFields(&event, ClientMessage,
	    x11wasm_browserDisplay.rootWindow, CurrentTime);
    event.xclient.format = 32;
    for (i = 0; i < 256; i++) {
	event.xclient.data.l[0] = i;
	if (!BrowserEnqueue(&x11wasm_primaryClient, &event, 0, 0)) {
	    return 10;
	}
    }
    for (i = 1; i <= 4097; i++) {
	event.xclient.data.l[0] = -i;
	if (XPutBackEvent(display, &event) != Success) {
	    return 11;
	}
    }
    if ((XEventsQueued(display, QueuedAlready) != 4353)
	    || (XPeekEvent(display, &readEvent) != Success)
	    || (readEvent.xclient.data.l[0] != -4097)) {
	return 12;
    }
    for (i = 4097; i > 0; i--) {
	if ((XNextEvent(display, &readEvent) != Success)
		|| (readEvent.xclient.data.l[0] != -i)) {
	    return 13;
	}
    }
    for (i = 0; i < 256; i++) {
	if ((XNextEvent(display, &readEvent) != Success)
		|| (readEvent.xclient.data.l[0] != i)) {
	    return 14;
	}
    }
    if (XEventsQueued(display, QueuedAlready) != 0) {
	return 15;
    }
    BrowserClearEventQueue();
    return 1;
}
