#include "XiInt.h"
#include "XIFeedback.h"
#include <limits.h>

enum { DisplaySymbols = 16, FirstSymbol = 32, LastSymbol = 126 };

typedef struct {
    XKbdFeedbackState keyboard;
    XBellFeedbackState bell;
    XLedFeedbackState leds;
    XPtrFeedbackState pointer;
} DeviceFeedback;

static DeviceFeedback feedback[BROWSER_XI_KEYBOARD + 1];
static Bool initialized;

void BrowserXIResetFeedback(void)
{
    for (size_t i = 0; i < sizeof(feedback) / sizeof(*feedback); i++) {
        feedback[i] = (DeviceFeedback){
            .keyboard = { .class = KbdFeedbackClass, .length = sizeof(XKbdFeedbackState),
                .percent = 50, .pitch = 400, .duration = 100, .global_auto_repeat = AutoRepeatModeOn },
            .bell = { .class = BellFeedbackClass, .length = sizeof(XBellFeedbackState),
                .percent = 50, .pitch = 400, .duration = 100 },
            .leds = { .class = LedFeedbackClass, .length = sizeof(XLedFeedbackState), .led_mask = -1 },
            .pointer = { .class = PtrFeedbackClass, .length = sizeof(XPtrFeedbackState),
                .accelNum = 1, .accelDenom = 1 }
        };
        memset(feedback[i].keyboard.auto_repeats, 0xff, sizeof(feedback[i].keyboard.auto_repeats));
    }
    initialized = True;
}

void BrowserXISwitchCoreFeedback(XID previous, XID next)
{
    if (!initialized) BrowserXIResetFeedback();
    X11WasmDisplayState *core = &x11wasm_browserDisplay;
    if (BrowserXiIsPointer(previous) && BrowserXiIsPointer(next)) {
        XPtrFeedbackState *old = &feedback[previous].pointer, *new = &feedback[next].pointer;
        old->accelNum = core->pointerAccelNumerator;
        old->accelDenom = core->pointerAccelDenominator;
        old->threshold = core->pointerThreshold;
        core->pointerAccelNumerator = new->accelNum;
        core->pointerAccelDenominator = new->accelDenom;
        core->pointerThreshold = new->threshold;
    } else if (BrowserXiIsKeyboard(previous) && BrowserXiIsKeyboard(next)) {
        XKbdFeedbackState *old = &feedback[previous].keyboard, *new = &feedback[next].keyboard;
        old->click = core->keyClickPercent;
        old->percent = core->bellPercent;
        old->pitch = core->bellPitch;
        old->duration = core->bellDuration;
        old->led_mask = core->ledMask;
        old->global_auto_repeat = core->globalAutoRepeat;
        memcpy(old->auto_repeats, core->autoRepeats, sizeof(old->auto_repeats));
        core->keyClickPercent = new->click;
        core->bellPercent = new->percent;
        core->bellPitch = new->pitch;
        core->bellDuration = new->duration;
        core->ledMask = new->led_mask;
        core->globalAutoRepeat = new->global_auto_repeat;
        memcpy(core->autoRepeats, new->auto_repeats, sizeof(core->autoRepeats));
    }
}

XFeedbackState *XGetFeedbackControl(Display *display, XDevice *device, int *count)
{
    BROWSER_XI_REQUEST(display, NULL);
    XID id = device ? device->device_id : 0;
    if (count) *count = 0;
    if (!BrowserXiRequireDevice(display, id, X_GetFeedbackControl)) return NULL;
    if (!initialized) BrowserXIResetFeedback();
    if (BrowserXiIsPointer(id)) {
        XPtrFeedbackState *result = malloc(sizeof(*result));
        if (!result) return NULL;
        *result = feedback[id].pointer;
        if (count) *count = 1;
        return (XFeedbackState *)result;
    }
    if (!BrowserXiIsKeyboard(id)) {
        BrowserXiError(display, BadMatch, id, X_GetFeedbackControl);
        return NULL;
    }
    /* Each Xlib record's length reaches the next record. The supported
     * symbols belong to this allocation, independent of the server state. */
    struct {
        XKbdFeedbackState keyboard;
        XBellFeedbackState bell;
        XLedFeedbackState leds;
        XIntegerFeedbackState integer;
        XStringFeedbackState string;
        KeySym symbols[LastSymbol - FirstSymbol + 1];
    } *result = calloc(1, sizeof(*result));
    if (!result) return NULL;
    result->keyboard = feedback[id].keyboard;
    result->bell = feedback[id].bell;
    result->leds = feedback[id].leds;
    result->integer = (XIntegerFeedbackState){ .class = IntegerFeedbackClass,
        .length = sizeof(result->integer), .resolution = 1, .minVal = INT32_MIN, .maxVal = INT32_MAX };
    result->string = (XStringFeedbackState){ .class = StringFeedbackClass,
        .length = sizeof(result->string) + sizeof(result->symbols), .max_symbols = DisplaySymbols,
        .num_syms_supported = LastSymbol - FirstSymbol + 1, .syms_supported = result->symbols };
    for (int i = 0; i < result->string.num_syms_supported; i++)
        result->symbols[i] = FirstSymbol + i;
    if (count) *count = 5;
    return (XFeedbackState *)result;
}

