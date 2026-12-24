/*
 * neuklear_system_win32_input.h - clipboard, keys and mouse.
 * neuklear_system_win32.h includes this file itself, it is not meant to be
 * included by programs.
 */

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
