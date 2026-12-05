#include <X11/extensions/XInput.h>
#include <X11/extensions/XIproto.h>

static_assert(sizeof(xGetExtensionVersionReply) == 32, "XI version reply");
static_assert(sizeof(xListInputDevicesReply) == 32, "XI device list reply");
static_assert(sizeof(xOpenDeviceReply) == 32, "XI open device reply");

bool xi_header_key_class(const XKeyInfo &info)
{
    return info.c_class == KeyClass;
}
