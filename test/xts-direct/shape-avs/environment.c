#include "XtTest.h"

extern const char *TestName;

jmp_buf *xts_avs_child;
int xts_avs_wait_status;

void initconfig(void)
{
    /* The input tests poll MEMFS file descriptors. The error and warning
     * tests redirect stderr to MEMFS and inspect it after the AVS child. */
    if (!strcmp(TestName, "XtAppAddInput") || !strcmp(TestName, "XtAddInput")
            || !strcmp(TestName, "XtAppError") || !strcmp(TestName, "XtError")
            || !strcmp(TestName, "XtAppWarning") || !strcmp(TestName, "XtWarning"))
        config.posix_system = True;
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
