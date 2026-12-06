/* TP4 obtains the default handler, redirects its child's output, then waits for exit. */
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

int xts_error_pipe(int fds[2]);
pid_t xts_error_fork(void);
int xts_error_close(int fd);
pid_t xts_error_waitpid(pid_t pid, int *status, int options);

#define pipe xts_error_pipe
#define fork xts_error_fork
#define close xts_error_close
#define waitpid xts_error_waitpid
/* The observer has already finished before the parent resumes. */
#define sleep(seconds) ((void)0)
#define kill(pid, sig) ((void)0)
