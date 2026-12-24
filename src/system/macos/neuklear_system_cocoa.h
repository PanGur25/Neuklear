/*
 * neuklear_system_cocoa.h - the macOS part of neuklear_system.h, which
 * includes this file itself. Not meant to be included by programs.
 *
 * Plain C: Cocoa is reached through the functions of neuklear_objc.h. Pixels
 * are units of the window here, a screen of high density shows each of them as
 * four. Text is in neuklear_system_cocoa_text.h, the windows of a dock are in
 * neuklear_system_cocoa_dock.h.
 */
#include <ApplicationServices/ApplicationServices.h>
#include <mach-o/dyld.h>

#include "../portable/neuklear_system_posix.h"
#include "neuklear_objc.h"

/* What a renderer gets, see neuklear_system_renderer.h. */
struct nkp_native {
    struct nk_system *system;
    id view;
};

/* A window of its own for a floating window of the dock. */
struct nkp_pane {
    id window, view;
    void *pixels;
};
#include "../portable/neuklear_system_dock.h"
#include "../portable/neuklear_system_owned.h"
#include "cocoa/neuklear_system_cocoa_pad.h"
#include "cocoa/neuklear_system_cocoa_border.h"

struct nk_system {
    id window, view, delegate;
    struct nk_software_context *gui;
    void *pixels; /* 32 bits per pixel, first row on top */
    int width, height;
    int closing;
    double frame_start, next_frame;

    /* What each key did when it went down. */
    unsigned char held[256][2];
    int replace_mode;
    int pointer_inside; /* then only ours is visible */
    int pointer_fixed;  /* while a value is dragged */
    double moved_x, moved_y; /* since the last frame, while it is fixed */
    struct nkp_border border;

    char *typed; /* not yet accepted by Neuklear */
    size_t typed_len, typed_room;
    unsigned long composed; /* length of the text an input method works on */
    int key_is_ours; /* the input method has no use for it */

    struct nkp_children children;
    struct nkp_family family;

    struct nkp_renderer *renderer;

    int input_open; /* between nk_input_begin() and nk_input_end() */
    struct nkp_pad pad;
};

/* The one that a view or a delegate of ours belongs to. */
static struct nk_system*
nkp_of(id object)
{
    void *p = 0;
    object_getInstanceVariable(object, "system", &p);
    return (struct nk_system*)p;
}

/* The one of our windows that an event is for, NULL if it is another one. */
static struct nk_system*
nkp_receiver(id event)
{
    id window = nkp_send(event, "window");
    id view = window ? nkp_send(window, "contentView") : 0;
    if (!view || object_getClass(view) != objc_getClass("NeuklearSystemView"))
        return 0;
    return nkp_of(view);
}

static id nkp_new_view(struct nk_system *p, CGRect inside);

#include "cocoa/neuklear_system_cocoa_dock.h"
#include "cocoa/neuklear_system_cocoa_owned.h"
#include "cocoa/neuklear_system_cocoa_text.h"

/* ----------------------------------------------------------------- files */

static char*
nkp_program_path(void)
{
    uint32_t room = 0;
    char *path;
    _NSGetExecutablePath(0, &room); /* only tells how much is needed */
    path = (char*)malloc((size_t)room + 1);
    if (path && _NSGetExecutablePath(path, &room) != 0) {
        free(path);
        path = 0;
    }
    return path;
}

#include "cocoa/neuklear_system_cocoa_input.h"
#include "cocoa/neuklear_system_cocoa_classes.h"

/* ---------------------------------------------------------------- window */

static struct nk_software_pl
nkp_pixel_format(const struct nk_system *p)
{
    struct nk_software_pl format;
    memset(&format, 0, sizeof(format));
    format.bytesPerPixel = 4;
    format.rshift = 16;
    format.gshift = 8;
    if (p->renderer->call->uses_frame) format.aloss = 8;
    else format.ashift = 24;
    return format;
}

/* Gives the frame the size of the view. Without memory the old one stays. */
static int
nkp_resize(struct nk_system *p)
{
    const CGRect bounds = nkp_get_rect(p->view, "bounds");
    const int w = (int)bounds.size.width, h = (int)bounds.size.height;
    void *pixels;
    if (w < 1 || h < 1) return p->pixels != 0;
    if (w == p->width && h == p->height) return 1;
    pixels = calloc((size_t)w * (size_t)h, 4);
    if (!pixels) return 0;
    free(p->pixels);
    p->pixels = pixels;
    p->width = w;
    p->height = h;
    if (p->gui) nk_software_resize_fb(p->gui, pixels, (unsigned)w, (unsigned)h,
        (unsigned)w * 4u, nkp_pixel_format(p));
    return 1;
}

