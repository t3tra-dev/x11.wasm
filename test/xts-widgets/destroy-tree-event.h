#include <XtTest.h>

static void destroy_tree_event(Widget widget, XtPointer closure, XEvent *event,
                               Boolean *continue_dispatch)
{
    (void)continue_dispatch;
    DestroyTree(widget, closure, (XtPointer)event);
}
