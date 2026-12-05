#include <X11/Xcms.h>

/* The R5 step function emits a diagnostic trace for the current test. */
void step(const char *message)
{
    tet_infoline(message);
}

/* These AVS programs otherwise report PASS after skipping their service call. */
static void xcms_startup(void)
{
    r5_startup();
    if (!Dsp) return;
    const int visual_class = DefaultVisual(Dsp, DefaultScreen(Dsp))->class;
    if (visual_class == StaticColor || visual_class == StaticGray || visual_class == TrueColor) {
        unsupported("The Xcms AVS purposes require a writable default visual");
    }
}

#define r5_startup xcms_startup
