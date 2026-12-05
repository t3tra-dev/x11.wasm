#include <stdlib.h>
#include <string.h>
#include "xcb.h"
#include "xcbint.h"

int X11WasmOpenDevice(void);

xcb_connection_t *xcb_connect_to_display_with_auth_info(const char *name, xcb_auth_info_t *auth,
                                                        int *screen)
{
    char *host;
    int number, index;
    if (!xcb_parse_display(name, &host, &number, &index))
        return _xcb_conn_ret_error(XCB_CONN_CLOSED_PARSE_ERR);
    int local = !*host && number == 0;
    free(host);
    if (!local || index != 0)
        return _xcb_conn_ret_error(XCB_CONN_CLOSED_INVALID_SCREEN);
    if (screen)
        *screen = index;
    int fd = X11WasmOpenDevice();
    return fd < 0 ? _xcb_conn_ret_error(XCB_CONN_ERROR) : xcb_connect_to_fd(fd, auth);
}

xcb_connection_t *xcb_connect(const char *name, int *screen)
{
    return xcb_connect_to_display_with_auth_info(name, NULL, screen);
}
