#include "XlibInt.h"

int
XFree(
    void *data)
{
    if (data != NULL) {
	ckfree(data);
    }
    return Success;
}
