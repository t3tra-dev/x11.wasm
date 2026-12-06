#include "harness.h"
#include <emscripten/fiber.h>
#include <unistd.h>

/* Each TP has one instance. The peer starts during the first parent sleep,
 * issues its real X request, and yields on a blocking reply or its own sleep.
 * The next parent sleep lets it consume the result after ungrab/close. */
static emscripten_fiber_t parent_fiber, child_fiber;
static _Alignas(16) char child_stack[65536], child_async[8192], parent_async[8192];
static void (*child_body)(void);
static int active, in_child, finished, parent_done, child_status;

static void schedule_child(void)
{
    if (finished) return;
    in_child = 1;
    emscripten_fiber_swap(&parent_fiber, &child_fiber);
    in_child = 0;
}

unsigned int xts_grab_sleep(unsigned int seconds)
{
    if (!active) return sleep(seconds);
    if (in_child) emscripten_fiber_swap(&child_fiber, &parent_fiber);
    else schedule_child();
    return 0;
}

/* The direct Xlib checks its grab owner again after every wake (including
 * spurious wakes). Make its platform wait yield to the real parent callback.
 * All non-child calls retain the browser event-loop wait. */
extern int __real_X11WasmJsWaitForEvent(unsigned long client_id);
int __wrap_X11WasmJsWaitForEvent(unsigned long client_id)
{
    if (!in_child) return __real_X11WasmJsWaitForEvent(client_id);
    if (parent_done) {
        delete("TET child is still waiting after the parent finished");
        /* The held server may also prevent the upstream cleanup from finishing. */
        EM_ASM({ Module['x11XtsObserverFailed']($0); }, xts_current_verdict());
        return 0;
    }
    emscripten_fiber_swap(&child_fiber, &parent_fiber);
    return 1;
}

_Noreturn void xts_grab_exit(int status)
{
    if (in_child) {
        child_status = status;
        finished = 1;
        emscripten_fiber_swap(&child_fiber, &parent_fiber);
        abort();
    }
#ifdef T_XCloseDisplay
    extern _Noreturn void xts_child_exit(int);
    xts_child_exit(status);
#else
    exit(status);
#endif
}

static void run_child(void *unused)
{
    (void)unused;
    child_body();
    xts_grab_exit(0);
}

int xts_grab_fork(void (*child)(void), void (*parent)(void), int timeout, int mask)
{
#ifdef T_XCloseDisplay
    if (!parent) return tet_fork(child, NULL, timeout, mask);
#endif
    (void)timeout; /* Playwright bounds execution outside the page. */
    if (active || !child || !parent) {
        delete("Invalid concurrent grab fixture");
        return -1;
    }
    active = 1;
    finished = parent_done = 0;
    child_body = child;
    emscripten_fiber_init_from_current_context(&parent_fiber, parent_async, sizeof(parent_async));
    emscripten_fiber_init(&child_fiber, run_child, NULL, child_stack, sizeof(child_stack),
                          child_async, sizeof(child_async));
    parent();
    parent_done = 1;
    schedule_child();
    active = 0;
    if (!finished || (child_status & ~mask)) {
        delete("Concurrent grab child did not exit with a permitted status");
        return -1;
    }
    return child_status;
}

/* The native helper uses SIGALRM to bound child requests. The browser runner
 * already enforces a timeout independent of either fiber. */
void settimeout(int seconds) { (void)seconds; }
unsigned long cleartimeout(void) { return 0; }
