#include "XtTest.h"

jmp_buf *xts_shape_child;

void initconfig(void)
{
    if (setenv("DISPLAY", config.display, 1) != 0) {
        tet_infoline("Could not configure DISPLAY for SHAPE");
        tet_result(TET_UNRESOLVED);
        xts_shape_exit(1);
    }
}

_Noreturn void xts_shape_exit(int status)
{
    if (!xts_shape_child) abort();
    /* LKROF waits for a child and discards its exit status. */
    (void)status;
    longjmp(*xts_shape_child, 1);
}
