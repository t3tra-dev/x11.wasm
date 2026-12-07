#include "XtTest.h"
#include <signal.h>

extern const char *TestName;

jmp_buf *xts_avs_child;
jmp_buf *xts_xt_error_target;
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
    /* Leaving the child also leaves any active call under test. */
    xts_xt_error_target = NULL;
    xts_avs_wait_status = (status & 0xff) << 8;
    longjmp(*xts_avs_child, 1);
}

/* Native AVS wait_for kills an overdue child and records a TET failure. A
 * browser runner can also terminate a hung instance outside the Wasm thread. */
void xts_avs_check_timeout(double started, int seconds)
{
    if (seconds > 0 && emscripten_get_now() - started >= 1000.0 * seconds) {
        char message[96];
        snprintf(message, sizeof(message), "ERROR: AVS child exceeded the %d second timeout", seconds);
        tet_infoline(message);
        tet_result(TET_FAIL);
        xts_avs_wait_status = SIGKILL;
    }
}
