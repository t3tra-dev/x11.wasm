#include "XlibInt.h"
#include <X11/Xresource.h>
#include <sys/param.h>
#include <unistd.h>

static const char *
BrowserDefaultProgramName(
    const char *program)
{
    const char *slash;
    const char *backslash;

    if (program == NULL) {
	return NULL;
    }
    slash = strrchr(program, '/');
    backslash = strrchr(program, '\\');
    if ((backslash != NULL) && ((slash == NULL) || (backslash > slash))) {
	slash = backslash;
    }
    return (slash != NULL) ? slash + 1 : program;
}

static int
BrowserDefaultOptionIsSingleComponent(
    const char *option)
{
    return (option != NULL) && (option[0] != '\0')
	    && (strchr(option, '.') == NULL) && (strchr(option, '*') == NULL);
}

static XrmDatabase
BrowserGetDefaultDatabase(
    Display *display)
{
    const char *resources;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    if (display == NULL) {
	return NULL;
    }
    if (display->db != NULL) {
	return (XrmDatabase)display->db;
    }
    XrmDatabase database = NULL;
    const char *home = getenv("HOME");
    char path[PATH_MAX];
    resources = XResourceManagerString(display);
    if (resources != NULL) {
	database = XrmGetStringDatabase(resources);
    } else if (home && *home && snprintf(path, sizeof(path), "%s/.Xdefaults", home) < sizeof(path)) {
	database = XrmGetFileDatabase(path);
    }

    const char *environment = getenv("XENVIRONMENT");
    if (environment) {
	XrmCombineFileDatabase(environment, &database, True);
    } else if (home && *home) {
	char host[256];
	if (gethostname(host, sizeof(host)) == 0 &&
		snprintf(path, sizeof(path), "%s/.Xdefaults-%s", home, host) < sizeof(path))
	    XrmCombineFileDatabase(path, &database, True);
    }
    display->db = database;
    return database;
}

char *
XGetDefault(
    Display *display,
    _Xconst char *program,
    _Xconst char *option)
{
    XrmDatabase database;
    XrmName names[3];
    XrmClass classes[3];
    XrmRepresentation type = NULLQUARK;
    XrmValue value;
    const char *programName = BrowserDefaultProgramName(program);

    value.size = 0U;
    value.addr = NULL;
    if ((programName == NULL) || (programName[0] == '\0')
	    || !BrowserDefaultOptionIsSingleComponent(option)) {
	return NULL;
    }
    database = BrowserGetDefaultDatabase(display);
    if (database == NULL) {
	return NULL;
    }
    names[0] = XrmStringToName(programName);
    names[1] = XrmStringToName(option);
    names[2] = NULLQUARK;
    classes[0] = XrmStringToClass("Program");
    classes[1] = XrmStringToClass("Name");
    classes[2] = NULLQUARK;
    return XrmQGetResource(database, names, classes, &type, &value)
	    ? (char *)value.addr : NULL;
}
