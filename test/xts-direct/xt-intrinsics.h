#ifndef X11_WASM_XTS_INTRINSICS_H
#define X11_WASM_XTS_INTRINSICS_H

/* Each purpose starts in a fresh browser instance. Within a purpose the AVS
 * child bodies run sequentially in one Wasm address space. The original
 * parents inspect exit status, counted AVS events and captured files. Tests
 * that need private parent state must preserve the values they observe. */
#include <XtTest.h>
#include "avs-child.h"

#undef KROF
#define KROF(pid) LKROF(pid, MAX_TIME_TO_RUN)

#endif
