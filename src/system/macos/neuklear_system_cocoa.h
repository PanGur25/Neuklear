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
#include "neuklear_system_cocoa_pad.h"
#include "neuklear_system_cocoa_border.h"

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

#include "neuklear_system_cocoa_dock.h"
#include "neuklear_system_cocoa_owned.h"
#include "neuklear_system_cocoa_text.h"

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

/* -------------------------------------------------------------- clipboard */

static const char nkp_text_type[] = "public.utf8-plain-text";

static void
nkp_copy(nk_handle user, const char *text, int len)
{
    id board = nkp_send(NKP_CLASS("NSPasteboard"), "generalPasteboard");
    id type = nkp_string(nkp_text_type, sizeof(nkp_text_type) - 1);
    id string = nkp_string(text, (size_t)len);
    (void)user;
    if (string) {
        nkp_send(board, "clearContents");
        NKP_CALL(BOOL, (id, SEL, id, id))(board, NKP_SEL("setString:forType:"),
            string, type);
        nkp_send(string, "release");
    }
    nkp_send(type, "release");
}

static void
nkp_paste(nk_handle user, struct nk_text_edit *edit)
{
    id board = nkp_send(NKP_CLASS("NSPasteboard"), "generalPasteboard");
    id type = nkp_string(nkp_text_type, sizeof(nkp_text_type) - 1);
    const char *text = nkp_string_text(
        nkp_send_id(board, "stringForType:", type));
    (void)user;
    if (text) nk_textedit_paste(edit, text, (int)strlen(text));
    nkp_send(type, "release");
}

/* ------------------------------------------------------------------ keys */

enum { /* NSEventModifierFlags */
    NKP_SHIFT = 1 << 17,
    NKP_CONTROL = 1 << 18,
    NKP_OPTION = 1 << 19,
    NKP_COMMAND = 1 << 20
};

/* Which Neuklear keys a key stands for; up to two. "letter" is what it types
 * together with Command, in Latin letters in every keyboard layout. */
static void
nkp_translate(struct nk_system *p, unsigned int key, char letter,
    unsigned long modifiers, unsigned char out[2])
{
    static const struct { unsigned char key, a, b; } plain[] = {
        {36, NK_KEY_ENTER, 0}, {76, NK_KEY_ENTER, 0}, {48, NK_KEY_TAB, 0},
        {51, NK_KEY_BACKSPACE, 0}, {117, NK_KEY_DEL, 0},
        {53, NK_KEY_TEXT_RESET_MODE, 0},
        {126, NK_KEY_UP, 0}, {125, NK_KEY_DOWN, 0},
        {115, NK_KEY_TEXT_START, NK_KEY_SCROLL_START},
        {119, NK_KEY_TEXT_END, NK_KEY_SCROLL_END},
        {116, NK_KEY_SCROLL_UP, 0}, {121, NK_KEY_SCROLL_DOWN, 0},
        {122, NK_KEY_F1, 0}, {120, NK_KEY_F2, 0}, {99, NK_KEY_F3, 0},
        {118, NK_KEY_F4, 0}, {96, NK_KEY_F5, 0}, {97, NK_KEY_F6, 0},
        {98, NK_KEY_F7, 0}, {100, NK_KEY_F8, 0}, {101, NK_KEY_F9, 0},
        {109, NK_KEY_F10, 0}, {103, NK_KEY_F11, 0}, {111, NK_KEY_F12, 0}
    };
    const int command = (modifiers & NKP_COMMAND) != 0;
    const int option = (modifiers & NKP_OPTION) != 0;
    size_t i;

    out[0] = out[1] = NK_KEY_NONE;
    for (i = 0; i < sizeof(plain) / sizeof(plain[0]); ++i) {
        if (plain[i].key != key) continue;
        out[0] = plain[i].a;
        out[1] = plain[i].b;
        return;
    }
    if (key == 123) {
        out[0] = command ? NK_KEY_TEXT_LINE_START :
            option ? NK_KEY_TEXT_WORD_LEFT : NK_KEY_LEFT;
    } else if (key == 124) {
        out[0] = command ? NK_KEY_TEXT_LINE_END :
            option ? NK_KEY_TEXT_WORD_RIGHT : NK_KEY_RIGHT;
    } else if (key == 114) { /* Insert, called Help on some keyboards */
        out[0] = p->replace_mode ? NK_KEY_TEXT_REPLACE_MODE :
            NK_KEY_TEXT_INSERT_MODE;
        p->replace_mode = !p->replace_mode;
    } else if (command) {
        switch (letter) {
        case 'c': out[0] = NK_KEY_COPY; break;
        case 'v': out[0] = NK_KEY_PASTE; break;
        case 'x': out[0] = NK_KEY_CUT; break;
        case 'z': out[0] = (modifiers & NKP_SHIFT) ? NK_KEY_TEXT_REDO :
            NK_KEY_TEXT_UNDO; break;
        case 'a': out[0] = NK_KEY_TEXT_SELECT_ALL; break;
        case 'q': case 'w': p->closing = 1; break;
        default: break;
        }
    }
}

