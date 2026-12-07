#ifndef X11_WASM_XTS_AVS_CHILD_H
#define X11_WASM_XTS_AVS_CHILD_H

#include <emscripten.h>
#include <setjmp.h>

extern jmp_buf *xts_avs_child;
extern int xts_avs_wait_status;
extern int xt_tomultiple; /* mc defines the AVS timeout multiplier per test program. */
_Noreturn void xts_avs_exit(int status);
void xts_avs_check_timeout(double started, int seconds);

/* These AVS parent branches only wait and inspect the child's status and
 * counters. Give nested children independent exit points. An uncaught Wasm
 * trap still rejects the browser test and the browser bounds a hung child. */
#undef FORK
#undef LKROF
#undef KROF2
#undef KROF3
#define FORK(pid) do { \
    const int parent_multiplier = xt_tomultiple; \
    const double xts_started = emscripten_get_now(); \
    jmp_buf child; \
    jmp_buf *parent = xts_avs_child; \
    xts_avs_child = &child; \
    (pid) = 0; \
    if (setjmp(child) == 0) {
#define XTS_AVS_WAIT(pid, timeout) \
        xts_avs_exit(0); \
    } \
    (void)(pid); \
    xts_avs_child = parent; \
    xt_tomultiple = parent_multiplier; \
    xts_avs_check_timeout(xts_started, timeout);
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
