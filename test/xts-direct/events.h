#include "visual.h"

/* Fixtures from the pinned XTS source tree. */
typedef struct {
    Window oroot;
    int ox, oy;
    Window nroot;
    int nx, ny;
} PointerPlace;
PointerPlace *warppointer(Display *, Window, int, int);
Bool pointermoved(Display *, PointerPlace *);
void unwarppointer(Display *, PointerPlace *);
Window crechild(Display *, Window, struct area *);
Window creunmapchild(Display *, Window, struct area *);
Colormap makecolmap(Display *, Visual *, int);
Time gettime(Display *);
void regdisable(void);
void regenable(void);
const char *reverttoname(int);

/* The final sentinel in the upstream XSendEvent type table is excluded by
 * its core-event tests. XGE is outside the direct ABI's event range. */
#if defined(T_XSendEvent) && !defined(GenericEvent)
#define GenericEvent 35
#endif

#if defined(T_XCheckIfEvent) || defined(T_XIfEvent) || defined(T_XPeekIfEvent)
typedef Bool (*Predicate)(Display *, XEvent *, XPointer);
#endif

#if defined(T_XGrabKeyboard) || defined(T_XGrabPointer) || defined(T_XGrabButton) || defined(T_XGrabKey)
/* The selected assertions never inject input or modify the modifier map.
 * Device injection helpers appear only in unused upstream helper functions.
 * Leave them undefined so a test requiring XTEST cannot silently use a stub. */
int getkeycode(Display *);
void keypress(Display *, int);
void keyrel(Display *, int);
void modpress(Display *, unsigned int);
void modrel(Display *, unsigned int);
void buttonpress(Display *, unsigned int);
static void restoredevstate(void) {}
#endif

#if defined(T_XSendEvent) || defined(T_XGetInputFocus) || defined(T_XSetInputFocus) || defined(T_XGrabKeyboard) || defined(T_XGrabPointer) || defined(T_XGrabKey)
static Window saved_focus;
static int saved_revert_to;

static void focusstartup(void)
{
    startup();
    if (Dsp) {
        XGetInputFocus(Dsp, &saved_focus, &saved_revert_to);
        XSetInputFocus(Dsp, DefaultRootWindow(Dsp), RevertToPointerRoot, CurrentTime);
        XSync(Dsp, True);
    }
}

static void focuscleanup(void)
{
    if (Dsp) XSetInputFocus(Dsp, saved_focus, saved_revert_to, CurrentTime);
    cleanup();
}
#endif
