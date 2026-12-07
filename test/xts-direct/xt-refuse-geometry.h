#ifndef XTS_XT_REFUSE_GEOMETRY_H
#define XTS_XT_REFUSE_GEOMETRY_H

#include <X11/CompositeP.h>

static int xts_geometry_refusals;

static XtGeometryResult xts_refuse_geometry(Widget child, XtWidgetGeometry *request,
                                            XtWidgetGeometry *reply)
{
    ++xts_geometry_refusals;
    return XtGeometryNo;
}

#endif
