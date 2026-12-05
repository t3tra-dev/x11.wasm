/* Transport and per-byte-order test isolation for the upstream Xst library. */
#include "xproto.h"
#include "harness.h"
#include "XstlibInt.h"
#ifdef INPUTEXTENSION
#include "XItest.h"
#endif
#include <X11Wasm/Wire.h>
#include <emscripten.h>
#include <errno.h>
#include <setjmp.h>
#include <unistd.h>

static X11WasmWire *endpoints[MAX_CLIENTS];
static jmp_buf case_end;
static int in_case;

void protostartup(void)
{
    extern const char *TestName;
    /* These Xst purposes allocate a writable cell on the connection's root
     * visual. Screen 1 provides the server's indexed-color root. */
    if (tet_thistest == 1 && (!strcmp(TestName, "StoreColors") ||
            !strcmp(TestName, "StoreNamedColor")))
        config.display = ":0.1";
    startup();
    config.fontpath = "/xts/fonts";
    checkconfig();
}

void protocleanup(void) { cleanup(); }
int getdblev(void) { return 0; }
#ifdef INPUTEXTENSION
extern int XInputMajorOpcode;
static struct {
    int discovered;
    unsigned char open[256]; /* Protocol device IDs are one byte. */
} xi_clients[MAX_CLIENTS];

static void open_wire_device(int client, unsigned char id)
{
    TestType saved = Get_Test_Type(client);
    Set_Test_Type(client, SETUP);
    xOpenDeviceReq request = { .reqType = XInputMajorOpcode, .ReqType = X_OpenDevice,
        .length = sizeof(xOpenDeviceReq) / 4, .deviceid = id };
    Send_XInput_Req(client, (xReq *)&request);
    xReply *reply = Expect_Ext_Reply(client, X_OpenDevice, XInputMajorOpcode);
    if (!reply) {
        Log_Del("Could not open device %u on the Xst client", id);
        XstDelete();
    }
    Free_Reply(reply);
    Set_Test_Type(client, saved);
    xi_clients[client].open[id] = 1;
}

/* XTS discovers and opens the available devices on a separate Xlib Display.
 * Device access is per client. Satisfy the same prerequisite for this Xst
 * client using the wire protocol and its negotiated byte order. */
xReq *xts_device_request(int client, int minor)
{
    if (!xi_clients[client].discovered && minor != X_OpenDevice && minor != X_ListInputDevices &&
            minor != X_GetExtensionVersion) {
        int count = 0;
        XDeviceInfo *devices = XListInputDevices(Dsp, &count);
        if (!devices) {
            Log_Del("Could not enumerate extension devices for the Xst client");
            XstDelete();
        }
        for (int i = 0; i < count; ++i) {
            if (devices[i].use != IsXKeyboard && devices[i].use != IsXPointer)
                open_wire_device(client, devices[i].id);
        }
        XFreeDeviceList(devices);
        xi_clients[client].discovered = 1;
    }
    return Make_XInput_Req(client, minor);
}

/* The change-core tests reuse their original request to restore the former
 * core device. It first becomes available to open after the role switch. */
void xts_send_change_core(int client, xReq *request)
{
    unsigned char id;
    if (request->data == X_ChangeKeyboardDevice)
        id = ((xChangeKeyboardDeviceReq *)request)->deviceid;
    else if (request->data == X_ChangePointerDevice)
        id = ((xChangePointerDeviceReq *)request)->deviceid;
    else {
        Send_XInput_Req(client, request);
        return;
    }
    if (Get_Test_Type(client) == GOOD && !xi_clients[client].open[id])
        open_wire_device(client, id);
    Send_XInput_Req(client, request);
}
#else
/* The upstream extension diagnostic formatter uses this even in core-only builds. */
int XInputFirstEvent;
#endif

void XstIOError(XstDisplay *display, const char *message, int with_errno)
{
    report("XTS wire I/O: %s", message);
    XstAbort();
}

