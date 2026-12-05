#ifndef X11_WASM_XTS_WINDOWS_H
#define X11_WASM_XTS_WINDOWS_H

#include "visual.h"

/* Fixture implementations are linked from the pinned XTS sources. */
struct buildtree;
struct buildtree *buildtree(Display *, Window, const char **, int);
Window btntow(struct buildtree *, const char *);
union regtypes;
void regid(Display *, union regtypes *, int);
#define REG_WINDOW 1
#define REG_PIXMAP 2
int stackorder(Display *, Window);
const char *classname(int);
const char *bitgravityname(int);
const char *wingravityname(int);
const char *backingstorename(int);
const char *eventmaskname(unsigned long);

#endif
