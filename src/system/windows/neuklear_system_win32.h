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
#include "neuklear_system_win32_pad.h"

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

/* ---------------------------------------------------------- time and text */

NK_API double
nk_system_time(void)
{
    LARGE_INTEGER now, frequency;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&now);
    return (double)now.QuadPart / (double)frequency.QuadPart;
}

NK_API void
nk_system_sleep(double seconds)
{
    if (!(seconds > 0)) return;
    if (seconds > 86400.0) seconds = 86400.0;
    timeBeginPeriod(1); /* otherwise Sleep() counts in steps of 16 ms */
    Sleep((DWORD)(seconds * 1000.0));
    timeEndPeriod(1);
}

/* UTF-8 to UTF-16 with a zero at the end. Release with free(). */
static WCHAR*
nkp_wide(const char *text, int len)
{
    const int n = len ? MultiByteToWideChar(CP_UTF8, 0, text, len, 0, 0) : 0;
    WCHAR *wide = (WCHAR*)malloc(((size_t)n + 1) * sizeof(WCHAR));
    if (!wide) return 0;
    if (n) MultiByteToWideChar(CP_UTF8, 0, text, len, wide, n);
    wide[n] = 0;
    return wide;
}

/* The other way round. */
static char*
nkp_utf8(const WCHAR *wide)
{
    const int n = WideCharToMultiByte(CP_UTF8, 0, wide, -1, 0, 0, 0, 0);
    char *text = n > 0 ? (char*)malloc((size_t)n) : 0;
    if (text) WideCharToMultiByte(CP_UTF8, 0, wide, -1, text, n, 0, 0);
    return text;
}

static FILE*
nkp_open_file(const char *path, const char *mode)
{
    FILE *f = 0;
    WCHAR *wide_path = nkp_wide(path, (int)strlen(path));
    WCHAR *wide_mode = nkp_wide(mode, (int)strlen(mode));
    if (wide_path && wide_mode) {
#ifdef _MSC_VER
        if (_wfopen_s(&f, wide_path, wide_mode) != 0) f = 0;
#else
        f = _wfopen(wide_path, wide_mode);
#endif
    }
    free(wide_path);
    free(wide_mode);
    return f;
}

static char*
nkp_program_path(void)
{
    DWORD room = MAX_PATH;
    for (;;) { /* a path can be longer than MAX_PATH */
        WCHAR *wide = (WCHAR*)malloc(room * sizeof(WCHAR));
        const DWORD length = wide ? GetModuleFileNameW(0, wide, room) : 0;
        char *path = 0;
        if (length && length < room) path = nkp_utf8(wide);
        free(wide);
        if (!length || length < room || room > 32768) return path;
        room *= 2;
    }
}

