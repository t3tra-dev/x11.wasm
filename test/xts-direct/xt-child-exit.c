#include <setjmp.h>
#include <stdlib.h>
#include <tet_api.h>

extern jmp_buf *xts_avs_child;
extern jmp_buf *xts_xt_error_target;
_Noreturn void xts_avs_exit(int status);
_Noreturn void __real_exit(int status);

/* The toolkit may terminate the test child after invoking its error handler.
 * Preserve that exit and let the original parent inspect the handler's event. */
_Noreturn void __wrap_exit(int status)
{
    if (xts_avs_child) {
        if (xts_xt_error_target) {
            /* The expected user handler resumes the guarded call itself. */
            tet_infoline("Xt exited before the registered error handler resumed the test");
            tet_result(TET_FAIL);
        }
        xts_avs_exit(status);
    }
    __real_exit(status);
}
