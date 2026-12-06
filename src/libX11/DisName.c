#include "XlibInt.h"

char *
XDisplayName(
    _Xconst char *displayName)
{
    if (displayName && *displayName) return (char *)displayName;
    char *environment = getenv("DISPLAY");
    return environment && *environment ? environment : "browser";
}
