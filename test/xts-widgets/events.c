/* XTS's AVS semaphore interface, scoped to the purpose's fresh Wasm instance.
 * A post increments the count, and exactly one successful wait consumes it.
 * This fixture is for in-process callbacks; independent forked clients need
 * their own IPC harness. */
#include <XtTest.h>
#include <emscripten.h>

enum { EventCount = 8, MaxCount = 32767 };
static int counts[EventCount];
static unsigned generation;
static int active;

/* Waiters resume in the browser event loop. Notifications are level-checked
 * again on return, so a competing consumer cannot claim the same post. */
EM_ASYNC_JS(void, wait_change, (double remaining), {
    const listeners = Module['avsEventWaiters'] ||= new Set();
    await new Promise(resolve => {
        let timer;
        const wake = () => {
            listeners.delete(wake);
            clearTimeout(timer);
            resolve();
        };
        listeners.add(wake);
        if (remaining >= 0) timer = setTimeout(wake, Math.min(remaining, 2147483647));
    });
})

static void notify_change(void)
{
    EM_ASM({ Module['avsEventWaiters']?.forEach(wake => wake()); });
}

static int unresolved(const char *message)
{
    tet_infoline(message);
    tet_result(TET_UNRESOLVED);
    return -1;
}

static int check_event(int event)
{
    if (!active) return unresolved("AVS events used before allocation");
    if (event < 0 || event >= EventCount) {
        tet_infoline("AVS event index outside the semaphore set");
        return -1;
    }
    return 0;
}

int avs_alloc_sem(void)
{
    if (!active) {
        memset(counts, 0, sizeof(counts));
        active = 1;
        ++generation;
    }
    return 0;
}

void avs_free_sem(void)
{
    active = 0;
    notify_change();
}

int avs_get_event(int event)
{
    return check_event(event) < 0 ? -1 : counts[event];
}

int avs_set_event(int event, int value)
{
    if (check_event(event) < 0) return -1;
    if (value < 0 || value > MaxCount) return unresolved("Invalid AVS semaphore count");
    counts[event] = value;
    if (value) notify_change();
    return 0;
}

int avs_post_event(int event)
{
    if (check_event(event) < 0) return -1;
    return avs_set_event(event, counts[event] + 1);
}

int avs_wait_event(int event, int seconds)
{
    if (check_event(event) < 0) return -1;
    unsigned initial = generation;
    double deadline = emscripten_get_now() + seconds * 1000.;
    while (counts[event] == 0) {
        if (seconds == 0) return -2;
        double remaining = deadline - emscripten_get_now();
        if (seconds > 0 && remaining <= 0) return unresolved("Timed out waiting for an AVS event");
        wait_change(seconds < 0 ? -1 : remaining);
        if (!active || generation != initial) return unresolved("AVS semaphore removed during wait");
    }
    --counts[event];
    return 0;
}
