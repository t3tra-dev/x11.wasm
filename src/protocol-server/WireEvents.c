#include "browser/XInputHooks.h"
#include "WireInt.h"
#include "browser/WindowShape.h"

/* Xlib fields can be wider than their wire representations. Decode signed
 * coordinates explicitly and never cast unaligned network data to a struct. */
int WireEvent(X11WasmWire *w, unsigned char *p, XEvent *e, int encode)
{
    if (encode) {
        memset(p, 0, 32);
        p[0] = e->type | (e->xany.send_event ? 0x80 : 0);
        WirePut16(w, p + 2, e->xany.serial);
    } else {
        memset(e, 0, sizeof(*e));
        e->type = p[0] & 0x7f;
        e->xany.send_event = (p[0] & 0x80) != 0;
        e->xany.display = w->display;
    }
#define BYTE_AT(offset, member)                                                                    \
    do {                                                                                           \
        if (encode)                                                                                \
            p[offset] = e->member;                                                                 \
        else                                                                                       \
            e->member = p[offset];                                                                 \
    } while (0)
#define WORD_AT(offset, member)                                                                    \
    do {                                                                                           \
        if (encode)                                                                                \
            WirePut16(w, p + offset, e->member);                                                   \
        else                                                                                       \
            e->member = WireU16(w, p + offset);                                                    \
    } while (0)
#define COORD_AT(offset, member)                                                                   \
    do {                                                                                           \
        if (encode)                                                                                \
            WirePut16(w, p + offset, e->member);                                                   \
        else                                                                                       \
            e->member = (int16_t)WireU16(w, p + offset);                                           \
    } while (0)
#define LONG_AT(offset, member)                                                                    \
    do {                                                                                           \
        if (encode)                                                                                \
            WirePut32(w, p + offset, e->member);                                                   \
        else                                                                                       \
            e->member = WireU32(w, p + offset);                                                    \
    } while (0)
    switch (e->type) {
    case KeyPress:
    case KeyRelease:
        BYTE_AT(1, xkey.keycode);
        LONG_AT(4, xkey.time);
        LONG_AT(8, xkey.root);
        LONG_AT(12, xkey.window);
        LONG_AT(16, xkey.subwindow);
        COORD_AT(20, xkey.x_root);
        COORD_AT(22, xkey.y_root);
        COORD_AT(24, xkey.x);
        COORD_AT(26, xkey.y);
        WORD_AT(28, xkey.state);
        BYTE_AT(30, xkey.same_screen);
        break;
    case ButtonPress:
    case ButtonRelease:
        BYTE_AT(1, xbutton.button);
        LONG_AT(4, xbutton.time);
        LONG_AT(8, xbutton.root);
        LONG_AT(12, xbutton.window);
        LONG_AT(16, xbutton.subwindow);
        COORD_AT(20, xbutton.x_root);
        COORD_AT(22, xbutton.y_root);
        COORD_AT(24, xbutton.x);
        COORD_AT(26, xbutton.y);
        WORD_AT(28, xbutton.state);
        BYTE_AT(30, xbutton.same_screen);
        break;
    case MotionNotify:
        BYTE_AT(1, xmotion.is_hint);
        LONG_AT(4, xmotion.time);
        LONG_AT(8, xmotion.root);
        LONG_AT(12, xmotion.window);
        LONG_AT(16, xmotion.subwindow);
        COORD_AT(20, xmotion.x_root);
        COORD_AT(22, xmotion.y_root);
        COORD_AT(24, xmotion.x);
        COORD_AT(26, xmotion.y);
        WORD_AT(28, xmotion.state);
        BYTE_AT(30, xmotion.same_screen);
        break;
    case EnterNotify:
    case LeaveNotify:
        BYTE_AT(1, xcrossing.detail);
        LONG_AT(4, xcrossing.time);
        LONG_AT(8, xcrossing.root);
        LONG_AT(12, xcrossing.window);
        LONG_AT(16, xcrossing.subwindow);
        COORD_AT(20, xcrossing.x_root);
        COORD_AT(22, xcrossing.y_root);
        COORD_AT(24, xcrossing.x);
        COORD_AT(26, xcrossing.y);
        WORD_AT(28, xcrossing.state);
        BYTE_AT(30, xcrossing.mode);
        if (encode)
            p[31] = (e->xcrossing.same_screen ? 2 : 0) | !!e->xcrossing.focus;
        else {
            e->xcrossing.same_screen = !!(p[31] & 2);
            e->xcrossing.focus = p[31] & 1;
        }
        break;
    case FocusIn:
    case FocusOut:
        BYTE_AT(1, xfocus.detail);
        LONG_AT(4, xfocus.window);
        BYTE_AT(8, xfocus.mode);
        break;
    case KeymapNotify:
        if (encode)
            memcpy(p + 1, e->xkeymap.key_vector + 1, 31);
        else
            memcpy(e->xkeymap.key_vector + 1, p + 1, 31);
        break;
    case Expose:
        LONG_AT(4, xexpose.window);
        WORD_AT(8, xexpose.x);
        WORD_AT(10, xexpose.y);
        WORD_AT(12, xexpose.width);
        WORD_AT(14, xexpose.height);
        WORD_AT(16, xexpose.count);
        break;
    case GraphicsExpose:
        LONG_AT(4, xgraphicsexpose.drawable);
        WORD_AT(8, xgraphicsexpose.x);
        WORD_AT(10, xgraphicsexpose.y);
        WORD_AT(12, xgraphicsexpose.width);
        WORD_AT(14, xgraphicsexpose.height);
        WORD_AT(16, xgraphicsexpose.minor_code);
        WORD_AT(18, xgraphicsexpose.count);
        BYTE_AT(20, xgraphicsexpose.major_code);
        break;
    case NoExpose:
        LONG_AT(4, xnoexpose.drawable);
        WORD_AT(8, xnoexpose.minor_code);
        BYTE_AT(10, xnoexpose.major_code);
        break;
    case VisibilityNotify:
        LONG_AT(4, xvisibility.window);
        BYTE_AT(8, xvisibility.state);
        break;
    case CreateNotify:
        LONG_AT(4, xcreatewindow.parent);
        LONG_AT(8, xcreatewindow.window);
        COORD_AT(12, xcreatewindow.x);
        COORD_AT(14, xcreatewindow.y);
        WORD_AT(16, xcreatewindow.width);
        WORD_AT(18, xcreatewindow.height);
        WORD_AT(20, xcreatewindow.border_width);
        BYTE_AT(22, xcreatewindow.override_redirect);
        break;
    case DestroyNotify:
        LONG_AT(4, xdestroywindow.event);
        LONG_AT(8, xdestroywindow.window);
        break;
    case UnmapNotify:
        LONG_AT(4, xunmap.event);
        LONG_AT(8, xunmap.window);
        BYTE_AT(12, xunmap.from_configure);
        break;
    case MapNotify:
        LONG_AT(4, xmap.event);
        LONG_AT(8, xmap.window);
        BYTE_AT(12, xmap.override_redirect);
        break;
    case MapRequest:
        LONG_AT(4, xmaprequest.parent);
        LONG_AT(8, xmaprequest.window);
        break;
    case ReparentNotify:
        LONG_AT(4, xreparent.event);
        LONG_AT(8, xreparent.window);
        LONG_AT(12, xreparent.parent);
        COORD_AT(16, xreparent.x);
        COORD_AT(18, xreparent.y);
        BYTE_AT(20, xreparent.override_redirect);
        break;
    case ConfigureNotify:
        LONG_AT(4, xconfigure.event);
        LONG_AT(8, xconfigure.window);
        LONG_AT(12, xconfigure.above);
        COORD_AT(16, xconfigure.x);
        COORD_AT(18, xconfigure.y);
        WORD_AT(20, xconfigure.width);
        WORD_AT(22, xconfigure.height);
        WORD_AT(24, xconfigure.border_width);
        BYTE_AT(26, xconfigure.override_redirect);
        break;
    case ConfigureRequest:
        BYTE_AT(1, xconfigurerequest.detail);
        LONG_AT(4, xconfigurerequest.parent);
        LONG_AT(8, xconfigurerequest.window);
        LONG_AT(12, xconfigurerequest.above);
        COORD_AT(16, xconfigurerequest.x);
        COORD_AT(18, xconfigurerequest.y);
        WORD_AT(20, xconfigurerequest.width);
        WORD_AT(22, xconfigurerequest.height);
        WORD_AT(24, xconfigurerequest.border_width);
        WORD_AT(26, xconfigurerequest.value_mask);
        break;
    case GravityNotify:
        LONG_AT(4, xgravity.event);
        LONG_AT(8, xgravity.window);
        COORD_AT(12, xgravity.x);
        COORD_AT(14, xgravity.y);
        break;
    case ResizeRequest:
        LONG_AT(4, xresizerequest.window);
        WORD_AT(8, xresizerequest.width);
        WORD_AT(10, xresizerequest.height);
        break;
    case CirculateNotify:
        LONG_AT(4, xcirculate.event);
        LONG_AT(8, xcirculate.window);
        BYTE_AT(16, xcirculate.place);
        break;
    case CirculateRequest:
        LONG_AT(4, xcirculaterequest.parent);
        LONG_AT(8, xcirculaterequest.window);
        BYTE_AT(16, xcirculaterequest.place);
        break;
    case PropertyNotify:
        LONG_AT(4, xproperty.window);
        LONG_AT(8, xproperty.atom);
        LONG_AT(12, xproperty.time);
        BYTE_AT(16, xproperty.state);
        break;
    case SelectionClear:
        LONG_AT(4, xselectionclear.time);
        LONG_AT(8, xselectionclear.window);
        LONG_AT(12, xselectionclear.selection);
        break;
    case SelectionRequest:
        LONG_AT(4, xselectionrequest.time);
        LONG_AT(8, xselectionrequest.owner);
        LONG_AT(12, xselectionrequest.requestor);
        LONG_AT(16, xselectionrequest.selection);
        LONG_AT(20, xselectionrequest.target);
        LONG_AT(24, xselectionrequest.property);
        break;
    case SelectionNotify:
        LONG_AT(4, xselection.time);
        LONG_AT(8, xselection.requestor);
        LONG_AT(12, xselection.selection);
        LONG_AT(16, xselection.target);
        LONG_AT(20, xselection.property);
        break;
    case ColormapNotify:
        LONG_AT(4, xcolormap.window);
        LONG_AT(8, xcolormap.colormap);
        BYTE_AT(12, xcolormap.new);
        BYTE_AT(13, xcolormap.state);
        break;
    case ClientMessage:
        BYTE_AT(1, xclient.format);
        LONG_AT(4, xclient.window);
        LONG_AT(8, xclient.message_type);
        if (e->xclient.format == 8) {
            if (encode)
                memcpy(p + 12, e->xclient.data.b, 20);
            else
                memcpy(e->xclient.data.b, p + 12, 20);
        } else if (e->xclient.format == 16) {
            for (int i = 0; i < 10; i++)
                WORD_AT((12 + 2 * i), xclient.data.s[i]);
        } else if (e->xclient.format == 32) {
            for (int i = 0; i < 5; i++)
                LONG_AT((12 + 4 * i), xclient.data.l[i]);
        } else
            return 0;
        break;
    case X11_WASM_SHAPE_EVENT_BASE: {
        const BrowserShapeHooks *hooks = BrowserGetShapeHooks();
        if (!hooks) return 0;
        hooks->wireEvent(w, p, e, encode);
        break;
    }
    case MappingNotify:
        BYTE_AT(4, xmapping.request);
        BYTE_AT(5, xmapping.first_keycode);
        BYTE_AT(6, xmapping.count);
        break;
    default:
        return 0;
    }
    return 1;
}

void WireDrainEvents(X11WasmWire *w)
{
    if (!w->display || !w->ready)
        return;
    XEvent event;
    unsigned char packet[32];
    const BrowserXInputHooks *xi = BrowserXInputExtension();
    while (BrowserTakeQueuedEvent(w->display, NULL, NULL, 1, &event, NULL, NULL)) {
        if (xi && xi->writeEvent(w, &event)) {
            if (w->failed) break;
            continue;
        }
        if (WireEvent(w, packet, &event, 1) && !WireAppend(&w->output, packet, sizeof(packet))) {
            w->failed = 1;
            break;
        }
    }
}
