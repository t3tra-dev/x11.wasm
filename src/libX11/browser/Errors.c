#include "protocol-server/WireInt.h"
#include "extensions/XiInt.h"

const char *
BrowserErrorText(
    int code)
{
    switch (code) {
    case Success: return "Success";
    case BadRequest: return "BadRequest";
    case BadValue: return "BadValue";
    case BadWindow: return "BadWindow";
    case BadPixmap: return "BadPixmap";
    case BadAtom: return "BadAtom";
    case BadCursor: return "BadCursor";
    case BadFont: return "BadFont";
    case BadMatch: return "BadMatch";
    case BadDrawable: return "BadDrawable";
    case BadAccess: return "BadAccess";
    case BadAlloc: return "BadAlloc";
    case BadColor: return "BadColor";
    case BadGC: return "BadGC";
    case BadIDChoice: return "BadIDChoice";
    case BadName: return "BadName";
    case BadLength: return "BadLength";
    case BadImplementation: return "BadImplementation";
    case BROWSER_XI_ERROR + XI_BadDevice: return "XI_BadDevice (invalid Device parameter)";
    case BROWSER_XI_ERROR + XI_BadEvent: return "XI_BadEvent (invalid Event parameter)";
    case BROWSER_XI_ERROR + XI_BadMode: return "XI_BadMode (invalid Mode parameter)";
    case BROWSER_XI_ERROR + XI_DeviceBusy: return "XI_DeviceBusy";
    case BROWSER_XI_ERROR + XI_BadClass: return "XI_BadClass (invalid Class parameter)";
    default:
	if ((code >= FirstExtensionError) && (code <= LastExtensionError)) {
	    return "Extension error";
	}
	return "Unknown error";
    }
}

int
BrowserErrorCodeForName(
    const char *name,
    int *codePtr)
{
    char *endPtr;
    long code;

    if ((name == NULL) || (codePtr == NULL)) {
	return 0;
    }
    /* XErrorDB names an extension error by its zero-based offset. */
    if (strncmp(name, INAME ".", sizeof(INAME)) == 0) {
        const char *offset = name + sizeof(INAME);
        if (offset[0] >= '0' && offset[0] <= '0' + XI_BadClass && !offset[1]) {
            *codePtr = BROWSER_XI_ERROR + offset[0] - '0';
            return 1;
        }
        return 0;
    }
    if (strcmp(name, "Success") == 0) {
	*codePtr = Success;
	return 1;
    }
    if (strcmp(name, "BadRequest") == 0) {
	*codePtr = BadRequest;
	return 1;
    }
    if (strcmp(name, "BadValue") == 0) {
	*codePtr = BadValue;
	return 1;
    }
    if (strcmp(name, "BadWindow") == 0) {
	*codePtr = BadWindow;
	return 1;
    }
    if (strcmp(name, "BadPixmap") == 0) {
	*codePtr = BadPixmap;
	return 1;
    }
    if (strcmp(name, "BadAtom") == 0) {
	*codePtr = BadAtom;
	return 1;
    }
    if (strcmp(name, "BadCursor") == 0) {
	*codePtr = BadCursor;
	return 1;
    }
    if (strcmp(name, "BadFont") == 0) {
	*codePtr = BadFont;
	return 1;
    }
    if (strcmp(name, "BadMatch") == 0) {
	*codePtr = BadMatch;
	return 1;
    }
    if (strcmp(name, "BadDrawable") == 0) {
	*codePtr = BadDrawable;
	return 1;
    }
    if (strcmp(name, "BadAccess") == 0) {
	*codePtr = BadAccess;
	return 1;
    }
    if (strcmp(name, "BadAlloc") == 0) {
	*codePtr = BadAlloc;
	return 1;
    }
    if (strcmp(name, "BadColor") == 0) {
	*codePtr = BadColor;
	return 1;
    }
    if (strcmp(name, "BadGC") == 0) {
	*codePtr = BadGC;
	return 1;
    }
    if (strcmp(name, "BadIDChoice") == 0) {
	*codePtr = BadIDChoice;
	return 1;
    }
    if (strcmp(name, "BadName") == 0) {
	*codePtr = BadName;
	return 1;
    }
    if (strcmp(name, "BadLength") == 0) {
	*codePtr = BadLength;
	return 1;
    }
    if (strcmp(name, "BadImplementation") == 0) {
	*codePtr = BadImplementation;
	return 1;
    }
    if (!isdigit(UCHAR(name[0]))) {
	return 0;
    }
    code = strtol(name, &endPtr, 10);
    if ((endPtr == name) || (*endPtr != '\0') || (code < 0)
	    || (code > UCHAR_MAX)) {
	return 0;
    }
    *codePtr = (int)code;
    return 1;
}

int
BrowserDefaultErrorHandler(
    Display *display,
    XErrorEvent *eventPtr)
{
    fprintf(stderr, "X Error on display %s: %s\n", DisplayString(display),
            BrowserErrorText(eventPtr->error_code));
    if (eventPtr->error_code == BadImplementation) return 0;
    exit(EXIT_FAILURE);
}

int
BrowserDefaultIOErrorHandler(
    Display *display)
{
    fprintf(stderr, "XIO: fatal I/O error on display %s\n", DisplayString(display));
    exit(EXIT_FAILURE);
}

static int
ReportXError(
    Display *display,
    int errorCode,
    XID resourceId,
    unsigned char requestCode,
    unsigned char minorCode,
    Bool advance)
{
    XErrorEvent event;
    XErrorHandler handler;

    BrowserInitDisplay();
    if (display == NULL) {
	display = &x11wasm_browserDisplay.display;
    }
    BrowserClient *client = BrowserClientForDisplay(display);
    if (client && client->wire) {
        WireError(client->wire, errorCode, resourceId);
        return 0;
    }
    handler = (x11wasm_errorHandler != NULL) ? x11wasm_errorHandler : BrowserDefaultErrorHandler;
    memset(&event, 0, sizeof(event));
    event.display = display;
    event.resourceid = resourceId;
    event.serial = advance ? ++LastKnownRequestProcessed(display) : LastKnownRequestProcessed(display);
    if (advance) BrowserSyncRequestState(display);
    event.error_code = (unsigned char)errorCode;
    event.request_code = requestCode;
    event.minor_code = minorCode;
    return handler(display, &event);
}

int
BrowserReportXError(Display *display, int code, XID resource, unsigned char request,
        unsigned char minor)
{
    return ReportXError(display, code, resource, request, minor, True);
}

int
BrowserReportCurrentXError(Display *display, int code, XID resource, unsigned char request,
        unsigned char minor)
{
    return ReportXError(display, code, resource, request, minor, False);
}
