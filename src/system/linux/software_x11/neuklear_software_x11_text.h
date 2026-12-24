/*
 * neuklear_software_x11_text.h - typed text and the input method.
 * neuklear_software_x11.h includes this file itself, it is not meant to be
 * included by programs.
 */

/* Unicode for the key symbols that matter when there is no input method.
 * Values: keysymdef.h; order of the Cyrillic block: KOI8, RFC 1489. */
static nk_rune
xl_symbol_to_rune(KeySym s)
{
    static const unsigned char koi8[32] = {
        0x4E, 0x30, 0x31, 0x46, 0x34, 0x35, 0x44, 0x33,
        0x45, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E,
        0x3F, 0x4F, 0x40, 0x41, 0x42, 0x43, 0x36, 0x32,
        0x4C, 0x4B, 0x37, 0x48, 0x4D, 0x49, 0x47, 0x4A};
    if ((s >= 0x20 && s <= 0x7E) || (s >= 0xA0 && s <= 0xFF))
        return (nk_rune)s;
    if (s >= 0x01000100 && s <= 0x0110FFFF)
        return (nk_rune)(s - 0x01000000);
    if (s >= 0x06C0 && s <= 0x06DF) return 0x0400u + koi8[s - 0x06C0];
    if (s >= 0x06E0 && s <= 0x06FF) return 0x03E0u + koi8[s - 0x06E0];
    if (s >= XK_KP_0 && s <= XK_KP_9) return (nk_rune)('0' + (s - XK_KP_0));
    switch (s) {
    case XK_Cyrillic_io: return 0x0451;
    case XK_Cyrillic_IO: return 0x0401;
    case XK_Ukrainian_ie: return 0x0454;
    case XK_Ukrainian_IE: return 0x0404;
    case XK_Ukrainian_i: return 0x0456;
    case XK_Ukrainian_I: return 0x0406;
    case XK_Ukrainian_yi: return 0x0457;
    case XK_Ukrainian_YI: return 0x0407;
    case XK_Ukrainian_ghe_with_upturn: return 0x0491;
    case XK_Ukrainian_GHE_WITH_UPTURN: return 0x0490;
    case XK_KP_Decimal: return '.';
    case XK_KP_Separator: return ',';
    case XK_KP_Add: return '+';
    case XK_KP_Subtract: return '-';
    case XK_KP_Multiply: return '*';
    case XK_KP_Divide: return '/';
    default: return 0;
    }
}

static void
xl_queue_text(struct nk_software_x11 *x, const char *text, size_t len)
{
    if (x->text_len + len > x->text_room) {
        const size_t room = (x->text_len + len) * 2;
        char *bigger = (char*)realloc(x->text, room);
        if (!bigger) return;
        x->text = bigger;
        x->text_room = room;
    }
    memcpy(x->text + x->text_len, text, len);
    x->text_len += len;
}

NK_API void
nk_software_x11_begin_input(struct nk_software_x11 *x,
    struct nk_software_context *r)
{
    size_t at = 0;
    while (at < x->text_len) {
        nk_rune rune = 0;
        const size_t left = x->text_len - at;
        const int n = nk_utf_decode(x->text + at, &rune,
            left > 8 ? 8 : (int)left);
        if (n <= 0) { /* cut off in the middle: useless */
            at = x->text_len;
            break;
        }
        /* control characters come as keys, not as text */
        if (rune >= 0x20 && !(rune >= 0x7F && rune < 0xA0) &&
            rune != NK_UTF_INVALID) {
            if (r->ctx.input.keyboard.text_len + n >= NK_INPUT_MAX) break;
            nk_input_unicode(&r->ctx, rune);
        }
        at += (size_t)n;
    }
    x->text_len -= at;
    if (x->text_len) memmove(x->text, x->text + at, x->text_len);
}

static void
xl_type(struct nk_software_x11 *x, XKeyEvent *key,
    struct nk_software_context *r)
{
    char small[64], *text = small;
    KeySym symbol = NoSymbol;
    int len;
    /* key code 0 is text from an input method, not a real key */
    if ((key->state & ControlMask) && key->keycode) return;
    if (x->context) {
        Status status = 0;
        len = Xutf8LookupString(x->context, key, small, sizeof(small),
            &symbol, &status);
        if (status == XBufferOverflow) {
            const int room = len;
            text = (char*)malloc((size_t)room);
            if (!text) return;
            len = Xutf8LookupString(x->context, key, text, room, &symbol,
                &status);
        }
        if (status != XLookupChars && status != XLookupBoth) len = 0;
    } else {
        nk_rune rune;
        XLookupString(key, small, sizeof(small), &symbol, 0);
        rune = xl_symbol_to_rune(symbol);
        len = rune ? nk_utf_encode(rune, small, NK_UTF_SIZE) : 0;
    }
    if (len > 0) {
        xl_queue_text(x, text, (size_t)len);
        nk_software_x11_begin_input(x, r);
    }
    if (text != small) free(text);
}

/* Text is typed into this window from now on. */
static void
xl_use_focus(struct nk_software_x11 *x, Window window)
{
    if (x->context && x->focus != window)
        XSetICValues(x->context, XNFocusWindow, window, (char*)0);
    x->focus = window;
}

/* The input method server went away and took both objects with it. */
static void
xl_method_lost(XIM method, XPointer user, XPointer unused)
{
    struct nk_software_x11 *x = (struct nk_software_x11*)(void*)user;
    NK_UNUSED(method);
    NK_UNUSED(unused);
    x->method = 0;
    x->context = 0;
}

static void
xl_open_method(struct nk_software_x11 *x)
{
    XIMCallback lost;
    XWindowAttributes now;
    long wanted = 0;
    if (!XSupportsLocale()) return;
    XSetLocaleModifiers("");
    x->method = XOpenIM(x->display, 0, 0, 0);
    if (!x->method) { /* the configured one is not running: use the built-in */
        XSetLocaleModifiers("@im=none");
        x->method = XOpenIM(x->display, 0, 0, 0);
    }
    if (!x->method) return;
    x->context = XCreateIC(x->method,
        XNInputStyle, (XIMStyle)(XIMPreeditNothing | XIMStatusNothing),
        XNClientWindow, x->window, XNFocusWindow, x->window, (char*)0);
    if (!x->context) {
        XCloseIM(x->method);
        x->method = 0;
        return;
    }
    lost.client_data = (XPointer)(void*)x;
    lost.callback = xl_method_lost;
    XSetIMValues(x->method, XNDestroyCallback, &lost, (char*)0);
    /* events the input method wants to see on top of ours */
    XGetICValues(x->context, XNFilterEvents, &wanted, (char*)0);
    if (wanted && XGetWindowAttributes(x->display, x->window, &now))
        XSelectInput(x->display, x->window, now.your_event_mask | wanted);
}
