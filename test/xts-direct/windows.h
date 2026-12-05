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
#define BT_UNMAP 1
struct valname { int val; const char *name; };
struct buildtree *btwtobtp(struct buildtree *, Window);
struct buildtree *btntobtp(struct buildtree *, const char *);
struct buildtree *buildtree(Display *, Window, const char **, int);
Window btntow(struct buildtree *, const char *);
union regtypes;
void regid(Display *, union regtypes *, int);
#define REG_WINDOW 1
#define REG_PIXMAP 2
int stackorder(Display *, Window);
Time gettime(Display *);
Colormap makecolmap(Display *, Visual *, int);
Colormap badcolormap(Display *, Window);
int Errnum; /* Upstream pixel mismatch diagnostic counter. */
void setforexpose(Display *, Window);
Status exposecheck(Display *, Window);
int samehost(XHostAddress *, XHostAddress *);
void regdisable(void);
void regenable(void);
Cursor makecur(Display *);
Cursor makecur2(Display *);
int curofwin(Display *, Cursor, Window);
int spriteiswin(Display *, Window);
int noext(int);
struct PointerPlace;
struct PointerPlace *warppointer(Display *, Window, int, int);

#include <unistd.h>
static void reset_delay(void) { sleep(config.reset_delay); }
/* Each page runs one purpose; a failed setup deletes that purpose. */
static void cancelrest(const char *reason) { delete("%s", reason); }
const char *classname(int);
const char *bitgravityname(int);
const char *wingravityname(int);
const char *backingstorename(int);
const char *eventmaskname(unsigned long);

#endif
