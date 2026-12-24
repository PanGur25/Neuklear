/*
 * neuklear_system_win32.h - the Windows part of neuklear_system.h, which
 * includes this file itself. Not meant to be included by programs.
 */
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <mmsystem.h>

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "winmm.lib")
#endif

/* What a renderer gets, see neuklear_system_renderer.h. */
struct nkp_native {
    struct nk_system *system;
    HWND window;
};

/* A window of its own for a floating window of the dock. */
struct nkp_pane {
    HWND window;
    void *pixels;
};
#include "../portable/neuklear_system_dock.h"
#include "../portable/neuklear_system_owned.h"
#include "../portable/neuklear_scan_codes.h"
#include "win32/neuklear_system_win32_pad.h"

struct nk_system {
    HWND window;
    struct nk_software_context *gui;
    void *pixels; /* 32 bits per pixel, first row on top */
    int width, height;             /* of the frame in pixels[] */
    int wanted_width, wanted_height; /* of the window */
    int closing;
    int uses_pump; /* see neuklear_system_win32_pump.h */
    double frame_start, next_frame;

    /* What each virtual key did when it went down. */
    unsigned char held[256][2];
    int replace_mode;
    WCHAR high_surrogate;
    int buttons_down;
    HWND mouse_window; /* the one of our windows that the mouse is in */

    struct nkp_renderer *renderer;

    struct nkp_children children;
    struct nkp_family family;

    int input_open; /* between nk_input_begin() and nk_input_end() */
    struct nkp_pad pad;
    char key_name[NK_UTF_SIZE + 1];
};

static const WCHAR nkp_class_name[] = L"NeuklearSystem";

#include "win32/neuklear_system_win32_files.h"
#include "win32/neuklear_system_win32_input.h"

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

/* The renderer always has a valid frame: without memory the old one stays. */
static void
nkp_resize(struct nk_system *p)
{
    void *pixels;
    const int w = p->wanted_width, h = p->wanted_height;
    if (w < 1 || h < 1 || (w == p->width && h == p->height)) return;
    pixels = calloc((size_t)w * (size_t)h, 4);
    if (!pixels) return;
    free(p->pixels);
    p->pixels = pixels;
    p->width = w;
    p->height = h;
    nk_software_resize_fb(p->gui, pixels, (unsigned)w, (unsigned)h,
        (unsigned)w * 4u, nkp_pixel_format(p));
}

static void
nkp_show_pixels(HDC dc, const void *pixels, int width, int height)
{
    BITMAPINFO info;
    memset(&info, 0, sizeof(info));
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height; /* first row on top */
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    SetDIBitsToDevice(dc, 0, 0, (DWORD)width, (DWORD)height, 0, 0, 0,
        (UINT)height, pixels, &info, DIB_RGB_COLORS);
}

static void
nkp_show_frame(struct nk_system *p)
{
    HDC dc = GetDC(p->window);
    if (!dc) return;
    nkp_show_pixels(dc, p->pixels, p->width, p->height);
    ReleaseDC(p->window, dc);
}

static struct nkp_child*
nkp_find_child(const struct nk_system *p, HWND window)
{
    struct nkp_child *child = p->children.first;
    while (child && child->pane.window != window) child = child->next;
    return child;
}

/* Paints what was drawn in the last frame. */
static void
nkp_paint(struct nk_system *p, HWND window)
{
    const struct nkp_child *child = nkp_find_child(p, window);
    PAINTSTRUCT paint;
    HDC dc = BeginPaint(window, &paint);
    if (child) {
        nkp_show_pixels(dc, child->pane.pixels, child->width,
            child->height);
    } else if (p->renderer->call->uses_frame) {
        /* right after a new size the frame still has the old one */
        RECT rest = paint.rcPaint;
        rest.left = p->width;
        if (rest.left < rest.right)
            FillRect(dc, &rest, (HBRUSH)GetStockObject(BLACK_BRUSH));
        rest = paint.rcPaint;
        rest.top = p->height;
        if (rest.top < rest.bottom)
            FillRect(dc, &rest, (HBRUSH)GetStockObject(BLACK_BRUSH));
        nkp_show_pixels(dc, p->pixels, p->width, p->height);
    }
    EndPaint(window, &paint);
}

