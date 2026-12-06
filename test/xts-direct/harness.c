#include "harness.h"
#include <stdarg.h>
#include <setjmp.h>
#include <X11/cursorfont.h>
#include <emscripten.h>

Display *Dsp;
Window Win, ErrdefWindow;
Drawable ErrdefDrawable;
GC ErrdefGC;
Colormap ErrdefColormap;
Pixmap ErrdefPixmap;
Atom ErrdefAtom;
Cursor ErrdefCursor;
Font ErrdefFont;
int tet_thistest;
/* The upstream configuration parsers tokenize both lists in place. */
static char pixmap_depths[] = "1 8 24";
static char visual_classes[] = "TrueColor(24) PseudoColor(8) GrayScale(8) DirectColor(8)";
struct config config = {
    .display = ":0", .displayhost = "localhost", .alt_screen = -1, .good_colorname = "red",
    .fontpath = "/xts/fonts", .fontpath_good = "/",
    .fontcursor_good = XC_left_ptr, .fontcursor_bad = XC_num_glyphs,
    .bad_font_name = "xts-no-such-font", .bad_colorname = "nosuchcolor",
    .visual_classes = visual_classes, .pixmap_depths = pixmap_depths,
    .white_pixel = 0xffffff, .black_pixel = 0, .server_vendor = "x11.wasm",
    .extensions = True, .displaymotionbuffersize = 64, .vendor_release = 1, .protocol_version = 11, .protocol_revision = 0,
    .does_backing_store = 2, .does_save_unders = 0, .width_mm = 271, .height_mm = 203
};

static int result = TET_NORESULT;
static int received_result;
static int deleted;
static XErrorEvent last_error;

char *tet_getvar(const char *name)
{
    static char number[16];
    if (strcmp(name, "XT_FONTCURSOR_GOOD") == 0) {
        snprintf(number, sizeof(number), "%d", config.fontcursor_good);
        return number;
    }
    if (strcmp(name, "XT_ALT_SCREEN") == 0) {
        if (config.alt_screen < 0) return "UNSUPPORTED";
        snprintf(number, sizeof(number), "%d", config.alt_screen);
        return number;
    }
    return NULL;
}

/* TET's own result arbitration, shared with its native test case manager. */
extern int tet_addresult(int previous, int current);

void tet_result(int code)
{
    result = tet_addresult(received_result ? result : -1, code);
    received_result = 1;
}

void report(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    fputc('\n', stderr);
}

void tccabort(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    fputc('\n', stderr);
    tet_result(MIT_TET_ABORT);
}

void tet_infoline(const char *message) { puts(message); }
void trace(const char *format, ...) { (void)format; }
void check(const char *format, ...) { (void)format; }
void debug(int level, const char *format, ...) { (void)level; (void)format; }
void report_assertion(const char *message) { (void)message; }
void report_strategy(const char *message) { (void)message; }
void report_purpose(int number) {
    if (number != tet_thistest) tet_result(TET_UNRESOLVED);
}
void pfcount(int pass, int fail) { (void)pass; if (fail) tet_result(TET_FAIL); }
int isdeleted(void) { return deleted; }
void resetdelete(void) { deleted = 0; }
void cancelrest(const char *reason) { delete("%s", reason); }
int atov(char *value) { return value ? (int)strtol(value, NULL, 0) : 0; }

static void diagnostic(int code, const char *format, va_list args)
{
    vfprintf(stderr, format, args);
    fputc('\n', stderr);
    tet_result(code);
}

void delete(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    diagnostic(TET_UNRESOLVED, format, args);
    va_end(args);
    deleted = 1;
}

void notinuse(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    diagnostic(TET_NOTINUSE, format, args);
    va_end(args);
}

void untested(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    diagnostic(TET_UNTESTED, format, args);
    va_end(args);
}

void unsupported(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    diagnostic(TET_UNSUPPORTED, format, args);
    va_end(args);
}

int unexp_err(Display *display, XErrorEvent *event)
{
    (void)display;
    report("unexpected X error %u (request %u, resource %#lx)", event->error_code,
           event->request_code, event->resourceid);
    tet_result(TET_FAIL);
    return 0;
}

int error_status(Display *display, XErrorEvent *event)
{
    (void)display;
    last_error = *event;
    return 0;
}

