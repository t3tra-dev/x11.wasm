#if __has_include(<X11/extensions/XInput.h>)
#include <X11/extensions/XInput.h>
#elif !defined(INPUTEXTENSION)
/* The XTS input helpers take opaque device pointers even in core-only builds. */
typedef struct XTS_OpaqueXDevice XDevice;
#endif
#include_next <Xstlib.h>
