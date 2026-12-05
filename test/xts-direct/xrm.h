#include <sys/types.h>
#include <X11/Xresource.h>

/* XTS writes its temporary databases into this module's private MEMFS. */
static inline const char *outfile(const char *filename)
{
    return filename;
}