int XstConnectDisplay(const char *name, char **expanded, int *screen,
                      char **auth, int *authlen, char **data, int *datalen,
                      Display **xlib)
{
    /* Xst uses the same display name as its Xlib fixture. Pass the screen
     * selected by that name to the upstream setup decoder. */
    if (!Dsp || !name || strcmp(name, DisplayString(Dsp)) != 0) return -1;
    *expanded = (char *)name;
    *screen = DefaultScreen(Dsp);
    *authlen = *datalen = 0;
    *auth = *data = NULL;
    *xlib = NULL;
    /* ClientMng records the Xst display before calling this connector. Use
     * that client's slot as its descriptor, including during connection setup. */
    for (int fd = 0; fd < MAX_CLIENTS; ++fd) {
        XstDisplay *display = Get_Display(fd);
        if (display && &display->xlib_dpy == xlib && !endpoints[fd]) {
            endpoints[fd] = X11WasmWireOpen();
            return endpoints[fd] ? fd : -1;
        }
    }
    return -1;
}

int XstDisconnectDisplay(int fd)
{
    if (fd < 0 || fd >= MAX_CLIENTS || !endpoints[fd]) return -1;
#ifdef INPUTEXTENSION
    memset(&xi_clients[fd], 0, sizeof(xi_clients[fd]));
#endif
    Set_Display(fd, NULL);
    X11WasmWireClose(endpoints[fd]);
    endpoints[fd] = NULL;
    return 0;
}

ssize_t xts_wire_write(int fd, const void *data, size_t length)
{
    if (fd >= 0 && fd < MAX_CLIENTS && endpoints[fd] &&
        X11WasmWireWrite(endpoints[fd], data, length)) return length;
    errno = EIO;
    return -1;
}

int Xst_Read(XstDisplay *display, char *data, long length)
{
    /* The in-process server dispatches writes synchronously. Missing data
     * after Xst's poll request is a failed expectation, never a timeout PASS. */
    int fd = display->fd;
    if (fd >= 0 && fd < MAX_CLIENTS && endpoints[fd] && length >= 0) {
        if (X11WasmWireRead(endpoints[fd], data, length) == (size_t)length)
            return length;
    }
    errno = EIO;
    return -1;
}

/* Xst's Visual_Check is an optional pause for interactive inspection. */
void Visual_Check(void)
{
    if (Xst_visual_check > 0) emscripten_sleep(1000 * Xst_visual_check);
}

/* Xst installs alarm handlers around its blocking socket reads. */
int Set_Init_Timer(void) { return 0; }
int Set_Timer(int timer, int seconds, void (*handler)(void)) { return 0; }
int Stop_Timer(int timer) { return 0; }

/* Xst's testfunc runs each byte order in its own child and collects its exit
 * status. These callbacks are scoped to TestMng.c; an XTS test that really
 * requires fork/exec must not accidentally use them. */
_Noreturn void xts_case_exit(int status)
{
    if (!in_case) abort();
    longjmp(case_end, status == EXIT_SUCCESS ? 1 : 2);
}

/* A purpose may call testfunc more than once in the same byte order. Each
 * tet_fork child needs the parent's globals from before any child ran. Replay
 * real exit statuses and TET verdicts when the browser restarts the parent. */
static int child_index;
static int ran_child;

EM_JS(int, read_child_result, (int index, int *status, int *verdict), {
    const record = Module['x11XtsChildren'][index];
    if (!record) return 0;
    HEAP32[status >> 2] = record.status;
    HEAP32[verdict >> 2] = record.verdict;
    return 1;
});

EM_JS(void, record_child_result, (int status, int verdict), {
    Module['x11XtsChildren'].push({ status, verdict });
});

int xts_byte_order_case(void (*child)(void), void (*parent)(void), int wait, int mask)
{
    if (parent || wait || mask != 0xff || in_case) return EXIT_FAILURE;
    int status, verdict;
    if (read_child_result(child_index++, &status, &verdict)) {
        if (verdict >= 0) tet_result(verdict);
        return status;
    }
    if (ran_child) xts_next_child_instance();
    ran_child = 1;
    CL inherited[MAX_CLIENTS];
    memcpy(inherited, Xst_clients, sizeof(inherited));
    in_case = 1;
    status = EXIT_FAILURE;
    switch (setjmp(case_end)) {
    case 0: child(); break;
    case 1: status = EXIT_SUCCESS; break;
    }
    in_case = 0;
    for (int i = 0; i < MAX_CLIENTS; ++i) {
        XstDisplay *d = Get_Display(i);
        if (d && d != inherited[i].cl_dpy && d->fd >= 0 && d->fd < MAX_CLIENTS && endpoints[d->fd])
            Destroy_Client(i);
    }
    memcpy(Xst_clients, inherited, sizeof(inherited));
    record_child_result(status, xts_current_verdict());
    return status;
}
