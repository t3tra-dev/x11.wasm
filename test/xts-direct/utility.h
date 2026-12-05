#include "visual.h"

static Region makeregion(void)
{
    Region region = XCreateRegion();
    if (!region)
        delete("XCreateRegion failed");
    return region;
}

static const char *contexterrorname(int status)
{
    switch (status) {
    case XCSUCCESS: return "XCSUCCESS";
    case XCNOMEM: return "XCNOMEM";
    case XCNOENT: return "XCNOENT";
    default: return "Unknown context error";
    }
}
