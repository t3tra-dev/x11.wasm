#include "XlibInt.h"
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>

/* Xt compiles its ConnectionNumber() calls against this opt-in entry point.
 * Each descriptor represents the level-triggered readiness of a direct Xlib
 * event queue. The application still consumes events through Xlib. */
EM_JS_DEPS(x11wasm_poll_display, "$FS,$X11WasmEventSignal");
EM_JS(int, OpenPollFd, (unsigned long id, int *length, int pollIn, int mode), {
    var device = Module['x11WasmPollDevice'];
    if (device === undefined) {
        FS.createDevice.major ??= 64;
        device = FS.makedev(FS.createDevice.major++, 0);
        FS.registerDevice(device, {
            open(stream) { stream.seekable = false; },
            close(stream) {
                stream.unobserve();
                stream.queueLength = 0;
            },
            poll(stream) {
                return HEAP32[stream.queueLength >> 2] ? pollIn : 0;
            },
        });
        Module['x11WasmPollDevice'] = device;
    }
    var path = '/dev/x11-ready-' + id;
    try {
        FS.mkdev(path, 384, device);
        var stream;
        try {
            stream = FS.open(path, mode);
        } finally {
            FS.unlink(path);
        }
        stream.queueLength = length;
        stream.unobserve = Module['x11WasmObserveClient'](id, () => {
            if (HEAP32[length >> 2]) stream.node.notifyListeners(pollIn);
        });
        return stream.fd;
    } catch (error) {
        if (error instanceof FS.ErrnoError) return -1;
        throw error;
    }
});

static void ClosePollFd(int fd)
{
    close(fd);
}

int X11WasmPollableConnectionNumber(Display *display)
{
    BrowserClient *client = BrowserClientForDisplay(display);
    if (!client || client->closing || client->wire) return -1;
    if (!client->closePollFd) {
        int fd = OpenPollFd(client->id, &client->display->qlen, POLLIN, O_RDONLY);
        if (fd < 0) return -1;
        client->pollFd = fd;
        client->closePollFd = ClosePollFd;
    }
    return client->pollFd;
}