void reseterr(void) { memset(&last_error, 0, sizeof(last_error)); }

void _startcall(Display *display)
{
    (void)display;
    reseterr();
    XSetErrorHandler(error_status);
}

void startcall(Display *display) { XSync(display, True); _startcall(display); }
void _endcall(Display *display) { (void)display; XSetErrorHandler(unexp_err); }
void endcall(Display *display) { XSync(display, False); _endcall(display); }
int geterr(void) { return last_error.error_code; }
int getbadvalue(void) { return (int)last_error.resourceid; }

void startup(void)
{
    Dsp = XOpenDisplay(config.display);
    if (!Dsp) {
        delete("XOpenDisplay failed");
        return;
    }
    if (ScreenCount(Dsp) != config.screen_count) {
        delete("Display reports %d screens; browser configured %d", ScreenCount(Dsp), config.screen_count);
        return;
    }
    config.alt_screen = -1;
    for (int screen = 0; screen < config.screen_count; screen++) {
        if (screen != DefaultScreen(Dsp)) {
            config.alt_screen = screen;
            break;
        }
    }
    XSetErrorHandler(unexp_err);
#ifdef XTS_INPUT_FIXTURES
    xts_xi_startup(Dsp);
#endif
    Win = ErrdefWindow = ErrdefDrawable = DefaultRootWindow(Dsp);
    ErrdefPixmap = XCreatePixmap(Dsp, Win, 8, 8, DefaultDepth(Dsp, DefaultScreen(Dsp)));
    ErrdefFont = XLoadFont(Dsp, "cursor");
    ErrdefGC = DefaultGC(Dsp, DefaultScreen(Dsp));
    ErrdefColormap = DefaultColormap(Dsp, DefaultScreen(Dsp));
    ErrdefAtom = XInternAtom(Dsp, "XT_ERRDEFATOM", False);
}

static Window saved_focus;
static int saved_revert_to;

void focusstartup(void)
{
    startup();
    if (Dsp) {
        XGetInputFocus(Dsp, &saved_focus, &saved_revert_to);
        XSetInputFocus(Dsp, DefaultRootWindow(Dsp), RevertToPointerRoot, CurrentTime);
        XSync(Dsp, True);
    }
}

void focuscleanup(void)
{
    if (Dsp) XSetInputFocus(Dsp, saved_focus, saved_revert_to, CurrentTime);
    cleanup();
}

void rmstartup(void) { startup(); XrmInitialize(); }
void cleanup(void) { if (Dsp) XCloseDisplay(Dsp); Dsp = NULL; }
void tpstartup(void)
{
    XSetErrorHandler(unexp_err);
    if (Dsp) { XResetScreenSaver(Dsp); XSync(Dsp, True); }
}
void tpcleanup(void) { if (Dsp) XSync(Dsp, True); }

static jmp_buf parent_restart;

void xts_next_child_instance(void)
{
    longjmp(parent_restart, 1);
}

int xts_current_verdict(void)
{
    return received_result ? result : -1;
}

/* A fiber can unwind the initial ccall before its final C return value is
 * available. Publish only a completed purpose or an Xst replay request. */
EM_JS(int, finish_run, (int status), {
    Module['x11XtsFinished']?.(status);
    return status;
});

EMSCRIPTEN_KEEPALIVE int xts_run(int purpose, int screenCount, int byteOrder)
{
    if (byteOrder) {
        if (setjmp(parent_restart)) {
            if (tet_cleanup) tet_cleanup();
            return finish_run(-1); /* Resume the parent with the recorded child results. */
        }
    }
    config.screen_count = screenCount;
    if (byteOrder == 1) config.debug_byte_sex = "NATIVE";
    if (byteOrder == 2) config.debug_byte_sex = "REVERSE";
    tet_thistest = purpose;
    if (tet_startup) tet_startup();
    if (result == TET_PASS) delete("startup returned PASS before purpose %d", purpose);
    if (!deleted && !received_result) {
        struct tet_testlist *entry = tet_testlist;
        while (entry->testfunc && entry->icref != purpose) ++entry;
        if (entry->testfunc) entry->testfunc();
        else delete("missing XTS purpose %d", purpose);
        if (!received_result) delete("no verdict from XTS purpose %d", purpose);
    }
    if (tet_cleanup) tet_cleanup();
    return finish_run(result);
}
