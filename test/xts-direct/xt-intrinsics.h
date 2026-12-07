#ifndef X11_WASM_XTS_INTRINSICS_H
#define X11_WASM_XTS_INTRINSICS_H

/* Keep the upstream declarations for the AVS widgets, helpers and assertions.
 * Tests run in separate browser instances. The mc wrapper's parent only waits
 * for its isolated child, whose TET results are reported by our normal runner. */
#include <XtTest.h>
#include "avs-child.h"

#undef KROF
#define KROF(pid) LKROF(pid, MAX_TIME_TO_RUN)

#endif
