/* These three grab purposes run their two existing TET callbacks on separate
 * Wasm stacks. sleep() within the callbacks lets the peer make progress. */
unsigned int xts_grab_sleep(unsigned int seconds);
_Noreturn void xts_grab_exit(int status);
int xts_grab_fork(void (*child)(void), void (*parent)(void), int timeout, int mask);
#define sleep xts_grab_sleep
#define exit xts_grab_exit
#define tet_fork xts_grab_fork
void settimeout(int seconds);
unsigned long cleartimeout(void);