#include "win32/neuklear_system_win32_pump.h"

/* What a window with a question in front of it does not get. Windows itself keeps
 * it from the main one, but not from the floating windows of its dock. */
static int
nkp_is_input(UINT message)
{
    return (message >= WM_MOUSEFIRST && message <= WM_MOUSEHWHEEL) ||
        (message >= WM_KEYFIRST && message <= WM_KEYLAST) ||
        message == WM_MOUSEACTIVATE || message == WM_SETCURSOR;
}

static LRESULT CALLBACK
nkp_window_proc(HWND window, UINT message, WPARAM w, LPARAM l)
{
    struct nk_system *p =
        (struct nk_system*)GetWindowLongPtrW(window, GWLP_USERDATA);
    if (!p || !p->gui) return DefWindowProcW(window, message, w, l);
    if (p->family.blocked && nkp_is_input(message))
        return message == WM_MOUSEACTIVATE ? MA_NOACTIVATEANDEAT :
            DefWindowProcW(window, message, w, l);

    switch (message) {
    case WM_CLOSE:
        if (!p->family.blocked) p->closing = 1;
        return 0;
    case WM_SIZE:
        if (window == p->window && w != SIZE_MINIMIZED) {
            p->wanted_width = LOWORD(l);
            p->wanted_height = HIWORD(l);
        }
        return 0;
    case WM_WINDOWPOSCHANGED: { /* sends WM_SIZE */
        const LRESULT result = DefWindowProcW(window, message, w, l);
        nkp_pump_yield();
        return result;
    }
    case WM_NCLBUTTONDOWN:
    case WM_NCRBUTTONDOWN:
    case WM_NCRBUTTONUP:
    case WM_SYSCOMMAND:
        return nkp_pump_long_call(window, message, w, l);
    case WM_TIMER:
        if (w != NKP_PUMP_TIMER) break;
        nkp_pump_yield();
        return 0;
    case WM_ERASEBKGND:
        return 1; /* each frame covers the whole window */
    case WM_PAINT:
        nkp_paint(p, window);
        return 0;
    case WM_KILLFOCUS: /* between our own windows nothing gets lost */
        if ((HWND)w != p->window && !nkp_find_child(p, (HWND)w))
            nkp_release_everything(p);
        return 0;
    case WM_MOUSEACTIVATE: {
        const struct nkp_child *child = nkp_find_child(p, window);
        if (child && child->popup) return MA_NOACTIVATE;
        break;
    }

    case WM_KEYDOWN:
        nkp_scan(p, w, l, 1);
        nkp_key_down(p, (unsigned int)w);
        return 0;
    case WM_KEYUP:
        nkp_scan(p, w, l, 0);
        nkp_key_up(p, (unsigned int)w);
        return 0;
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
        nkp_scan(p, w, l, message == WM_SYSKEYDOWN);
        if (message == WM_SYSKEYDOWN) nkp_key_down(p, (unsigned int)w);
        else nkp_key_up(p, (unsigned int)w);
        /* Alt and F10 alone would open the window menu and stop the program */
        if (w == VK_MENU || w == VK_F10) return 0;
        break; /* Alt+F4 and the like */
    case WM_CHAR:
        nkp_type(p, (WCHAR)w);
        return 0;

    case WM_SETCURSOR:
        if (LOWORD(l) != HTCLIENT) break;
        SetCursor(0);
        return 1;
    case WM_MOUSELEAVE:
        if (window == p->mouse_window) nkp_show_pointer(p, 0);
        return 0;
    case WM_MOUSEMOVE:
        nkp_show_pointer(p, window);
        if (!p->gui->ctx.input.mouse.grabbed) {
            const POINT at = nkp_mouse_at(p, window, l);
            nk_input_motion(&p->gui->ctx, at.x, at.y);
        }
        return 0;
    case WM_LBUTTONDBLCLK: /* comes in place of the second press */
        nkp_button(p, window, NK_BUTTON_DOUBLE, l, 1);
        nkp_button(p, window, NK_BUTTON_LEFT, l, 1);
        return 0;
    case WM_LBUTTONDOWN:
        nkp_button(p, window, NK_BUTTON_LEFT, l, 1);
        return 0;
    case WM_LBUTTONUP:
        nkp_button(p, window, NK_BUTTON_DOUBLE, l, 0);
        nkp_button(p, window, NK_BUTTON_LEFT, l, 0);
        return 0;
    case WM_RBUTTONDOWN:
    case WM_RBUTTONDBLCLK:
        nkp_button(p, window, NK_BUTTON_RIGHT, l, 1);
        return 0;
    case WM_RBUTTONUP:
        nkp_button(p, window, NK_BUTTON_RIGHT, l, 0);
        return 0;
    case WM_MBUTTONDOWN:
    case WM_MBUTTONDBLCLK:
        nkp_button(p, window, NK_BUTTON_MIDDLE, l, 1);
        return 0;
    case WM_MBUTTONUP:
        nkp_button(p, window, NK_BUTTON_MIDDLE, l, 0);
        return 0;
    case WM_XBUTTONDOWN:
    case WM_XBUTTONDBLCLK:
    case WM_XBUTTONUP:
        nkp_button(p, window, HIWORD(w) == XBUTTON1 ? NK_BUTTON_X1 :
            NK_BUTTON_X2, l, message != WM_XBUTTONUP);
        return 1;
    case WM_MOUSEWHEEL:
        nk_input_scroll(&p->gui->ctx,
            nk_vec2(0, (float)(short)HIWORD(w) / WHEEL_DELTA));
        return 0;
    case WM_MOUSEHWHEEL: /* to the right is positive here */
        nk_input_scroll(&p->gui->ctx,
            nk_vec2(-(float)(short)HIWORD(w) / WHEEL_DELTA, 0));
        return 1;
    default:
        break;
    }
    return DefWindowProcW(window, message, w, l);
}

