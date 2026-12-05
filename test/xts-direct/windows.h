#ifndef X11_WASM_XTS_WINDOWS_H
#define X11_WASM_XTS_WINDOWS_H

#include "visual.h"

/* Fixture implementations are linked from the pinned XTS sources. */
struct buildtree {
    char *name, *pname;
    Window wid;
    struct buildtree *parent;
    unsigned long uflags, opts;
    int num, x, y;
    unsigned int width, height, borderwidth;
};
struct valname { int val; const char *name; };
struct buildtree *btwtobtp(struct buildtree *, Window);
struct buildtree *btntobtp(struct buildtree *, const char *);
struct buildtree *buildtree(Display *, Window, const char **, int);
Window btntow(struct buildtree *, const char *);
union regtypes;
void regid(Display *, union regtypes *, int);
#define REG_WINDOW 1
#define REG_PIXMAP 2
Window crechild(Display *, Window, struct area *);
Window creunmapchild(Display *, Window, struct area *);
int stackorder(Display *, Window);
Time gettime(Display *);
Colormap makecolmap(Display *, Visual *, int);
Colormap badcolormap(Display *, Window);
int samehost(XHostAddress *, XHostAddress *);
void regdisable(void);
void regenable(void);
struct PointerPlace;
struct PointerPlace *warppointer(Display *, Window, int, int);

#include <unistd.h>
static void reset_delay(void) { sleep(config.reset_delay); }
static void cancelrest(const char *reason) { delete("%s", reason); }
static Drawable makewinpos(Display *display, XVisualInfo *visual, int x, int y)
{
    struct area area = {x, y, W_STDWIDTH, W_STDHEIGHT};
    return visual->visual ? mkwin(display, visual, &area, True) : makepixm(display, visual);
}
const char *classname(int);
const char *bitgravityname(int);
const char *wingravityname(int);
const char *backingstorename(int);
const char *eventmaskname(unsigned long);

static Drawable defdraw(Display *display, int flags)
{
    XVisualInfo *visual;
    resetvinf(flags);
    while (nextvinf(&visual)) {
        if (visual->visual == DefaultVisual(display, visual->screen))
            return makewin(display, visual);
    }
    delete("No default visual was found");
    return None;
}

#endif
