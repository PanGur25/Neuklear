/*
 * neuklear_xcb_keyboard.h - keys and typed text with xkbcommon. neuklear_xcb.h
 * includes this file itself, it is not meant to be included by programs.
 */

static void
xc_unload_keymap(struct nk_xcb_context *x)
{
    xkb_state_unref(x->state);
    xkb_keymap_unref(x->keymap);
    x->state = 0;
    x->keymap = 0;
}

/* Takes keymap and current state from the server. */
static void
xc_load_keymap(struct nk_xcb_context *x)
{
    struct xkb_keymap *keymap = xkb_x11_keymap_new_from_device(x->xkb,
        x->connection, x->keyboard, XKB_KEYMAP_COMPILE_NO_FLAGS);
    struct xkb_state *state;
    if (!keymap) return;
    state = xkb_x11_state_new_from_device(keymap, x->connection, x->keyboard);
    if (!state) {
        xkb_keymap_unref(keymap);
        return;
    }
    xc_unload_keymap(x);
    x->keymap = keymap;
    x->state = state;
}

static void
xc_open_keyboard(struct nk_xcb_context *x)
{
    const uint16_t events = XCB_XKB_EVENT_TYPE_NEW_KEYBOARD_NOTIFY |
        XCB_XKB_EVENT_TYPE_MAP_NOTIFY | XCB_XKB_EVENT_TYPE_STATE_NOTIFY;
    const uint16_t map_parts = XCB_XKB_MAP_PART_KEY_TYPES |
        XCB_XKB_MAP_PART_KEY_SYMS | XCB_XKB_MAP_PART_MODIFIER_MAP |
        XCB_XKB_MAP_PART_EXPLICIT_COMPONENTS | XCB_XKB_MAP_PART_KEY_ACTIONS |
        XCB_XKB_MAP_PART_VIRTUAL_MODS | XCB_XKB_MAP_PART_VIRTUAL_MOD_MAP;
    uint8_t first = 0;

    if (!xkb_x11_setup_xkb_extension(x->connection,
        XKB_X11_MIN_MAJOR_XKB_VERSION, XKB_X11_MIN_MINOR_XKB_VERSION,
        XKB_X11_SETUP_XKB_EXTENSION_NO_FLAGS, 0, 0, &first, 0)) return;
    x->xkb = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    if (!x->xkb) return;
    x->keyboard = xkb_x11_get_core_keyboard_device_id(x->connection);
    if (x->keyboard < 0) return;
    x->xkb_event = first;
    /* Select first, load afterwards: no change can slip through between. */
    xcb_xkb_select_events(x->connection, (uint16_t)x->keyboard, events, 0,
        events, map_parts, map_parts, 0);
    /* a key that is held down repeats only its press, not the release */
    free(xcb_xkb_per_client_flags_reply(x->connection,
        xcb_xkb_per_client_flags(x->connection, (uint16_t)x->keyboard,
            XCB_XKB_PER_CLIENT_FLAG_DETECTABLE_AUTO_REPEAT,
            XCB_XKB_PER_CLIENT_FLAG_DETECTABLE_AUTO_REPEAT, 0, 0, 0), 0));
    xc_load_keymap(x);
}

static void
xc_xkb_event(struct nk_xcb_context *x, const xcb_generic_event_t *event)
{
    /* all XKB events share a type, the second byte tells them apart */
    switch (event->pad0) {
    case XCB_XKB_NEW_KEYBOARD_NOTIFY:
    case XCB_XKB_MAP_NOTIFY:
        xc_load_keymap(x);
        break;
    case XCB_XKB_STATE_NOTIFY: {
        const xcb_xkb_state_notify_event_t *s =
            (const xcb_xkb_state_notify_event_t*)(const void*)event;
        if (x->state)
            xkb_state_update_mask(x->state, s->baseMods, s->latchedMods,
                s->lockedMods, (xkb_layout_index_t)(int32_t)s->baseGroup,
                (xkb_layout_index_t)(int32_t)s->latchedGroup, s->lockedGroup);
    } break;
    default: break;
    }
}

static int
xc_ctrl_is_down(struct nk_xcb_context *x)
{
    return xkb_state_mod_name_is_active(x->state, XKB_MOD_NAME_CTRL,
        XKB_STATE_MODS_EFFECTIVE) > 0;
}

