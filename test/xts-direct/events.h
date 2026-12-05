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

int getkeycode(Display *);
void keypress(Display *, int);
void keyrel(Display *, int);
void modpress(Display *, unsigned int);
void modrel(Display *, unsigned int);
void buttonpress(Display *, unsigned int);
void buttonrel(Display *, unsigned int);
void restoredevstate(void);
int noext(int);
int nbuttons(void);
const char *alloweventmodename(int);
