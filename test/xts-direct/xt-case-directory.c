#include <stdlib.h>
#include <unistd.h>

/* Upstream harnesses start each purpose in its own installed data directory.
 * A non-root cwd also preserves the literal paths returned by XtFindFile. */
__attribute__((constructor)) static void enter_case_directory(void)
{
    if (chdir("/xts-case") != 0) abort();
}