/* Symbol of a key without modifiers. */
static xkb_keysym_t
xc_plain_symbol(struct nk_xcb_context *x, xkb_keycode_t code,
    xkb_layout_index_t layout)
{
    const xkb_keysym_t *symbols = 0;
    const int n = xkb_keymap_key_get_syms_by_level(x->keymap, code, layout, 0,
        &symbols);
    return n == 1 ? symbols[0] : (xkb_keysym_t)XKB_KEY_NoSymbol;
}

static char
xc_letter_of(xkb_keysym_t s)
{
    if (s >= XKB_KEY_a && s <= XKB_KEY_z) return (char)('a' + (s - XKB_KEY_a));
    if (s >= XKB_KEY_A && s <= XKB_KEY_Z) return (char)('a' + (s - XKB_KEY_A));
    return 0;
}

/* The Latin letter of a key: from the active layout, otherwise from another
 * configured one, otherwise from the place on a US keyboard. */
static char
xc_latin_letter(struct nk_xcb_context *x, xkb_keycode_t code)
{
    static const struct { unsigned char code; char letter; } us[] = {
        /* evdev key codes of the letters that mean something here */
        {24, 'q'}, {26, 'e'}, {27, 'r'}, {38, 'a'}, {52, 'z'}, {53, 'x'},
        {54, 'c'}, {55, 'v'}, {56, 'b'}
    };
    const xkb_layout_index_t count =
        xkb_keymap_num_layouts_for_key(x->keymap, code);
    xkb_layout_index_t layout = xkb_state_key_get_layout(x->state, code);
    char letter;
    size_t i;
    if (layout != XKB_LAYOUT_INVALID) {
        letter = xc_letter_of(xc_plain_symbol(x, code, layout));
        if (letter) return letter;
    }
    for (layout = 0; layout < count; ++layout) {
        letter = xc_letter_of(xc_plain_symbol(x, code, layout));
        if (letter) return letter;
    }
    for (i = 0; i < sizeof(us) / sizeof(us[0]); ++i)
        if (us[i].code == code) return us[i].letter;
    return 0;
}

/* Which Neuklear keys a key press stands for; up to two. */
static void
xc_translate(struct nk_xcb_context *x, xkb_keycode_t code,
    unsigned char out[2])
{
    const int ctrl = xc_ctrl_is_down(x);
    const xkb_layout_index_t layout = xkb_state_key_get_layout(x->state, code);
    xkb_keysym_t s = XKB_KEY_NoSymbol;
    int a = NK_KEY_NONE, b = NK_KEY_NONE;

    if (layout != XKB_LAYOUT_INVALID) s = xc_plain_symbol(x, code, layout);
    if (s >= XKB_KEY_KP_Space && s <= XKB_KEY_KP_Equal) /* Num Lock decides */
        s = xkb_state_key_get_one_sym(x->state, code);
    switch (s) {
    case XKB_KEY_Shift_L: case XKB_KEY_Shift_R: a = NK_KEY_SHIFT; break;
    case XKB_KEY_Control_L: case XKB_KEY_Control_R: a = NK_KEY_CTRL; break;
    case XKB_KEY_Alt_L: case XKB_KEY_Alt_R: a = NK_KEY_ALT; break;
    case XKB_KEY_Delete: case XKB_KEY_KP_Delete: a = NK_KEY_DEL; break;
    case XKB_KEY_Return: case XKB_KEY_KP_Enter: a = NK_KEY_ENTER; break;
    case XKB_KEY_Tab: case XKB_KEY_ISO_Left_Tab: a = NK_KEY_TAB; break;
    case XKB_KEY_BackSpace: a = NK_KEY_BACKSPACE; break;
    case XKB_KEY_Up: case XKB_KEY_KP_Up: a = NK_KEY_UP; break;
    case XKB_KEY_Down: case XKB_KEY_KP_Down: a = NK_KEY_DOWN; break;
    case XKB_KEY_Left: case XKB_KEY_KP_Left:
        a = ctrl ? NK_KEY_TEXT_WORD_LEFT : NK_KEY_LEFT;
        break;
    case XKB_KEY_Right: case XKB_KEY_KP_Right:
        a = ctrl ? NK_KEY_TEXT_WORD_RIGHT : NK_KEY_RIGHT;
        break;
    case XKB_KEY_Home: case XKB_KEY_KP_Home:
        a = NK_KEY_TEXT_START; b = NK_KEY_SCROLL_START;
        break;
    case XKB_KEY_End: case XKB_KEY_KP_End:
        a = NK_KEY_TEXT_END; b = NK_KEY_SCROLL_END;
        break;
    case XKB_KEY_Page_Up: case XKB_KEY_KP_Page_Up:
        a = NK_KEY_SCROLL_UP;
        break;
    case XKB_KEY_Page_Down: case XKB_KEY_KP_Page_Down:
        a = NK_KEY_SCROLL_DOWN;
        break;
    case XKB_KEY_Escape: a = NK_KEY_TEXT_RESET_MODE; break;
    case XKB_KEY_Insert: case XKB_KEY_KP_Insert:
        a = x->replace_mode ? NK_KEY_TEXT_REPLACE_MODE :
            NK_KEY_TEXT_INSERT_MODE;
        x->replace_mode = !x->replace_mode;
        break;
    default:
        if (s >= XKB_KEY_F1 && s <= XKB_KEY_F12) {
            a = NK_KEY_F1 + (int)(s - XKB_KEY_F1);
        } else if (ctrl) {
            switch (xc_latin_letter(x, code)) {
            case 'a': a = NK_KEY_TEXT_SELECT_ALL; break;
            case 'b': a = NK_KEY_TEXT_LINE_START; break;
            case 'c': a = NK_KEY_COPY; break;
            case 'e': a = NK_KEY_TEXT_LINE_END; break;
            case 'r': a = NK_KEY_TEXT_REDO; break;
            case 'v': a = NK_KEY_PASTE; break;
            case 'x': a = NK_KEY_CUT; break;
            case 'z': a = NK_KEY_TEXT_UNDO; break;
            default: break;
            }
        }
        break;
    }
    out[0] = (unsigned char)a;
    out[1] = (unsigned char)b;
}