static int
nkp_read_folder(const char *folder, struct nkp_names *names)
{
    const size_t length = strlen(folder);
    char *pattern = (char*)malloc(length + 3);
    WCHAR *wide;
    WIN32_FIND_DATAW found;
    HANDLE search;
    if (!pattern) return 0;
    memcpy(pattern, folder, length);
    memcpy(pattern + length, "/*", 3);
    wide = nkp_wide(pattern, (int)length + 2);
    free(pattern);
    if (!wide) return 0;
    search = FindFirstFileW(wide, &found);
    free(wide);
    if (search == INVALID_HANDLE_VALUE) return 0;
    do {
        char *name;
        if (!wcscmp(found.cFileName, L".") || !wcscmp(found.cFileName, L".."))
            continue;
        name = nkp_utf8(found.cFileName);
        if (name) nkp_add_name(names, name,
            (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0);
        free(name);
    } while (FindNextFileW(search, &found));
    FindClose(search);
    return 1;
}

NK_API char*
nk_system_list_drives(void)
{
    struct nkp_names drives;
    const DWORD present = GetLogicalDrives();
    /* no message of the system about an empty DVD drive */
    const UINT mode = SetErrorMode(SEM_FAILCRITICALERRORS);
    int i;
    memset(&drives, 0, sizeof(drives));
    for (i = 0; i < 26; ++i) {
        WCHAR root[4] = L"A:\\", label[MAX_PATH + 1] = L"";
        char path[4] = "A:/", *name, *shown;
        UINT type;
        if (!(present & (1u << i))) continue;
        root[0] = (WCHAR)(root[0] + i);
        path[0] = (char)(path[0] + i);
        type = GetDriveTypeW(root);
        /* a computer in the network might not answer for a long time */
        if (type == DRIVE_REMOTE || !GetVolumeInformationW(root, label,
            MAX_PATH + 1, 0, 0, 0, 0, 0) || !label[0])
            wcscpy(label, type == DRIVE_REMOTE ? L"Network" :
                type == DRIVE_CDROM ? L"DVD" :
                type == DRIVE_REMOVABLE ? L"Removable disk" : L"Local disk");
        name = nkp_utf8(label);
        shown = name ? (char*)malloc(strlen(name) + 6) : 0;
        if (shown) {
            sprintf(shown, "%s (%c:)", name, path[0]);
            nkp_append_name(&drives, path);
            nkp_append_name(&drives, shown);
        }
        free(shown);
        free(name);
    }
    SetErrorMode(mode);
    return nkp_take_names(&drives);
}

NK_API int
nk_system_file_info(const char *path, struct nk_system_file *info)
{
    WIN32_FILE_ATTRIBUTE_DATA found;
    SYSTEMTIME world, local;
    WCHAR *wide = path ? nkp_wide(path, (int)strlen(path)) : 0;
    int ok;
    memset(&found, 0, sizeof(found));
    ok = wide && GetFileAttributesExW(wide, GetFileExInfoStandard, &found);
    if (wide && !ok && !wcspbrk(wide, L"*?")) {
        /* a file in use, like the one for swapping: its folder knows it */
        WIN32_FIND_DATAW listed;
        const HANDLE search = FindFirstFileW(wide, &listed);
        ok = search != INVALID_HANDLE_VALUE;
        if (ok) {
            FindClose(search);
            found.dwFileAttributes = listed.dwFileAttributes;
            found.ftLastWriteTime = listed.ftLastWriteTime;
            found.nFileSizeHigh = listed.nFileSizeHigh;
            found.nFileSizeLow = listed.nFileSizeLow;
        }
    }
    free(wide);
    memset(info, 0, sizeof(*info));
    if (!ok) return 0;
    info->is_folder =
        (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    info->is_hidden = (found.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN) != 0;
    if (!info->is_folder)
        info->size = found.nFileSizeHigh * 4294967296.0 + found.nFileSizeLow;
    if (FileTimeToSystemTime(&found.ftLastWriteTime, &world) &&
        SystemTimeToTzSpecificLocalTime(0, &world, &local)) {
        info->year = local.wYear;
        info->month = local.wMonth;
        info->day = local.wDay;
        info->hour = local.wHour;
        info->minute = local.wMinute;
    }
    return 1;
}

NK_API int
nk_system_make_folder(const char *path)
{
    WCHAR *wide = path ? nkp_wide(path, (int)strlen(path)) : 0;
    const int ok = wide && CreateDirectoryW(wide, 0);
    free(wide);
    return ok;
}

/* -------------------------------------------------------------- clipboard */

static void
nkp_copy(nk_handle user, const char *text, int len)
{
    struct nk_system *p = (struct nk_system*)user.ptr;
    WCHAR *wide = nkp_wide(text, len);
    size_t size;
    HGLOBAL memory;
    if (!wide) return;
    size = (wcslen(wide) + 1) * sizeof(WCHAR);
    memory = GlobalAlloc(GMEM_MOVEABLE, size);
    if (memory) {
        void *to = GlobalLock(memory);
        if (to) {
            memcpy(to, wide, size);
            GlobalUnlock(memory);
        }
        if (to && OpenClipboard(p->window)) {
            EmptyClipboard();
            /* on success the memory belongs to the clipboard */
            if (SetClipboardData(CF_UNICODETEXT, memory)) memory = 0;
            CloseClipboard();
        }
        if (memory) GlobalFree(memory);
    }
    free(wide);
}

static void
nkp_paste(nk_handle user, struct nk_text_edit *edit)
{
    struct nk_system *p = (struct nk_system*)user.ptr;
    HANDLE memory;
    if (!OpenClipboard(p->window)) return;
    memory = GetClipboardData(CF_UNICODETEXT);
    if (memory) {
        const WCHAR *wide = (const WCHAR*)GlobalLock(memory);
        if (wide) {
            const size_t room = GlobalSize(memory) / sizeof(WCHAR);
            size_t n = 0;
            int len;
            char *text;
            while (n < room && n < 0x7FFFFFF && wide[n]) ++n;
            len = n ? WideCharToMultiByte(CP_UTF8, 0, wide, (int)n, 0, 0, 0, 0)
                : 0;
            text = len ? (char*)malloc((size_t)len) : 0;
            if (text) {
                WideCharToMultiByte(CP_UTF8, 0, wide, (int)n, text, len, 0, 0);
                nk_textedit_paste(edit, text, len);
                free(text);
            }
            GlobalUnlock(memory);
        }
    }
    CloseClipboard();
}

/* ------------------------------------------------------------------ keys */

/* Which Neuklear keys a virtual key stands for; up to two. */
static void
nkp_translate(struct nk_system *p, unsigned int key, unsigned char out[2])
{
    static const struct { unsigned char key, a, b; } plain[] = {
        {VK_SHIFT, NK_KEY_SHIFT, 0}, {VK_CONTROL, NK_KEY_CTRL, 0},
        {VK_MENU, NK_KEY_ALT, 0}, {VK_DELETE, NK_KEY_DEL, 0},
        {VK_RETURN, NK_KEY_ENTER, 0}, {VK_TAB, NK_KEY_TAB, 0},
        {VK_BACK, NK_KEY_BACKSPACE, 0},
        {VK_UP, NK_KEY_UP, 0}, {VK_DOWN, NK_KEY_DOWN, 0},
        {VK_HOME, NK_KEY_TEXT_START, NK_KEY_SCROLL_START},
        {VK_END, NK_KEY_TEXT_END, NK_KEY_SCROLL_END},
        {VK_PRIOR, NK_KEY_SCROLL_UP, 0}, {VK_NEXT, NK_KEY_SCROLL_DOWN, 0},
        {VK_ESCAPE, NK_KEY_TEXT_RESET_MODE, 0}
    };
    /* AltGr arrives as Ctrl+Alt, but it types characters */
    const int ctrl = GetKeyState(VK_CONTROL) < 0 && GetKeyState(VK_MENU) >= 0;
    size_t i;

    out[0] = out[1] = NK_KEY_NONE;
    for (i = 0; i < sizeof(plain) / sizeof(plain[0]); ++i) {
        if (plain[i].key != key) continue;
        out[0] = plain[i].a;
        out[1] = plain[i].b;
        return;
    }
    if (key >= VK_F1 && key <= VK_F12) {
        out[0] = (unsigned char)(NK_KEY_F1 + (key - VK_F1));
    } else if (key == VK_LEFT) {
        out[0] = (unsigned char)(ctrl ? NK_KEY_TEXT_WORD_LEFT : NK_KEY_LEFT);
    } else if (key == VK_RIGHT) {
        out[0] = (unsigned char)(ctrl ? NK_KEY_TEXT_WORD_RIGHT :
            NK_KEY_RIGHT);
    } else if (key == VK_INSERT) {
        out[0] = (unsigned char)(p->replace_mode ? NK_KEY_TEXT_REPLACE_MODE :
            NK_KEY_TEXT_INSERT_MODE);
        p->replace_mode = !p->replace_mode;
    } else if (ctrl) {
        switch (key) { /* these codes are the same in every layout */
        case 'C': out[0] = NK_KEY_COPY; break;
        case 'V': out[0] = NK_KEY_PASTE; break;
        case 'X': out[0] = NK_KEY_CUT; break;
        case 'Z': out[0] = NK_KEY_TEXT_UNDO; break;
        case 'R': out[0] = NK_KEY_TEXT_REDO; break;
        case 'A': out[0] = NK_KEY_TEXT_SELECT_ALL; break;
        case 'B': out[0] = NK_KEY_TEXT_LINE_START; break;
        case 'E': out[0] = NK_KEY_TEXT_LINE_END; break;
        default: break;
        }
    }
}

static void
nkp_key_down(struct nk_system *p, unsigned int key)
{
    unsigned char *held;
    int i;
    if (key > 255) return;
    held = p->held[key];
    /* already down: automatic repeat of the same action */
    if (!held[0]) nkp_translate(p, key, held);
    for (i = 0; i < 2; ++i)
        if (held[i]) nk_input_key(&p->gui->ctx, (enum nk_keys)held[i], 1);
}

static void
nkp_key_up(struct nk_system *p, unsigned int key)
{
    int i;
    if (key > 255) return;
    for (i = 0; i < 2; ++i) {
        const unsigned char action = p->held[key][i];
        p->held[key][i] = NK_KEY_NONE;
        if (action) nk_input_key(&p->gui->ctx, (enum nk_keys)action, 0);
    }
}

#include "neuklear_system_win32_scans.h"
#include "neuklear_system_win32_key_name.h"

static void
nkp_type(struct nk_system *p, WCHAR unit)
{
    nk_rune rune = unit;
    if (unit >= 0xD800 && unit <= 0xDBFF) { /* the other half follows */
        p->high_surrogate = unit;
        return;
    }
    if (unit >= 0xDC00 && unit <= 0xDFFF) {
        if (!p->high_surrogate) return;
        rune = 0x10000u + (((nk_rune)p->high_surrogate - 0xD800u) << 10) +
            (unit - 0xDC00u);
    }
    p->high_surrogate = 0;
    /* control characters come as keys, not as text */
    if (rune >= 0x20 && !(rune >= 0x7F && rune < 0xA0))
        nk_input_unicode(&p->gui->ctx, rune);
}

/* ----------------------------------------------------------------- mouse */

/* The interface has one system of coordinates, that of the main window. */
static POINT
nkp_mouse_at(const struct nk_system *p, HWND window, LPARAM where)
{
    POINT at;
    at.x = (short)LOWORD(where);
    at.y = (short)HIWORD(where);
    if (window != p->window) MapWindowPoints(window, p->window, &at, 1);
    return at;
}

static void
nkp_button(struct nk_system *p, HWND window, enum nk_buttons id, LPARAM where,
    int down)
{
    const struct nk_mouse *m = &p->gui->ctx.input.mouse;
    const POINT at = nkp_mouse_at(p, window, where);
    const int x = m->grabbed ? (int)m->pos.x : (int)at.x;
    const int y = m->grabbed ? (int)m->pos.y : (int)at.y;
    const int bit = 1 << id;
    nk_input_button(&p->gui->ctx, id, x, y, down);
    if (id == NK_BUTTON_DOUBLE) return;
    /* while a button is down, the mouse is ours outside of the window too */
    if (down) {
        if (!p->buttons_down) SetCapture(p->window);
        p->buttons_down |= bit;
    } else if (p->buttons_down & bit) {
        p->buttons_down &= ~bit;
        if (!p->buttons_down) ReleaseCapture();
    }
}

/* Neuklear draws its own pointer, but only while the mouse is over one of our
 * windows; 0 stands for none. */
static void
nkp_show_pointer(struct nk_system *p, HWND inside)
{
    if (p->mouse_window == inside) return;
    p->mouse_window = inside;
    if (inside) {
        TRACKMOUSEEVENT track;
        memset(&track, 0, sizeof(track));
        track.cbSize = sizeof(track);
        track.dwFlags = TME_LEAVE;
        track.hwndTrack = inside;
        TrackMouseEvent(&track);
        nk_style_show_cursor(&p->gui->ctx);
    } else {
        nk_style_hide_cursor(&p->gui->ctx);
    }
}

/* While a value is dragged the pointer is grabbed: only the movement counts,
 * and the pointer returns to where it was. */
static void
nkp_grabbed_motion(struct nk_system *p)
{
    struct nk_mouse *m = &p->gui->ctx.input.mouse;
    POINT at, home;
    if (!m->grabbed || !GetCursorPos(&at)) return;
    ScreenToClient(p->window, &at);
    nk_input_motion(&p->gui->ctx, at.x, at.y);
    m->pos = m->prev;
    home.x = (LONG)m->prev.x;
    home.y = (LONG)m->prev.y;
    if (at.x == home.x && at.y == home.y) return;
    ClientToScreen(p->window, &home);
    SetCursorPos(home.x, home.y);
}

/* Somebody else receives the releases from now on. */
static void
nkp_release_everything(struct nk_system *p)
{
    const struct nk_vec2 at = p->gui->ctx.input.mouse.pos;
    unsigned int key;
    int id;
    for (key = 0; key < 256; ++key) nkp_key_up(p, key);
    for (key = 0; key < NK_SCAN_MAX; ++key)
        nk_input_scan(&p->gui->ctx, (enum nk_scans)key, 0);
    for (id = 0; id < NK_BUTTON_MAX; ++id)
        nk_input_button(&p->gui->ctx, (enum nk_buttons)id, (int)at.x,
            (int)at.y, 0);
    if (p->buttons_down) {
        p->buttons_down = 0;
        ReleaseCapture();
    }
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

#include "neuklear_system_win32_pump.h"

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

#include "neuklear_system_win32_owned.h"

/* -------------------------------------------------------------- children */

static int
nkp_pane_open(struct nk_system *p, struct nkp_child *child, const char *title)
{
    (void)title; /* tool windows are not in any list */
    /* the owner is the main window: this one stays above it */
    child->pane.window = CreateWindowExW(WS_EX_TOOLWINDOW |
        (child->popup ? WS_EX_NOACTIVATE : 0), nkp_class_name, L"", WS_POPUP,
        0, 0, 1, 1, p->window, 0, GetModuleHandleW(0), 0);
    if (!child->pane.window) return 0;
    SetWindowLongPtrW(child->pane.window, GWLP_USERDATA, (LONG_PTR)p);
    return 1;
}

static void
nkp_pane_close(struct nk_system *p, struct nkp_child *child)
{
    HWND window = child->pane.window;
    if (window) {
        const int focused = GetFocus() == window;
        SetWindowLongPtrW(window, GWLP_USERDATA, 0);
        DestroyWindow(window);
        if (focused) SetFocus(p->window);
        if (p->mouse_window == window) p->mouse_window = 0;
    }
    free(child->pane.pixels);
}

static int
nkp_pane_resize(struct nk_system *p, struct nkp_child *child, int width,
    int height)
{
    void *pixels = calloc((size_t)width * (size_t)height, 4);
    (void)p;
    if (!pixels) return 0;
    free(child->pane.pixels);
    child->pane.pixels = pixels;
    return 1;
}

static void
nkp_pane_draw(struct nk_system *p, struct nkp_child *child, int left, int top,
    struct nk_color background)
{
    p->renderer->call->draw_surface(p->renderer, p->gui, child->surface,
        child->pane.pixels, child->width, child->height,
        (unsigned)child->width * 4u, left, top, background);
}

static void
nkp_pane_show(struct nk_system *p, struct nkp_child *child, int moved,
    int raise)
{
    HDC dc;
    (void)p; (void)raise; /* see nkp_sort_children() */
    if (moved || !IsWindowVisible(child->pane.window))
        SetWindowPos(child->pane.window, 0, child->x, child->y, child->width,
            child->height, SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOCOPYBITS |
            SWP_SHOWWINDOW);
    dc = GetDC(child->pane.window);
    if (!dc) return;
    nkp_show_pixels(dc, child->pane.pixels, child->width, child->height);
    ReleaseDC(child->pane.window, dc);
}

/* The system raises a window that is clicked, but the dock knows better. */
static void
nkp_sort_children(const struct nk_system *p)
{
    const struct nkp_child *child = p->children.first;
    for (; child && child->next; child = child->next) {
        HWND above = child->pane.window, window = child->next->pane.window;
        if (GetWindow(window, GW_HWNDPREV) != above)
            SetWindowPos(window, above, 0, 0, 0, 0,
                SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE);
    }
}

static struct nk_rect
nkp_whole_screen(void)
{
    return nk_rect((float)GetSystemMetrics(SM_XVIRTUALSCREEN),
        (float)GetSystemMetrics(SM_YVIRTUALSCREEN),
        (float)GetSystemMetrics(SM_CXVIRTUALSCREEN),
        (float)GetSystemMetrics(SM_CYVIRTUALSCREEN));
}

NK_API int
nk_system_use_dock(struct nk_system *p, struct nk_dock *dock)
{
    POINT corner = {0, 0};
    if (!p) return 0;
    /* a minimised window is nowhere: the place before is taken */
    if (IsIconic(p->window) || !ClientToScreen(p->window, &corner)) {
        corner.x = p->children.x;
        corner.y = p->children.y;
    }
    return nkp_use_dock(&p->children, dock, corner.x, corner.y,
        nkp_whole_screen(), 1);
}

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
