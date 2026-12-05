#ifndef INPUTEXTENSION
/* The XTS input helpers take opaque device pointers even in core-only builds. */
typedef struct XTS_OpaqueXDevice XDevice;
#endif
#include_next <Xstlib.h>
