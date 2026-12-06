#include "XlibInt.h"

Status
XStringListToTextProperty(
    char **list,
    int count,
    XTextProperty *textPropReturn)
{
    return (BrowserRawTextListToTextProperty(list, count, XA_STRING,
	    textPropReturn) == Success) ? True : False;
}
