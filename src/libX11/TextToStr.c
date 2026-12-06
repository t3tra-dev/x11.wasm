#include "XlibInt.h"

void
XFreeStringList(
    char **list)
{
    (void)XFreeFontNames(list);
}

Status
XTextPropertyToStringList(
    XTextProperty *textProp,
    char ***listReturn,
    int *countReturn)
{
    if ((textProp == NULL) || (textProp->encoding != XA_STRING)) {
	return False;
    }
    return BrowserTextPropertyToStringList(textProp, listReturn, countReturn);
}