#include "neuklear_system_cocoa_scans.h"

NK_API const char*
nk_system_key_name(struct nk_system *p, enum nk_scans key)
{
    char name[NK_UTF_SIZE + 1];
    (void)p; (void)nkp_key_types;
    return nkp_key_name(name, key, 0);
}

static void
nkp_key_up(struct nk_system *p, unsigned int key)
{
    int i;
    if (key > 255) return;
    nk_input_scan(&p->gui->ctx, nkp_scan_from_code(key), 0);
    for (i = 0; i < 2; ++i) {
        const unsigned char action = p->held[key][i];
        p->held[key][i] = NK_KEY_NONE;
        if (action) nk_input_key(&p->gui->ctx, (enum nk_keys)action, 0);
    }
}

static void
nkp_key_down(struct nk_system *p, id event, unsigned int key,
    unsigned long modifiers)
{
    const char *text = nkp_string_text(nkp_send(event, "characters"));
    char letter = text ? text[0] : 0;
    unsigned char *held;
    int i;
    if (key > 255) return;
    if (letter >= 'A' && letter <= 'Z') letter = (char)(letter - 'A' + 'a');
    /* the letter first: a hotkey asks for it when the key goes down */
    nk_input_scan_letter(&p->gui->ctx, nkp_scan_from_code(key),
        letter >= 'a' && letter <= 'z' ?
        (enum nk_scans)(NK_SCAN_A + (letter - 'a')) : NK_SCAN_NONE);
    nk_input_scan(&p->gui->ctx, nkp_scan_from_code(key), 1);
    if (!(modifiers & (NKP_COMMAND | NKP_CONTROL)) &&
        !nkp_offer_key(p, event, text)) return;
    held = p->held[key];
    /* already down: automatic repeat of the same action */
    if (!held[0]) nkp_translate(p, key, letter, modifiers, held);
    for (i = 0; i < 2; ++i)
        if (held[i]) nk_input_key(&p->gui->ctx, (enum nk_keys)held[i], 1);
}

static void
nkp_modifiers(struct nk_system *p, unsigned long modifiers)
{
    struct nk_context *ctx = &p->gui->ctx;
    nk_input_key(ctx, NK_KEY_SHIFT, (modifiers & NKP_SHIFT) != 0);
    nk_input_key(ctx, NK_KEY_ALT, (modifiers & NKP_OPTION) != 0);
    /* Command does here what Ctrl does on the other systems */
    nk_input_key(ctx, NK_KEY_CTRL,
        (modifiers & (NKP_COMMAND | NKP_CONTROL)) != 0);
    nkp_scan_modifiers(ctx, modifiers);
}

/* ----------------------------------------------------------------- mouse */

/* Neuklear draws its own pointer, but only while the mouse is over us. Hiding
 * is counted by the system, so each time is made good exactly once. */
static void
nkp_show_pointer(struct nk_system *p, int inside)
{
    if (p->pointer_inside == inside) return;
    p->pointer_inside = inside;
    if (inside) {
        nkp_send(NKP_CLASS("NSCursor"), "hide");
        nk_style_show_cursor(&p->gui->ctx);
    } else {
        nkp_send(NKP_CLASS("NSCursor"), "unhide");
        nk_style_hide_cursor(&p->gui->ctx);
    }
}

/* While a value is dragged only the movement counts: the pointer is held in its
 * place, but its movements are still reported. */
static void
nkp_fix_pointer(struct nk_system *p)
{
    struct nk_mouse *m = &p->gui->ctx.input.mouse;
    const int fixed = m->grabbed != 0;
    if (p->pointer_fixed != fixed) {
        p->pointer_fixed = fixed;
        p->moved_x = p->moved_y = 0;
        CGAssociateMouseAndMouseCursorPosition(!fixed);
    }
    if (fixed) {
        const int x = (int)p->moved_x, y = (int)p->moved_y;
        nk_input_motion(&p->gui->ctx, (int)m->prev.x + x, (int)m->prev.y + y);
        m->pos = m->prev;
        p->moved_x -= x; /* parts of a pixel wait for the next frame */
        p->moved_y -= y;
    }
}