static void
nkp_show_frame(struct nk_system *p)
{
    nkp_send_bool(p->view, "setNeedsDisplay:", YES);
    nkp_send(p->view, "displayIfNeeded");
}

static id
nkp_start_application(void)
{
    id app = nkp_send(NKP_CLASS("NSApplication"), "sharedApplication");
    static int started;
    if (!started) {
        started = 1;
        /* an ordinary program with an icon, even without a bundle */
        NKP_CALL(BOOL, (id, SEL, long))(app,
            NKP_SEL("setActivationPolicy:"), 0l);
        /* a letter that is held down repeats; the list of accents that the
         * system shows otherwise wants to replace text we do not know */
        nkp_send_id(nkp_send(NKP_CLASS("NSUserDefaults"),
            "standardUserDefaults"), "registerDefaults:",
            NKP_CALL(id, (id, SEL, id, id))(NKP_CLASS("NSDictionary"),
            NKP_SEL("dictionaryWithObject:forKey:"),
            NKP_CALL(id, (id, SEL, BOOL))(NKP_CLASS("NSNumber"),
            NKP_SEL("numberWithBool:"), NO), nkp_send(nkp_string(
            "ApplePressAndHoldEnabled", 24), "autorelease")));
        nkp_send(app, "finishLaunching");
    }
    return app;
}

/* A view that shows our pixels and reports the mouse; release it. */
static id
nkp_new_view(struct nk_system *p, CGRect inside)
{
    id area, view = NKP_CALL(id, (id, SEL, CGRect))(nkp_send(
        NKP_CLASS("NeuklearSystemView"), "alloc"),
        NKP_SEL("initWithFrame:"), inside);
    if (!view) return 0;
    object_setInstanceVariable(view, "system", p);
    /* reports the mouse even if no button is down: entering and leaving,
     * moving, in the active program, in the visible part, while dragging */
    area = NKP_CALL(id, (id, SEL, CGRect, unsigned long, id, id))(
        nkp_send(NKP_CLASS("NSTrackingArea"), "alloc"),
        NKP_SEL("initWithRect:options:owner:userInfo:"), inside,
        0x01ul | 0x02ul | 0x40ul | 0x200ul | 0x400ul, view, (id)0);
    nkp_send_id(view, "addTrackingArea:", area);
    nkp_send(area, "release");
    return view;
}

static int
nkp_open_window(struct nk_system *p, int width, int height)
{
    const CGRect inside = CGRectMake(0, 0, width, height);
    Class view, delegate;
    if (!nkp_make_classes(&view, &delegate)) return 0;
    p->window = NKP_CALL(id, (id, SEL, CGRect, unsigned long, unsigned long,
        BOOL))(nkp_send(NKP_CLASS("NSWindow"), "alloc"),
        NKP_SEL("initWithContentRect:styleMask:backing:defer:"), inside,
        15ul /* title, close, minimise, resize */, 2ul /* buffered */, NO);
    if (!p->window) return 0;
    nkp_send_bool(p->window, "setReleasedWhenClosed:", NO);
    p->delegate = nkp_send(nkp_send((id)delegate, "alloc"), "init");
    p->view = nkp_new_view(p, inside);
    if (!p->delegate || !p->view) return 0;
    object_setInstanceVariable(p->delegate, "system", p);
    nkp_send_id(p->window, "setDelegate:", p->delegate);
    nkp_send_id(p->window, "setContentView:", p->view);
    nkp_send_id(p->window, "makeFirstResponder:", p->view);
    return 1;
}

static struct nk_system*
nkp_open(const char *title, int width, int height, struct nkp_wish *wish)
{
    struct nkp_native native;
    struct nk_system *p;
    void *pool;
    id app;
    if (width < 1 || height < 1) return 0;
    p = (struct nk_system*)calloc(1, sizeof(*p));
    if (!p) return 0;
    pool = objc_autoreleasePoolPush();
    app = nkp_start_application();
    memset(&native, 0, sizeof(native));
    native.system = p;
    if (wish->prepare && !wish->prepare(wish, &native)) goto failed;
    if (!nkp_open_window(p, width, height)) goto failed;
    nk_system_set_title(p, title ? title : "");
    if (wish->owner) nkp_tie(p, wish->owner);
    else nkp_send(p->window, "center");
    nkp_send_id(p->window, "makeKeyAndOrderFront:", 0);
    nkp_send_bool(app, "activateIgnoringOtherApps:", YES);
    native.view = p->view;
    p->renderer = wish->open(wish, &native);
    if (!p->renderer) goto failed;

    if (!nkp_resize(p)) goto failed;
    p->gui = nk_software_init(p->pixels, 0, (unsigned)p->width,
        (unsigned)p->height, (unsigned)p->width * 4u, nkp_pixel_format(p));
    if (!p->gui) goto failed;
    p->gui->ctx.clip.copy = nkp_copy;
    p->gui->ctx.clip.paste = nkp_paste;
    p->gui->ctx.clip.userdata = nk_handle_ptr(p);
    nk_style_hide_cursor(&p->gui->ctx);
    p->frame_start = p->next_frame = nk_system_time();
    nk_input_begin(&p->gui->ctx);
    p->input_open = 1;
    if (wish->owner) nkp_join_family(p, wish->owner, wish->blocks);
    objc_autoreleasePoolPop(pool);
    return p;

failed:
    nk_system_close(p);
    objc_autoreleasePoolPop(pool);
    return 0;
}

