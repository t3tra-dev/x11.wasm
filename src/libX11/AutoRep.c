#include "XlibInt.h"

int
XAutoRepeatOff(
    Display *display)
{
    XKeyboardControl values;

    memset(&values, 0, sizeof(values));
    values.auto_repeat_mode = AutoRepeatModeOff;
    return XChangeKeyboardControl(display, KBAutoRepeatMode, &values);
}

int
XAutoRepeatOn(
    Display *display)
{
    XKeyboardControl values;

    memset(&values, 0, sizeof(values));
    values.auto_repeat_mode = AutoRepeatModeOn;
    return XChangeKeyboardControl(display, KBAutoRepeatMode, &values);
}
