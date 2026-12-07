#ifndef X11_WASM_XTS_AVS_CHILD_H
#define X11_WASM_XTS_AVS_CHILD_H

#include <setjmp.h>

extern jmp_buf *xts_avs_child;
extern int xts_avs_wait_status;
_Noreturn void xts_avs_exit(int status);

/* These AVS parent branches only wait and inspect the child's status and
 * counters. Give nested children independent exit points. An uncaught Wasm
 * trap still rejects the browser test and the browser bounds a hung child. */
#undef FORK
#undef LKROF
#undef KROF2
#undef KROF3
#define FORK(pid) do { \
    jmp_buf child; \
    jmp_buf *parent = xts_avs_child; \
    xts_avs_child = &child; \
    (pid) = 0; \
    if (setjmp(child) == 0) {
#define XTS_AVS_WAIT(pid, timeout) \
        xts_avs_exit(0); \
    } \
    (void)(pid); (void)(timeout); \
    xts_avs_child = parent;
#define LKROF(pid, timeout) \
    XTS_AVS_WAIT(pid, timeout) \
} while (0)
#define KROF3(pid, status, timeout) \
    XTS_AVS_WAIT(pid, timeout) \
    (status) = xts_avs_wait_status; \
} while (0);
#define KROF2(pid, status) KROF3(pid, status, MAX_TIME_TO_RUN)

#define exit(status) xts_avs_exit(status)
#endif