/* Hands over waiting text, as much as Neuklear takes in one frame. */
static void
xc_pass_text(struct nk_xcb_context *x, struct nk_context *nk)
{
    size_t at = 0;
    while (at < x->text_len) {
        nk_rune rune = 0;
        const size_t left = x->text_len - at;
        const int n = nk_utf_decode(x->text + at, &rune,
            left > 8 ? 8 : (int)left);
        if (n <= 0) {
            at = x->text_len;
            break;
        }
        if (nk->input.keyboard.text_len + n >= NK_INPUT_MAX) break;
        nk_input_unicode(nk, rune);
        at += (size_t)n;
    }
    x->text_len -= at;
    if (x->text_len) memmove(x->text, x->text + at, x->text_len);
}

static void
xc_type(struct nk_xcb_context *x, struct nk_context *nk, xkb_keycode_t code)
{
    const nk_rune first = xkb_state_key_get_utf32(x->state, code);
    int len;
    /* control characters come as keys, not as text */
    if (first < 0x20 || (first >= 0x7F && first < 0xA0)) {
        /* 0 also stands for a key that gives several characters */
        if (first || xkb_state_key_get_utf8(x->state, code, 0, 0) < 2) return;
    }
    if (xc_ctrl_is_down(x)) return;
    len = xkb_state_key_get_utf8(x->state, code, 0, 0);
    if (len <= 0) return;
    if (x->text_len + (size_t)len + 1 > x->text_room) {
        const size_t room = 2 * (x->text_len + (size_t)len + 1);
        char *bigger = (char*)realloc(x->text, room);
        if (!bigger) return;
        x->text = bigger;
        x->text_room = room;
    }
    xkb_state_key_get_utf8(x->state, code, x->text + x->text_len,
        (size_t)len + 1);
    x->text_len += (size_t)len;
    xc_pass_text(x, nk);
}

static void
xc_key_down(struct nk_xcb_context *x, struct nk_context *nk, unsigned int code)
{
    unsigned char *held = x->held[code & 255];
    int i;
    if (!x->state) return;
    /* already down: automatic repeat of the same action */
    if (!held[0]) xc_translate(x, code, held);
    for (i = 0; i < 2; ++i)
        if (held[i]) nk_input_key(nk, (enum nk_keys)held[i], 1);
    xc_type(x, nk, code);
}

static void
xc_key_up(struct nk_xcb_context *x, struct nk_context *nk, unsigned int code)
{
    int i, other;
    for (i = 0; i < 2; ++i) {
        const unsigned char action = x->held[code & 255][i];
        x->held[code & 255][i] = NK_KEY_NONE;
        if (!action) continue;
        /* another key with the same meaning may still be down */
        for (other = 0; other < 256; ++other)
            if (x->held[other][0] == action || x->held[other][1] == action)
                break;
        if (other == 256) nk_input_key(nk, (enum nk_keys)action, 0);
    }
}
