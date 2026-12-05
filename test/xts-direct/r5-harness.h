#include "harness.h"
#include <locale.h>
#include <X11/cursorfont.h>
#include <X11/Xproto.h>
#include <r5structs.h>
#include <r5decl.h>
#include <r5.h>

/* R5's discrepancy log belongs to one generated program per Wasm module. */
static char x11wasm_r5_log[DEFBUFSIZ];
void r5_startup(void)
{
    startup();
    regr_buf = buf_next = x11wasm_r5_log;
    buf_size = buf_left = sizeof(x11wasm_r5_log);
}

void r5_cleanup(void)
{
    if (errflg || errcnt) {
        dumpbuf();
        tet_result(TET_FAIL);
    }
    cleanup();
}
