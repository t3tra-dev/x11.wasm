#ifndef X11_WASM_XTS_HARNESS_H
#define X11_WASM_XTS_HARNESS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xresource.h>
#include <X11/keysym.h>
#include <X11/Xatom.h>
#include <tet_api.h>
#include <xtest.h>
#include "fixtures.h"

extern Display *Dsp;
extern Window Win, ErrdefWindow;
extern Drawable ErrdefDrawable;
extern GC ErrdefGC;
extern Colormap ErrdefColormap;
extern Pixmap ErrdefPixmap;
extern Atom ErrdefAtom;
extern Cursor ErrdefCursor;
extern Font ErrdefFont;

#ifdef XTS_INPUT_FIXTURES
void xts_xi_startup(Display *);
#endif
void startup(void);
void cleanup(void);
void focusstartup(void);
void focuscleanup(void);
void rmstartup(void);
void tpstartup(void);
void tpcleanup(void);
void report(const char *, ...);
void trace(const char *, ...);
void check(const char *, ...);
void debug(int, const char *, ...);
void report_assertion(const char *);
void report_strategy(const char *);
void report_purpose(int);
void pfcount(int, int);
/* Match the public symbol used by the upstream fixture library. */
#define delete xts_delete
void delete(const char *, ...);
int isdeleted(void);
int atov(char *);
void notinuse(const char *, ...);
void untested(const char *, ...);
void unsupported(const char *, ...);
void _startcall(Display *);
void _endcall(Display *);
void startcall(Display *);
void endcall(Display *);
void reseterr(void);
int error_status(Display *, XErrorEvent *);
int geterr(void);
int getbadvalue(void);
int unexp_err(Display *, XErrorEvent *);
const char *errorname(int);
const char *eventname(int);
const char *atomname(int);
const char *boolname(int);
const char *mapstatename(int);
const char *grabreplyname(int);
const char *displayclassname(int);
int checkevent(XEvent *, XEvent *);
/* Size of the test vectors filled by the upstream notmember helpers. */
#define NM_LEN 4
int notmember(int *, int, long *);
int notmaskmember(unsigned long *, int, unsigned long *);
#define xt_strdup strdup
/* The browser resumes the Xst parent in a fresh instance for its next child. */
void xts_next_child_instance(void);
int xts_current_verdict(void);

#endif
