#include <errno.h>
#include <poll.h>
#include <stdlib.h>
#include <unistd.h>

int X11WasmClientPoll(struct pollfd *, nfds_t, int);

/* Native Xt notices a signal in its handler and select/poll returns EINTR.
 * A browser callback can notice an Xt signal while its Wasm stack is asleep.
 * Include a temporary pipe only while waiting for registered Xt signals. */
static int signal_write_fd = -1;

void X11WasmXtWakeSignal(void)
{
    if (signal_write_fd >= 0) {
        const int fd = signal_write_fd;
        signal_write_fd = -1;
        (void)write(fd, "s", 1);
    }
}

int X11WasmXtSignalPoll(struct pollfd *fds, nfds_t count, int timeout)
{
    int ready = X11WasmClientPoll(fds, count, 0);
    if (ready || !timeout)
        return ready;
    int wake[2];
    if (pipe(wake) < 0)
        return -1;
    struct pollfd *all = calloc(count + 1, sizeof(*all));
    if (!all) {
        close(wake[0]);
        close(wake[1]);
        errno = ENOMEM;
        return -1;
    }
    for (nfds_t i = 0; i < count; ++i)
        all[i] = fds[i];
    all[count].fd = wake[0];
    all[count].events = POLLIN;
    signal_write_fd = wake[1];
    ready = X11WasmClientPoll(all, count + 1, timeout);
    int error = errno;
    signal_write_fd = -1;
    if (ready > 0 && all[count].revents) {
        ready = -1;
        error = EINTR;
    } else {
        for (nfds_t i = 0; i < count; ++i)
            fds[i].revents = all[i].revents;
    }
    free(all);
    close(wake[0]);
    close(wake[1]);
    errno = error;
    return ready;
}