#include "win32/neuklear_system_win32_owned.h"
#include "win32/neuklear_system_win32_dock.h"

static struct nk_system*
nkp_open(const char *title, int width, int height, struct nkp_wish *wish)
{
    /* one that is owned is minimised with its owner */
    const DWORD style = wish->owner ?
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME : WS_OVERLAPPEDWINDOW;
    HINSTANCE self = GetModuleHandleW(0);
    WNDCLASSW look;
    RECT outer, inner;
    struct nkp_native native;
    WCHAR *wide;
    struct nk_system *p;

    if (width < 1 || height < 1) return 0;
    p = (struct nk_system*)calloc(1, sizeof(*p));
    if (!p) return 0;

    if (!GetClassInfoW(self, nkp_class_name, &look)) {
        memset(&look, 0, sizeof(look));
        look.style = CS_DBLCLKS;
        look.lpfnWndProc = nkp_window_proc;
        look.hInstance = self;
        look.hIcon = LoadIcon(0, IDI_APPLICATION);
        look.hCursor = LoadCursor(0, IDC_ARROW);
        look.lpszClassName = nkp_class_name;
        if (!RegisterClassW(&look)) goto failed;
    }
    memset(&native, 0, sizeof(native));
    native.system = p;
    if (wish->prepare && !wish->prepare(wish, &native)) goto failed;
    outer.left = outer.top = 0;
    outer.right = width;
    outer.bottom = height;
    AdjustWindowRect(&outer, style, FALSE);
    wide = nkp_wide(title ? title : "", title ? (int)strlen(title) : 0);
    if (!wide) goto failed;
    p->window = CreateWindowW(nkp_class_name, wide, style, CW_USEDEFAULT,
        CW_USEDEFAULT, outer.right - outer.left, outer.bottom - outer.top,
        wish->owner ? wish->owner->window : 0, 0, self, 0);
    free(wide);
    if (!p->window) goto failed;

    native.window = p->window;
    p->renderer = wish->open(wish, &native);
    if (!p->renderer) goto failed;

    /* a screen that is too small makes the window smaller than wanted */
    GetClientRect(p->window, &inner);
    p->width = p->wanted_width = inner.right > 0 ? inner.right : 1;
    p->height = p->wanted_height = inner.bottom > 0 ? inner.bottom : 1;
    p->pixels = calloc((size_t)p->width * (size_t)p->height, 4);
    if (!p->pixels) goto failed;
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

    SetWindowLongPtrW(p->window, GWLP_USERDATA, (LONG_PTR)p);
    if (wish->owner) {
        nkp_tie(p, wish->owner);
        nkp_join_family(p, wish->owner, wish->blocks);
    }
    ShowWindow(p->window, SW_SHOWNORMAL);
    return p;

failed:
    nk_system_close(p);
    return 0;
}

