#include <setjmp.h>
#include <stdlib.h>

extern jmp_buf *xts_avs_child;
_Noreturn void xts_avs_exit(int status);
_Noreturn void __real_exit(int status);

/* The toolkit may terminate the test child after invoking its error handler.
 * Preserve that exit and let the original parent inspect the handler's event. */
_Noreturn void __wrap_exit(int status)
{
    if (xts_avs_child) xts_avs_exit(status);
    __real_exit(status);
}
