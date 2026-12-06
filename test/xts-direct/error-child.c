#include "harness.h"
#include <emscripten.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>

static const char capture_path[] = "/tmp/xts-error-output";
static int capture_writer = -1;
static int child_status;

int xts_error_pipe(int fds[2])
{
    /* Independent read and write offsets reproduce the one writer / one reader
     * used by these tests. The parent's descriptor receives the child's bytes. */
    fds[1] = open(capture_path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fds[1] < 0) return -1;
    fds[0] = open(capture_path, O_RDONLY);
    if (fds[0] < 0) {
        close(fds[1]);
        return -1;
    }
    capture_writer = fds[1];
    return 0;
}

/* Each instance executes the original purpose up to fork(), including both
 * XSet*ErrorHandler(NULL) calls. The child uses the real dup2() and libc exit(). */
EM_ASYNC_JS(int, run_error_child, (int purpose, const char *path), {
    const capture = UTF8ToString(path);
    const returned = Symbol("handler returned");
    let exitStatus;
    try {
        const screens = Module['x11WasmScreens'].map(({defaultVisual}) => ({
            defaultVisual, root: document.createElement('div'),
        }));
        const child = await createDirectXts({
            x11WasmScreens: screens, x11WasmImplicitWmState: false, x11WasmBrowserWheelEvents: false,
            x11XtsHandlerReturned() { throw returned; },
            onExit(status) { exitStatus = status; },
        });
        try {
            child['_xts_run'](purpose, screens.length, 0);
            throw new Error("child finished the test before its handler was called");
        } catch (error) {
            if (error !== returned &&
                !(Number.isInteger(exitStatus) && error?.name === "ExitStatus" && error.status === exitStatus))
                throw error;
        }
        FS.writeFile(capture, child['x11XtsReadOutput']());
        return exitStatus ?? -1;
    } catch (error) {
        console.error("XTS error-handler child:", error);
        return -2;
    }
})

pid_t xts_error_fork(void)
{
    if (EM_ASM_INT({ return !!Module['x11XtsHandlerReturned']; })) {
        EM_ASM({
            const path = UTF8ToString($0);
            Module['x11XtsReadOutput'] = () => FS.readFile(path);
        }, capture_path);
        return 0;
    }
    child_status = run_error_child(tet_thistest, capture_path);
    if (child_status == -2) delete("Failed to observe the error-handler child");
    return 1;
}

int xts_error_close(int fd)
{
    int result = close(fd);
    if (fd == capture_writer) {
        /* The upstream child's next action after closing this fd is to loop
         * forever. At this point we know that the handler has returned. */
        EM_ASM({ Module['x11XtsHandlerReturned']?.(); });
    }
    return result;
}

pid_t xts_error_waitpid(pid_t pid, int *status, int options)
{
    if (pid != 1 || child_status < 0) return options == WNOHANG ? 0 : -1;
    *status = child_status << 8;
    return pid;
}
