#include "XlibInt.h"

unsigned long
BrowserApplyRasterFunction(
    int function,
    unsigned long source,
    unsigned long dest,
    unsigned int depth)
{
    unsigned long mask = BrowserDepthPlaneMask(depth);

    source &= mask;
    dest &= mask;
    switch (function) {
    case GXclear:		return 0UL;
    case GXand:			return source & dest;
    case GXandReverse:		return source & ~dest;
    case GXcopy:		return source;
    case GXandInverted:		return ~source & dest;
    case GXnoop:		return dest;
    case GXxor:			return source ^ dest;
    case GXor:			return source | dest;
    case GXnor:			return ~(source | dest) & mask;
    case GXequiv:		return ~(source ^ dest) & mask;
    case GXinvert:		return ~dest & mask;
    case GXorReverse:		return source | ~dest;
    case GXcopyInverted:	return ~source & mask;
    case GXorInverted:		return ~source | dest;
    case GXnand:		return ~(source & dest) & mask;
    case GXset:			return mask;
    default:			return source;
    }
}

unsigned long
BrowserApplyPlaneMaskedRasterFunction(
    int function,
    unsigned long source,
    unsigned long dest,
    unsigned int depth,
    unsigned long planeMask)
{
    unsigned long mask = BrowserDepthPlaneMask(depth);
    unsigned long effectivePlaneMask = planeMask & mask;
    unsigned long result = BrowserApplyRasterFunction(function, source, dest,
	    depth) & mask;

    dest &= mask;
    return (result & effectivePlaneMask) | (dest & ~effectivePlaneMask);
}
