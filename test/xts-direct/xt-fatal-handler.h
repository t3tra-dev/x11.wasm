#ifndef XTS_DIRECT_XT_FATAL_HANDLER_H
#define XTS_DIRECT_XT_FATAL_HANDLER_H

#include <setjmp.h>

static jmp_buf *xts_xt_error_target;

static _Noreturn void xts_resume_after_xt_error(void)
{
    if (xts_xt_error_target)
        longjmp(*xts_xt_error_target, 1);
    tet_infoline("Unexpected Xt error outside the call under test");
    tet_result(TET_FAIL);
    exit(1);
}

/* Xt error handlers may exit or longjmp. Keep the original AVS assertions
 * that inspect the callback's observations after the triggering call. */
#define XTS_CATCH_XT_ERROR(statement) do {          \
    jmp_buf target;                                 \
    jmp_buf *previous = xts_xt_error_target;        \
    xts_xt_error_target = &target;                  \
    if (setjmp(target) == 0) { statement; }         \
    xts_xt_error_target = previous;                 \
} while (0)
#endif