NK_API void
nk_system_close(struct nk_system *p)
{
    struct nk_system *owner;
    void *pool;
    int had_keys;
    if (!p) return;
    pool = objc_autoreleasePoolPush();
    if (p->gui) nkp_show_pointer(p, 0);
    owner = p->family.owner;
    had_keys = p->window && nkp_get_bool(p->window, "isKeyWindow");
    nkp_leave_family(p);
    if (owner && p->window) nkp_untie(p, owner);
    while (p->children.first) nkp_close_child(p, &p->children.first);
    if (p->pointer_fixed) CGAssociateMouseAndMouseCursorPosition(1);
    if (p->renderer) p->renderer->call->close(p->renderer);
    /* the system may keep them a little longer than we do */
    if (p->view) object_setInstanceVariable(p->view, "system", 0);
    if (p->delegate) object_setInstanceVariable(p->delegate, "system", 0);
    if (p->window) {
        nkp_send_id(p->window, "setDelegate:", 0);
        nkp_send(p->window, "close");
        nkp_send(p->window, "release");
    }
    if (owner && had_keys)
        nkp_send_id(owner->window, "makeKeyAndOrderFront:", 0);
    if (p->view) nkp_send(p->view, "release");
    if (p->delegate) nkp_send(p->delegate, "release");
    nk_software_shutdown(p->gui);
    free(p->typed);
    free(p->pixels);
    free(p);
    objc_autoreleasePoolPop(pool);
}

NK_API struct nk_context*
nk_system_context(struct nk_system *p)
{
    return p ? &p->gui->ctx : 0;
}

NK_API void
nk_system_set_title(struct nk_system *p, const char *title)
{
    id string = nkp_string(title, strlen(title));
    if (!string) return;
    nkp_send_id(p->window, "setTitle:", string);
    nkp_send(string, "release");
}

NK_API void
nk_system_get_size(const struct nk_system *p, int *width, int *height)
{
    if (width) *width = p->width;
    if (height) *height = p->height;
}

/* ----------------------------------------------------------------- frame */

static struct nk_vec2
nkp_mouse_on_screen(void)
{
    const CGPoint at = NKP_CALL(CGPoint, (id, SEL))(NKP_CLASS("NSEvent"),
        NKP_SEL("mouseLocation"));
    return nk_vec2((float)at.x, (float)at.y);
}

/* Whether the button went down on the border of the window. */
static int
nkp_take_border(struct nk_system *p, id event)
{
    enum { RESIZABLE = 1 << 3, FULL_SCREEN = 1 << 14 }; /* NSWindowStyleMask */
    const long style = nkp_get_long(p->window, "styleMask");
    CGRect frame;
    CGPoint at;
    /* a second click is for Cocoa: it makes the window as large as the screen */
    if (!(style & RESIZABLE) || (style & FULL_SCREEN) ||
        nkp_get_long(event, "clickCount") > 1) return 0;
    frame = nkp_get_rect(p->window, "frame");
    at = NKP_CALL(CGPoint, (id, SEL))(event, NKP_SEL("locationInWindow"));
    p->border.edges = nkp_edges_at(nk_vec2((float)at.x, (float)at.y),
        (float)frame.size.width, (float)frame.size.height);
    if (!p->border.edges) return 0;
    p->border.frame = nk_rect((float)frame.origin.x, (float)frame.origin.y,
        (float)frame.size.width, (float)frame.size.height);
    p->border.mouse = nkp_mouse_on_screen();
    nkp_send_id(p->window, "makeKeyAndOrderFront:", 0);
    return 1;
}

