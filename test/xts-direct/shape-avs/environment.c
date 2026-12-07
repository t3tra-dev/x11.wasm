#include "XtTest.h"

jmp_buf *xts_avs_child;
int xts_avs_wait_status;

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
    xts_avs_wait_status = (status & 0xff) << 8;
    longjmp(*xts_avs_child, 1);
}
