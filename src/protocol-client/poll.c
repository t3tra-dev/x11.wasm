#include <poll.h>

void X11WasmWaitReadable(int);

int X11WasmClientPoll(struct pollfd *fds, nfds_t n, int timeout)
{
    /* libxcb waits on one display descriptor at a time. */
    int ready = poll(fds, n, 0);
    while (ready == 0 && timeout < 0 && n == 1) {
        X11WasmWaitReadable(fds[0].fd);
        ready = poll(fds, n, 0);
    }
    return ready;
}
