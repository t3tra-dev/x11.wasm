#include <poll.h>

int X11WasmClientPoll(struct pollfd *fds, nfds_t n, int timeout)
{
    /* Ready replies must stay synchronous for callers outside an Asyncify
     * entry point. A blocking wait uses Emscripten's per-node wait queues. */
    int ready = poll(fds, n, 0);
    return ready || !timeout ? ready : poll(fds, n, timeout);
}
