#ifndef X11_WASM_XTS_SHAPE_AVS_H
#define X11_WASM_XTS_SHAPE_AVS_H

#include "harness.h"
#include "../avs-child.h"
#include <unistd.h>

Window avs_xext_init(void);
int check_dec(long expected, long actual, const char *name);
int x_handler(Display *);
int x_unexperr(Display *, XErrorEvent *);
void initconfig(void);

#define AVSXTTIMEOUT 30
#endif
