#include "XtTest.h"

jmp_buf *xts_avs_child;

void initconfig(void)
{
    if (setenv("DISPLAY", config.display, 1) != 0) {
        tet_infoline("Could not configure DISPLAY for the AVS test");
        tet_result(TET_UNRESOLVED);
        xts_avs_exit(1);
    }
}

_Noreturn void xts_avs_exit(int status)
{
    if (!xts_avs_child) abort();
    /* LKROF waits for a child and discards its exit status. */
    (void)status;
    longjmp(*xts_avs_child, 1);
}