NK_API void
nk_system_close(struct nk_system *p)
{
    if (!p) return;
    nkp_pump_close(p);
    nkp_leave_family(p);
    while (p->children.first) nkp_close_child(p, &p->children.first);
    if (p->renderer) p->renderer->call->close(p->renderer);
    if (p->window) {
        SetWindowLongPtrW(p->window, GWLP_USERDATA, 0);
        DestroyWindow(p->window); /* an owner gets the keyboard back */
    }
    nk_software_shutdown(p->gui);
    nkp_pad_close(&p->pad);
    free(p->pixels);
    free(p);
}

NK_API struct nk_context*
nk_system_context(struct nk_system *p)
{
    return p ? &p->gui->ctx : 0;
}

NK_API void
nk_system_set_title(struct nk_system *p, const char *title)
{
    WCHAR *wide = nkp_wide(title, (int)strlen(title));
    if (wide) SetWindowTextW(p->window, wide);
    free(wide);
}

NK_API void
nk_system_get_size(const struct nk_system *p, int *width, int *height)
{
    if (width) *width = p->width;
    if (height) *height = p->height;
}

NK_API int
nk_system_begin_frame(struct nk_system *p)
{
    struct nk_context *ctx = &p->gui->ctx;
    POINT corner = {0, 0};
    int go_on;

    /* Input is open since the end of the last frame: with several windows, the
     * loop below also delivers messages of the others, at any time. */
    nkp_start_frame(ctx, &p->frame_start);
    if (!p->input_open) nk_input_begin(ctx); /* the last frame was not ended */
    nkp_check_interruption(p, ctx);
    nkp_pump_messages(p);
    nkp_grabbed_motion(p);
    nkp_pad_read(&p->pad, ctx, nkp_has_focus(p));
    nk_input_end(ctx);
    p->input_open = 0;
    nkp_resize(p);
    if (p->children.dock && !IsIconic(p->window) &&
        ClientToScreen(p->window, &corner))
        nkp_locate_dock(&p->children, corner.x, corner.y, nkp_whole_screen());
    p->renderer->call->begin(p->renderer, p->width, p->height);
    go_on = !p->closing;
    p->closing = 0;
    return go_on;
}

NK_API void
nk_system_end_frame(struct nk_system *p, struct nk_color background)
{
    /* the children first, for the main window ends the frame */
    if ((p->children.dock || p->children.first) && !IsIconic(p->window)) {
        /* without windows of their own the panels go back into the main one */
        if (!nkp_update_children(p, &p->children, &p->gui->ctx, background))
            nkp_give_up_dock(p, &p->children);
        nkp_sort_children(p);
        nk_select_surface(&p->gui->ctx, 0);
    }
    p->renderer->call->draw(p->renderer, p->gui, background);
    p->renderer->call->show(p->renderer);
    nk_input_begin(&p->gui->ctx);
    p->input_open = 1;
    nkp_wait_for_next_frame(&p->next_frame);
}
