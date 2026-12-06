#include "harness.h"
#include <setjmp.h>
#include <unistd.h>

/* Each purpose already owns one Wasm instance. These particular TET children
 * run without a parent callback, and observe only their own exit status or
 * environment. Do not use this adapter for concurrent clients or OS fd tests. */
static jmp_buf child_exit;
static int inside_child, exit_status;

_Noreturn void xts_child_exit(int status)
{
    if (!inside_child) abort();
    exit_status = status;
    longjmp(child_exit, 1);
}

int tet_fork(void (*child)(void), void (*parent)(void), int timeout, int mask)
{
    (void)timeout; /* The browser runner enforces a per-purpose timeout. */
    if (parent || inside_child || (mask != ~0 && mask != 0xff)) {
        delete("This TET child requires process or concurrency semantics");
        return -1;
    }
    /* putenv and the helpers' manual edits to environ must not affect the
     * parent which TET resumes after this child. */
    static const char *const keys[] = {"DISPLAY", "HOME", "XENVIRONMENT", "RESOURCE_NAME"};
    char *saved[sizeof(keys) / sizeof(*keys)];
    for (size_t i = 0; i < sizeof(keys) / sizeof(*keys); ++i) {
        const char *value = getenv(keys[i]);
        saved[i] = value ? strdup(value) : NULL;
    }
    Display *parent_display = Dsp;
    XIOErrorHandler handler = XSetIOErrorHandler(NULL);
    XSetIOErrorHandler(handler);
    inside_child = 1;
    exit_status = 1;
    if (!setjmp(child_exit)) child();
    inside_child = 0;
    XSetIOErrorHandler(handler);
    Dsp = parent_display;
    for (size_t i = 0; i < sizeof(keys) / sizeof(*keys); ++i) {
        if (saved[i]) setenv(keys[i], saved[i], 1);
        else unsetenv(keys[i]);
        free(saved[i]);
    }
    return exit_status;
}

#ifdef XTS_EXEC_CHILDREN
int xtest_putenv(char *setting)
{
    return putenv(setting);
}

void exec_startup(void)
{
    Dsp = XOpenDisplay(getenv("DISPLAY"));
    if (!Dsp) {
        delete("Cannot open the child display");
        xts_child_exit(1);
    }
    XSetErrorHandler(unexp_err);
    XSync(Dsp, True);
}

void exec_cleanup(void)
{
    XCloseDisplay(Dsp);
    xts_child_exit(0);
}

#ifdef T_XGetDefault
int Test3_tet_main(int, char **);
int Test4_tet_main(int, char **);
int Test5_tet_main(int, char **);
#else
int Test1_tet_main(int, char **);
#ifdef T_XSetWMProperties
int Test2_tet_main(int, char **);
#endif
#endif
int tet_exec(const char *file, char **argv, char **envp)
{
    extern char **environ;
    if (!inside_child || envp != environ || !argv[0] || argv[1]) return -1;
#ifdef T_XGetDefault
    if (!strcmp(file, "./Test3")) Test3_tet_main(1, argv);
    else if (!strcmp(file, "./Test4")) Test4_tet_main(1, argv);
    else if (!strcmp(file, "./Test5")) Test5_tet_main(1, argv);
    else return -1;
#else
    if (!strcmp(file, "./Test1")) Test1_tet_main(1, argv);
#ifdef T_XSetWMProperties
    else if (!strcmp(file, "./Test2")) Test2_tet_main(1, argv);
#endif
    else return -1;
#endif
    /* A normal successful checker exits through exec_cleanup. */
    xts_child_exit(1);
}
#endif
