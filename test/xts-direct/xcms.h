#include <X11/Xcms.h>

/* The R5 step function emits a diagnostic trace for the current test. */
void step(const char *message)
{
    tet_infoline(message);
}
