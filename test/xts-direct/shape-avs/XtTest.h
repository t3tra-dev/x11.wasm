#ifndef X11_WASM_XTS_SHAPE_AVS_H
#define X11_WASM_XTS_SHAPE_AVS_H

#include "harness.h"
#include <setjmp.h>
#include <unistd.h>

Window avs_xext_init(void);
int check_dec(long expected, long actual, const char *name);
int x_handler(Display *);
int x_unexperr(Display *, XErrorEvent *);
void initconfig(void);

extern jmp_buf *xts_shape_child;
_Noreturn void xts_shape_exit(int status);

/* Each SHAPE purpose runs in a fresh browser page and Wasm instance, with
 * the same 30-second watchdog as AVS. In these purposes each parent only
 * waits for its child and records a verdict. Keep a separate exit point for
 * both the outer mc wrapper and the inner AVS test body. */
#define AVSXTTIMEOUT 30
#define FORK(pid) do { \
    jmp_buf child; \
    jmp_buf *parent = xts_shape_child; \
    xts_shape_child = &child; \
    (pid) = 0; \
    if (setjmp(child) == 0) {
#define LKROF(pid, timeout) } \
    (void)(pid); (void)(timeout); \
    xts_shape_child = parent; \
} while (0)

/* AVS helpers report a TET result before exiting their child. */
#define exit(status) xts_shape_exit(status)
#endif
