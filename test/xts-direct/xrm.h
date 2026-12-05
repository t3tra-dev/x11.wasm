#include <sys/types.h>
#include <X11/Xresource.h>

/* XTS writes its temporary databases into this module's private MEMFS. */
static inline const char *outfile(const char *filename)
{
    return filename;
}

#if defined(T_XrmGetFileDatabase) || defined(T_XrmGetStringDatabase)
#include <locale.h>

/* Exercise both supported LC_CTYPE settings in Emscripten's musl libc. */
static char *const xrm_locales[] = {"C", "C.UTF-8"};
static size_t xrm_locale_index;

void resetlocale(void)
{
    xrm_locale_index = 0;
}

int nextlocale(char **name)
{
    if (xrm_locale_index == sizeof(xrm_locales) / sizeof(xrm_locales[0])) {
        return 0;
    }
    *name = xrm_locales[xrm_locale_index++];
    return 1;
}

Bool locale_set(char *name)
{
    return setlocale(LC_CTYPE, name) != NULL;
}
#endif
