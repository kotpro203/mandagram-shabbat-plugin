/*
 * Exercise overlay decisions using Xlib replies from a synthetic desktop.
 * The remaining Xlib symbols are linked normally; no display server is needed.
 */
#include "../src/shabbat_plugin.c"
#include <assert.h>

enum { ROOT = 1, FRAME, CLIENT, OVERLAY, PID_ATOM, CLIENTS_ATOM };

static Screen test_screen = { .root = ROOT, .black_pixel = 0 };
static bool has_client;
static bool bad_pid;
static bool visible = true;
static bool can_translate = true;
static unsigned int created;
static unsigned int destroyed;

Atom XInternAtom(Display* display, const char* name, Bool only_if_exists) {
    (void)display;
    (void)only_if_exists;
    if (strcmp(name, "_NET_WM_PID") == 0) return PID_ATOM;
    if (strcmp(name, "_NET_CLIENT_LIST_STACKING") == 0) return CLIENTS_ATOM;
    return None;
}

int XGetWindowProperty(Display* display, Window win, Atom property, long offset,
                       long length, Bool delete, Atom requested_type, Atom* type,
                       int* format, unsigned long* count, unsigned long* remaining,
                       unsigned char** data) {
    (void)display;
    (void)offset;
    (void)length;
    (void)delete;
    *type = None;
    *format = 0;
    *count = *remaining = 0;
    *data = NULL;
    if (win == ROOT && property == CLIENTS_ATOM && has_client) {
        assert(requested_type == XA_WINDOW);
        Window* list = malloc(sizeof(*list));
        assert(list);
        *list = CLIENT;
        *data = (unsigned char*)list;
        *type = XA_WINDOW;
        *format = 32;
        *count = 1;
    } else if (win == CLIENT && property == PID_ATOM) {
        assert(requested_type == XA_CARDINAL);
        unsigned long* pid = malloc(sizeof(*pid));
        assert(pid);
        *pid = (unsigned long)getpid();
        *data = (unsigned char*)pid;
        *type = XA_CARDINAL;
        *format = 32;
        *count = bad_pid ? 0 : 1;
    }
    return Success;
}

Status XQueryTree(Display* display, Window win, Window* root, Window* parent,
                  Window** children, unsigned int* count) {
    (void)display;
    assert(win == ROOT);
    *root = ROOT;
    *parent = None;
    *children = malloc(sizeof(**children));
    assert(*children);
    **children = FRAME;
    *count = 1;
    return 1;
}

Status XGetWindowAttributes(Display* display, Window win, XWindowAttributes* attrs) {
    (void)display;
    assert(win == CLIENT);
    attrs->width = 550;
    attrs->height = 400;
    attrs->map_state = visible ? IsViewable : IsUnmapped;
    return 1;
}

Bool XTranslateCoordinates(Display* display, Window source, Window destination,
                           int src_x, int src_y, int* x, int* y, Window* child) {
    (void)display;
    assert(source == CLIENT && destination == ROOT && src_x == 0 && src_y == 0);
    *x = 21;
    *y = 34;
    *child = None;
    return can_translate;
}

Window XCreateWindow(Display* display, Window parent, int x, int y, unsigned int width,
                     unsigned int height, unsigned int border, int depth, unsigned int klass,
                     Visual* visual, unsigned long mask, XSetWindowAttributes* attrs) {
    (void)display;
    (void)border;
    (void)depth;
    (void)klass;
    (void)visual;
    (void)mask;
    assert(parent == ROOT && x == 21 && y == 34 && width == 550 && height == 400);
    assert(attrs->override_redirect);
    ++created;
    return OVERLAY;
}

int XMapRaised(Display* display, Window win) {
    (void)display;
    assert(win == OVERLAY);
    return 1;
}

int XDestroyWindow(Display* display, Window win) {
    (void)display;
    assert(win == OVERLAY);
    ++destroyed;
    return 1;
}

int XFlush(Display* display) {
    (void)display;
    return 1;
}

int main(void) {
    _XPrivDisplay fake_display = calloc(1, sizeof(*fake_display));
    assert(fake_display);
    fake_display->screens = &test_screen;
    s_display = (Display*)fake_display;

    ShowShabbatLockLinux();
    assert(!s_is_locked && created == 0);

    has_client = true;
    bad_pid = true;
    ShowShabbatLockLinux();
    assert(!s_is_locked && created == 0);

    bad_pid = false;
    visible = false;
    ShowShabbatLockLinux();
    assert(!s_is_locked && created == 0);

    visible = true;
    can_translate = false;
    ShowShabbatLockLinux();
    assert(!s_is_locked && created == 0);

    can_translate = true;
    ShowShabbatLockLinux();
    ShowShabbatLockLinux();
    assert(s_is_locked && created == 1);

    HideShabbatLockLinux();
    assert(!s_is_locked && destroyed == 1);
    free(fake_display);
    return 0;
}