/* All methods of the view that are about the mouse. */
static void
nkp_mouse_event(id view, SEL method, id event)
{
    struct nk_system *p = nkp_of(view);
    const struct nkp_child *child;
    struct nk_context *ctx;
    long type, number;
    enum nk_buttons button = NK_BUTTON_LEFT;
    CGPoint at;
    int x, y, down, inside;
    (void)method;
    if (!p || !p->gui || p->family.blocked) return;
    ctx = &p->gui->ctx;
    type = nkp_get_long(event, "type");
    if (type == 9) { /* NSEventTypeMouseExited */
        nkp_show_pointer(p, 0);
        return;
    }
    if (type == 22) { /* NSEventTypeScrollWheel */
        double dx = nkp_get_double(event, "scrollingDeltaX");
        double dy = nkp_get_double(event, "scrollingDeltaY");
        if (nkp_get_bool(event, "hasPreciseScrollingDeltas")) {
            dx /= 10; /* a touchpad counts pixels, a wheel counts lines */
            dy /= 10;
        }
        nk_input_scroll(ctx, nk_vec2((float)dx, (float)dy));
        return;
    }

    child = nkp_find_child(p, view);
    if (child) {
        at = nkp_pointer_place(p);
    } else {
        at = NKP_CALL(CGPoint, (id, SEL))(event, NKP_SEL("locationInWindow"));
        at = NKP_CALL(CGPoint, (id, SEL, CGPoint, id))(view,
            NKP_SEL("convertPoint:fromView:"), at, (id)0);
    }
    x = (int)at.x;
    y = (int)at.y;
    if (child) {
        const int left = child->x - p->children.x;
        const int top = child->y - p->children.y;
        inside = x >= left && y >= top && x < left + child->width &&
            y < top + child->height;
    } else {
        inside = x >= 0 && y >= 0 && x < p->width && y < p->height;
    }
    switch (type) {
    case 5: case 6: case 7: case 8: case 27: /* moved, dragged, entered */
        if (inside) nkp_show_pointer(p, 1);
        if (type == 8) return;
        if (p->pointer_fixed) {
            p->moved_x += nkp_get_double(event, "deltaX");
            p->moved_y += nkp_get_double(event, "deltaY");
        } else {
            nk_input_motion(ctx, x, y);
        }
        return;
    case 1: case 2: break;
    case 3: case 4: button = NK_BUTTON_RIGHT; break;
    case 25: case 26:
        number = nkp_get_long(event, "buttonNumber");
        if (number < 2 || number > 4) return;
        button = number == 2 ? NK_BUTTON_MIDDLE :
            number == 3 ? NK_BUTTON_X1 : NK_BUTTON_X2;
        break;
    default: return;
    }
    if (p->pointer_fixed) {
        x = (int)ctx->input.mouse.pos.x;
        y = (int)ctx->input.mouse.pos.y;
    }
    down = type == 1 || type == 3 || type == 25;
    /* the windows of the dock leave the keyboard to the main one */
    if (down && child && !nkp_get_bool(p->window, "isKeyWindow")) {
        nkp_send(p->window, "makeKeyWindow");
        nkp_send_bool(nkp_send(NKP_CLASS("NSApplication"),
            "sharedApplication"), "activateIgnoringOtherApps:", YES);
    }
    if (button == NK_BUTTON_LEFT && (!down ||
        nkp_get_long(event, "clickCount") % 2 == 0))
        nk_input_button(ctx, NK_BUTTON_DOUBLE, x, y, down);
    nk_input_button(ctx, button, x, y, down);
}

/* Somebody else receives the releases from now on. */
static void
nkp_release_everything(struct nk_system *p)
{
    const struct nk_vec2 at = p->gui->ctx.input.mouse.pos;
    unsigned int key;
    int button;
    for (key = 0; key < 256; ++key) nkp_key_up(p, key);
    nkp_modifiers(p, 0);
    for (button = 0; button < NK_BUTTON_MAX; ++button)
        nk_input_button(&p->gui->ctx, (enum nk_buttons)button, (int)at.x,
            (int)at.y, 0);
    nkp_show_pointer(p, 0);
}

/* --------------------------------------------------------------- classes */

static BOOL
nkp_yes(id self, SEL method)
{
    (void)self; (void)method;
    return YES;
}

/* A window of the dock never becomes the one with the keyboard. Without this
 * the first click would only wake the program up. */
static BOOL
nkp_accepts_first_click(id view, SEL method, id event)
{
    const struct nk_system *p = nkp_of(view);
    (void)method; (void)event;
    return p && nkp_find_child(p, view) ? YES : NO;
}

