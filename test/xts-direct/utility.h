#include <unistd.h>
#include "visual.h"
#include "pixels.h"

static Region makeregion(void)
{
    Region region = XCreateRegion();
    if (!region)
        delete("XCreateRegion failed");
    return region;
}

const char *contexterrorname(int);
