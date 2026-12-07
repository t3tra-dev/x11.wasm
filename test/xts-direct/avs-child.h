#ifndef X11_WASM_XTS_AVS_CHILD_H
#define X11_WASM_XTS_AVS_CHILD_H

#include <setjmp.h>

extern jmp_buf *xts_avs_child;
_Noreturn void xts_avs_exit(int status);

/* Each selected AVS purpose runs in a fresh browser page and Wasm instance, with
 * the same 30-second watchdog as AVS. In these purposes each parent only
 * waits for its child and records a verdict. Keep a separate exit point for
 * both the outer mc wrapper and the inner AVS test body. */
#undef FORK
#undef LKROF
#define FORK(pid) do { \
    jmp_buf child; \
    jmp_buf *parent = xts_avs_child; \
    xts_avs_child = &child; \
    (pid) = 0; \
    if (setjmp(child) == 0) {
#define LKROF(pid, timeout) } \
    (void)(pid); (void)(timeout); \
    xts_avs_child = parent; \
} while (0)

/* AVS helpers report a TET result before exiting their child. */
#define exit(status) xts_avs_exit(status)
#endif