/* Paints what was drawn in the last frame. */
static void
nkp_draw_view(id view, SEL method, CGRect dirty)
{
    struct nk_system *p = nkp_of(view);
    CGContextRef context;
    CGColorSpaceRef colors;
    CGDataProviderRef data;
    CGImageRef image = 0;
    const struct nkp_child *child;
    const void *pixels;
    size_t width, height;
    (void)method; (void)dirty;
    if (!p || !p->renderer) return; /* the window is just being made */
    child = nkp_find_child(p, view);
    if (!child && !p->renderer->call->uses_frame) return;
    pixels = child ? child->pane.pixels : p->pixels;
    width = (size_t)(child ? child->width : p->width);
    height = (size_t)(child ? child->height : p->height);
    if (!pixels) return;
    context = NKP_CALL(CGContextRef, (id, SEL))(nkp_send(
        NKP_CLASS("NSGraphicsContext"), "currentContext"),
        NKP_SEL("CGContext"));
    if (!context) return;
    colors = CGColorSpaceCreateDeviceRGB();
    data = CGDataProviderCreateWithData(0, pixels, width * height * 4, 0);
    if (colors && data)
        image = CGImageCreate(width, height, 8, 32, width * 4, colors,
            (CGBitmapInfo)
            ((unsigned)kCGImageAlphaNoneSkipFirst |
            (unsigned)kCGBitmapByteOrder32Host), data, 0, false,
            kCGRenderingIntentDefault);
    if (image) {
        /* y goes down in our view, but up in a picture */
        CGContextSaveGState(context);
        CGContextTranslateCTM(context, 0, (CGFloat)height);
        CGContextScaleCTM(context, 1, -1);
        CGContextSetInterpolationQuality(context, kCGInterpolationNone);
        CGContextDrawImage(context, CGRectMake(0, 0, (CGFloat)width,
            (CGFloat)height), image);
        CGContextRestoreGState(context);
        CGImageRelease(image);
    }
    if (data) CGDataProviderRelease(data);
    if (colors) CGColorSpaceRelease(colors);
}

/* The program decides whether the window closes. */
static BOOL
nkp_should_close(id delegate, SEL method, id window)
{
    struct nk_system *p = nkp_of(delegate);
    (void)method; (void)window;
    if (p && !p->family.blocked) p->closing = 1;
    return NO;
}

static void
nkp_lost_focus(id delegate, SEL method, id message)
{
    struct nk_system *p = nkp_of(delegate);
    (void)method; (void)message;
    if (p && p->gui) nkp_release_everything(p);
}

static Class
nkp_new_class(const char *name, const char *parent)
{
    Class made = objc_allocateClassPair(objc_getClass(parent), name, 0);
    /* the alignment is a power of two */
    if (made) class_addIvar(made, "system", sizeof(void*),
        sizeof(void*) == 8 ? 3 : 2, "^v");
    return made;
}

/* The classes of our view and of the delegate of our window, made once. The
 * strings describe result, object, method name and arguments. */
static int
nkp_make_classes(Class *view, Class *delegate)
{
    static const char *const mouse[] = {
        "mouseDown:", "mouseUp:", "mouseMoved:", "mouseDragged:",
        "rightMouseDown:", "rightMouseUp:", "rightMouseDragged:",
        "otherMouseDown:", "otherMouseUp:", "otherMouseDragged:",
        "mouseEntered:", "mouseExited:", "scrollWheel:"
    };
    size_t i;
    *view = objc_getClass("NeuklearSystemView");
    *delegate = objc_getClass("NeuklearSystemDelegate");
    if (!*view) {
        *view = nkp_new_class("NeuklearSystemView", "NSView");
        if (!*view) return 0;
        for (i = 0; i < sizeof(mouse) / sizeof(mouse[0]); ++i)
            class_addMethod(*view, NKP_SEL(mouse[i]), (IMP)nkp_mouse_event,
                "v@:@");
        class_addMethod(*view, NKP_SEL("drawRect:"), (IMP)nkp_draw_view,
            "v@:{CGRect={CGPoint=dd}{CGSize=dd}}");
        class_addMethod(*view, NKP_SEL("isFlipped"), (IMP)nkp_yes, "c@:");
        class_addMethod(*view, NKP_SEL("isOpaque"), (IMP)nkp_yes, "c@:");
        class_addMethod(*view, NKP_SEL("acceptsFirstResponder"), (IMP)nkp_yes,
            "c@:");
        class_addMethod(*view, NKP_SEL("acceptsFirstMouse:"),
            (IMP)nkp_accepts_first_click, "c@:@");
        nkp_add_text_methods(*view);
        objc_registerClassPair(*view);
    }
    if (!*delegate) {
        *delegate = nkp_new_class("NeuklearSystemDelegate", "NSObject");
        if (!*delegate) return 0;
        class_addMethod(*delegate, NKP_SEL("windowShouldClose:"),
            (IMP)nkp_should_close, "c@:@");
        class_addMethod(*delegate, NKP_SEL("windowDidResignKey:"),
            (IMP)nkp_lost_focus, "v@:@");
        objc_registerClassPair(*delegate);
    }
    return 1;
}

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