/* Once per frame: the border that is held goes after the mouse. */
static void
nkp_follow_border(struct nk_system *p)
{
    struct nk_rect r;
    CGSize least;
    if (!p->border.edges) return;
    least = NKP_CALL(CGSize, (id, SEL))(p->window, NKP_SEL("minSize"));
    r = nkp_border_frame(&p->border, nkp_mouse_on_screen(),
        nk_vec2(NK_MAX((float)least.width, 100), NK_MAX((float)least.height, 60)));
    NKP_CALL(void, (id, SEL, CGRect, BOOL))(p->window, NKP_SEL("setFrame:display:"),
        CGRectMake(r.x, r.y, r.w, r.h), NO);
    if (!(nkp_get_long(NKP_CLASS("NSEvent"), "pressedMouseButtons") & 1))
        p->border.edges = 0;
}

/* Keys are taken here, before Cocoa sees them: it would beep and keep back the
 * release of a key that was pressed together with Command. */
static void
nkp_handle_event(id app, id event)
{
    const long type = nkp_get_long(event, "type");
    if (nkp_keep_from_owner(event, type)) return;
    if (type >= 10 && type <= 12) { /* key down, key up, modifiers */
        struct nk_system *p = nkp_receiver(event);
        const unsigned long modifiers =
            (unsigned long)nkp_get_long(event, "modifierFlags");
        if (p && p->gui) {
            nkp_modifiers(p, modifiers);
            if (type == 12) return;
            {const unsigned int key = NKP_CALL(unsigned short, (id, SEL))(
                event, NKP_SEL("keyCode"));
            if (type == 10) nkp_key_down(p, event, key, modifiers);
            else nkp_key_up(p, key);}
            return;
        }
    } else if (type == 1 || type == 2 || type == 6) { /* left button: down, up, dragged */
        struct nk_system *p = nkp_receiver(event);
        if (p && p->gui && nkp_send(event, "window") == p->window) {
            if (type == 1 && nkp_take_border(p, event)) return;
            if (type != 1 && p->border.edges) return; /* followed in every frame */
        }
    }
    nkp_send_id(app, "sendEvent:", event);
}

NK_API int
nk_system_begin_frame(struct nk_system *p)
{
    struct nk_context *ctx = &p->gui->ctx;
    void *pool = objc_autoreleasePoolPush();
    id app = nkp_send(NKP_CLASS("NSApplication"), "sharedApplication");
    id mode = nkp_string("kCFRunLoopDefaultMode", 21);
    id past = nkp_send(NKP_CLASS("NSDate"), "distantPast"); /* do not wait */
    int go_on;

    /* Input is open since the end of the last frame: with several windows, the
     * loop below also delivers events of the others, at any time. */
    nkp_start_frame(ctx, &p->frame_start);
    if (!p->input_open) nk_input_begin(ctx); /* the last frame was not ended */
    nkp_check_interruption(p, ctx);
    nkp_check_text(p);
    /* Neuklear accepts only NK_INPUT_MAX bytes of text per frame. The rest
     * stays in the queue for the next one. */
    while (ctx->input.keyboard.text_len + NK_UTF_SIZE < NK_INPUT_MAX) {
        id event = NKP_CALL(id, (id, SEL, unsigned long, id, id, BOOL))(app,
            NKP_SEL("nextEventMatchingMask:untilDate:inMode:dequeue:"),
            ~0ul, past, mode, YES);
        if (!event) break;
        nkp_handle_event(app, event);
    }
    nkp_fix_pointer(p);
    nkp_pad_read(&p->pad, ctx, !p->family.blocked &&
        nkp_get_bool(p->window, "isKeyWindow"));
    nk_input_end(ctx);
    p->input_open = 0;
    nkp_follow_border(p);
    nkp_resize(p);
    nkp_follow_main(p);
    p->renderer->call->begin(p->renderer, p->width, p->height);
    nkp_send(mode, "release");
    objc_autoreleasePoolPop(pool);
    go_on = !p->closing;
    p->closing = 0;
    return go_on;
}

NK_API void
nk_system_end_frame(struct nk_system *p, struct nk_color background)
{
    void *pool = objc_autoreleasePoolPush();
    /* the children first, for the main window ends the frame */
    if ((p->children.dock || p->children.first) &&
        !nkp_get_bool(p->window, "isMiniaturized")) {
        /* without windows of their own the panels go back into the main one */
        if (!nkp_update_children(p, &p->children, &p->gui->ctx, background))
            nkp_give_up_dock(p, &p->children);
        nk_select_surface(&p->gui->ctx, 0);
    }
    p->renderer->call->draw(p->renderer, p->gui, background);
    p->renderer->call->show(p->renderer);
    objc_autoreleasePoolPop(pool);
    nk_input_begin(&p->gui->ctx);
    p->input_open = 1;
    nkp_wait_for_next_frame(&p->next_frame);
}