void XFreeFeedbackList(XFeedbackState *list)
{
    free(list);
}

static int Invalid(Display *display, long value)
{
    return BrowserXiError(display, BadValue, value, X_ChangeFeedbackControl);
}

/* Validate before applying any of the three bell fields. */
static int ChangeBell(Display *display, unsigned long mask, const int *percent, const int *pitch, const int *duration,
        int *base, int *hz, int *ms)
{
    if ((mask & DvPercent) && (*percent < -1 || *percent > 100)) {
        Invalid(display, *percent);
        return 0;
    }
    if ((mask & DvPitch) && *pitch < -1) {
        Invalid(display, *pitch);
        return 0;
    }
    if ((mask & DvDuration) && *duration < -1) {
        Invalid(display, *duration);
        return 0;
    }
    if (mask & DvPercent) *base = *percent == -1 ? 50 : *percent;
    if (mask & DvPitch) *hz = *pitch == -1 ? 400 : *pitch;
    if (mask & DvDuration) *ms = *duration == -1 ? 100 : *duration;
    return 1;
}

static int ChangeKeyboard(Display *display, XID id, unsigned long mask, XKbdFeedbackControl *c)
{
    XKbdFeedbackState *state = &feedback[id].keyboard;
    if ((mask & DvKeyClickPercent) && (c->click < -1 || c->click > 100)) return Invalid(display, c->click);
    /* KEYCODE is an unsigned byte on the wire, including Xlib's -1. */
    unsigned key = (mask & DvKey) ? (unsigned char)c->key : 0;
    if ((mask & DvKey) && key < 8) return Invalid(display, key);
    if ((mask & DvKey) && !(mask & DvAutoRepeatMode))
        return BrowserXiError(display, BadMatch, key, X_ChangeFeedbackControl);
    if ((mask & DvAutoRepeatMode) &&
            (c->auto_repeat_mode < AutoRepeatModeOff || c->auto_repeat_mode > AutoRepeatModeDefault))
        return Invalid(display, c->auto_repeat_mode);
    if (!ChangeBell(display, mask, &c->percent, &c->pitch, &c->duration,
            &state->percent, &state->pitch, &state->duration)) return Success;
    if (mask & DvKeyClickPercent) state->click = c->click == -1 ? 0 : c->click;
    if (mask & DvAutoRepeatMode) {
        int on = c->auto_repeat_mode != AutoRepeatModeOff;
        if (mask & DvKey) {
            unsigned bit = 1u << (key % 8);
            if (on) state->auto_repeats[key / 8] |= bit;
            else state->auto_repeats[key / 8] &= ~bit;
        } else state->global_auto_repeat = on;
    }
    if (mask & (DvLed | DvLedMode)) {
        state->led_mask = (state->led_mask & ~c->led_mask) | (c->led_value & c->led_mask);
        X11WasmJsDeviceFeedback(id, KbdFeedbackClass, state->led_mask, NULL);
    }
    return Success;
}

