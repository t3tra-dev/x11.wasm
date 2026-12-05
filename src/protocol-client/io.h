/* libxcb uses a nonblocking socket on Unix. The browser endpoint is an
 * Emscripten character device with the same read/write/poll contract. */
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

int X11WasmClientPoll(struct pollfd *, nfds_t, int);
#define poll X11WasmClientPoll
#define recv(fd, buf, len, flags) read((fd), (buf), (len))
