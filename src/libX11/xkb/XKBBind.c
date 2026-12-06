#include "XlibInt.h"

KeySym XkbKeycodeToKeysym(Display *display,
#if NeedWidePrototypes
    unsigned int keycode,
#else
    KeyCode keycode,
#endif
    int group, int level)
{
    if (group != 0) {
	return NoSymbol;
    }
    return XKeycodeToKeysym(display, keycode, level);
}