int XChangeFeedbackControl(Display *display, XDevice *device, unsigned long mask, XFeedbackControl *control)
{
    BROWSER_XI_REQUEST(display, NoSuchExtension);
    XID id = device ? device->device_id : 0;
    if (!BrowserXiRequireDevice(display, id, X_ChangeFeedbackControl)) return Success;
    if (!initialized) BrowserXIResetFeedback();
    if (!control || control->id != 0 ||
            (BrowserXiIsPointer(id) && control->class != PtrFeedbackClass) ||
            (BrowserXiIsKeyboard(id) && control->class == PtrFeedbackClass))
        return BrowserXiError(display, BadMatch, control ? control->id : 0, X_ChangeFeedbackControl);
    switch (control->class) {
    case KbdFeedbackClass:
        return ChangeKeyboard(display, id, mask, (XKbdFeedbackControl *)control);
    case PtrFeedbackClass: {
        XPtrFeedbackControl *c = (XPtrFeedbackControl *)control;
        if ((mask & DvAccelNum) && c->accelNum < -1) return Invalid(display, c->accelNum);
        if ((mask & DvAccelDenom) && (c->accelDenom < -1 || c->accelDenom == 0))
            return Invalid(display, c->accelDenom);
        if ((mask & DvThreshold) && c->threshold < -1) return Invalid(display, c->threshold);
        XPtrFeedbackState *state = &feedback[id].pointer;
        if (mask & DvAccelNum) state->accelNum = c->accelNum == -1 ? 1 : c->accelNum;
        if (mask & DvAccelDenom) state->accelDenom = c->accelDenom == -1 ? 1 : c->accelDenom;
        if (mask & DvThreshold) state->threshold = c->threshold == -1 ? 0 : c->threshold;
        break;
    }
    case StringFeedbackClass: {
        XStringFeedbackControl *c = (XStringFeedbackControl *)control;
        if (c->num_keysyms < 0 || c->num_keysyms > DisplaySymbols)
            return Invalid(display, c->num_keysyms);
        if (!(mask & DvString)) break;
        if (c->num_keysyms && !c->syms_to_display) return Invalid(display, 0);
        char text[DisplaySymbols + 1];
        for (int i = 0; i < c->num_keysyms; i++) {
            KeySym k = c->syms_to_display[i];
            if (k < FirstSymbol || k > LastSymbol)
                return BrowserXiError(display, BadMatch, k, X_ChangeFeedbackControl);
            text[i] = (char)k;
        }
        text[c->num_keysyms] = 0;
        X11WasmJsDeviceFeedback(id, StringFeedbackClass, 0, text);
        break;
    }
    case IntegerFeedbackClass:
        if (mask & DvInteger)
            X11WasmJsDeviceFeedback(id, IntegerFeedbackClass, ((XIntegerFeedbackControl *)control)->int_to_display, NULL);
        break;
    case LedFeedbackClass: {
        XLedFeedbackControl *c = (XLedFeedbackControl *)control;
        XLedFeedbackState *state = &feedback[id].leds;
        if (mask & (DvLed | DvLedMode)) {
            state->led_values = (state->led_values & ~c->led_mask) | (c->led_values & c->led_mask);
            X11WasmJsDeviceFeedback(id, LedFeedbackClass, state->led_values, NULL);
        }
        break;
    }
    case BellFeedbackClass: {
        XBellFeedbackControl *c = (XBellFeedbackControl *)control;
        XBellFeedbackState *state = &feedback[id].bell;
        ChangeBell(display, mask, &c->percent, &c->pitch, &c->duration, &state->percent, &state->pitch, &state->duration);
        break;
    }
    default:
        return BrowserXiError(display, BadMatch, control->class, X_ChangeFeedbackControl);
    }
    return Success;
}

int XDeviceBell(Display *display, XDevice *device, XID class, XID feedbackId, int percent)
{
    BROWSER_XI_REQUEST(display, NoSuchExtension);
    XID id = device ? device->device_id : 0;
    if (!BrowserXiRequireDevice(display, id, X_DeviceBell)) return Success;
    if (!BrowserXiIsKeyboard(id) || (class != KbdFeedbackClass && class != BellFeedbackClass))
        return BrowserXiError(display, BadValue, class, X_DeviceBell);
    if (feedbackId) return BrowserXiError(display, BadValue, feedbackId, X_DeviceBell);
    if (percent < -100 || percent > 100) return BrowserXiError(display, BadValue, percent, X_DeviceBell);
    if (!initialized) BrowserXIResetFeedback();
    XKbdFeedbackState *k = &feedback[id].keyboard;
    XBellFeedbackState *b = &feedback[id].bell;
    int keyboard = class == KbdFeedbackClass;
    int base = keyboard ? k->percent : b->percent;
    X11WasmJsBell(BrowserEffectiveBellPercent(base, percent), keyboard ? k->pitch : b->pitch,
            keyboard ? k->duration : b->duration);
    return Success;
}
