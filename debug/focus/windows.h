/*
 * windows.h - windows, hotkeys and the title bar. Part of test_focus.c.
 */

/* ------------------------------------------------- windows and hotkeys */

static int saved_in[3];
static char field[16];

static void
two_windows(void)
{
    int i;
    for (i = 0; i < 2; ++i) {
        const char *name = i ? "Second" : "First";
        if (nk_begin(ctx, name, nk_rect((float)i * 200, 0, 190, 200), NK_WINDOW_TITLE)) {
            nk_layout_row_dynamic(ctx, 25, 1);
            if (i) nk_edit_string_zero_terminated(ctx, NK_EDIT_FIELD, field, 16, 0);
            if (i) note("field");
            nk_button_label(ctx, "Button");
            note(name);
            if (nk_hotkey(ctx, NK_MOD_CTRL, NK_SCAN_S)) ++saved_in[i];
            if (i && nk_hotkey(ctx, NK_MOD_NONE, NK_SCAN_Q)) saved_in[i] += 10;
        }
        nk_end(ctx);
    }
    if (nk_hotkey(ctx, NK_MOD_CTRL, NK_SCAN_S)) ++saved_in[2];
    if (nk_hotkey(ctx, NK_MOD_CTRL, NK_SCAN_O)) saved_in[2] += 100;
}

static void
press_scan(enum nk_scans key, nk_bool ctrl)
{
    int step;
    for (step = 0; step < 2; ++step) {
        nk_input_begin(ctx);
        if (ctrl) nk_input_key(ctx, NK_KEY_CTRL, step == 0);
        nk_input_scan(ctx, key, step == 0);
        nk_input_end(ctx);
        frame();
    }
}

static void
test_hotkeys(void)
{
    struct nk_rect place;
    printf("hotkeys\n");
    start(two_windows);
    nk_window_set_focus(ctx, "First");
    frame();
    frame();
    press_scan(NK_SCAN_S, nk_true);
    CHECK(saved_in[0] == 1 && saved_in[1] == 0 && saved_in[2] == 0);
    press_scan(NK_SCAN_S, nk_false); /* without Ctrl */
    CHECK(saved_in[0] == 1);
    press_scan(NK_SCAN_O, nk_true); /* nobody else has it */
    CHECK(saved_in[2] == 100);

    /* Ctrl+Tab leads into the other window */
    nk_input_begin(ctx);
    nk_input_key(ctx, NK_KEY_CTRL, nk_true);
    nk_input_key(ctx, NK_KEY_TAB, nk_true);
    nk_input_end(ctx);
    frame();
    nk_input_begin(ctx);
    nk_input_key(ctx, NK_KEY_CTRL, nk_false);
    nk_input_key(ctx, NK_KEY_TAB, nk_false);
    nk_input_end(ctx);
    frame();
    CHECK(!strcmp(ctx->active->name_string, "Second"));
    EXPECT("field");
    CHECK(!nk_wants_text_input(ctx));
    press_scan(NK_SCAN_S, nk_true);
    CHECK(saved_in[0] == 1 && saved_in[1] == 1 && saved_in[2] == 100);
    press_scan(NK_SCAN_Q, nk_false);
    CHECK(saved_in[1] == 11);

    /* on a French keyboard Q is where A is on a US one */
    nk_input_scan_letter(ctx, NK_SCAN_A, NK_SCAN_Q);
    press_scan(NK_SCAN_A, nk_false);
    CHECK(saved_in[1] == 21);

    /* a letter that is being typed is no hotkey */
    place = nk_rect(210, 30, 100, 25);
    click(place);
    CHECK(nk_wants_text_input(ctx));
    press_scan(NK_SCAN_A, nk_false);
    CHECK(saved_in[1] == 21);
    press_scan(NK_SCAN_S, nk_true);
    CHECK(saved_in[1] == 22);
    nk_free(ctx);
}

/* ----------------------------------------------------------------- title */

static nk_flags titled_flags;
static nk_bool popup_open;

static nk_bool
is_there(const char *name)
{
    const struct nk_window *win;
    for (win = ctx->begin; win; win = win->next)
        if (!strcmp(win->name_string, name)) return nk_true;
    return nk_false;
}

static void
titled_windows(void)
{
    const nk_flags both = NK_WINDOW_TITLE|NK_WINDOW_CLOSABLE|NK_WINDOW_MINIMIZABLE;
    int i;
    if (nk_begin(ctx, "Titled", nk_rect(0, 0, 300, 200), both|titled_flags)) {
        nk_layout_row_dynamic(ctx, 25, 1);
        for (i = 0; i < 12; ++i) {
            char name[16];
            sprintf(name, "row %d", i);
            if (nk_button_label(ctx, name)) popup_open = nk_true;
            note(name);
        }
        if (popup_open) {
            if (nk_popup_begin(ctx, NK_POPUP_STATIC, "Popup", NK_WINDOW_TITLE|
                NK_WINDOW_CLOSABLE, nk_rect(20, 20, 200, 100))) {
                nk_layout_row_dynamic(ctx, 25, 1);
                nk_button_label(ctx, "Inside");
                note("inside");
                nk_popup_end(ctx);
            } else popup_open = nk_false;
        }
    }
    nk_end(ctx);
    if (nk_begin(ctx, "Other", nk_rect(400, 0, 100, 100), 0)) {
        nk_layout_row_dynamic(ctx, 25, 1);
        nk_button_label(ctx, "Other");
        note("other window");
    }
    nk_end(ctx);
}

static void
test_title(void)
{
    const struct nk_window *other;
    int i;
    printf("title\n");
    titled_flags = 0;
    start(titled_windows);
    nk_window_set_focus(ctx, "Titled");
    frame();
    press(NK_KEY_TAB, nk_false);
    EXPECT("row 0"); /* not a button of the title */
    press(NK_KEY_UP, nk_false);
    EXPECT("");
    press(NK_KEY_ENTER, nk_false);
    CHECK(nk_window_is_collapsed(ctx, "Titled"));
    for (i = 0; i < 5; ++i) frame();
    press(NK_KEY_ENTER, nk_false); /* the button is still there */
    CHECK(!nk_window_is_collapsed(ctx, "Titled"));
    press(NK_KEY_DOWN, nk_false);
    EXPECT("row 0");

    /* what lies above is scrolled into view before the title has its turn */
    for (i = 0; i < 11; ++i) press(NK_KEY_DOWN, nk_false);
    EXPECT("row 11");
    for (i = 0; i < 11; ++i) press(NK_KEY_UP, nk_false);
    EXPECT("row 0");

    /* the popup is closed with its own button */
    press(NK_KEY_ENTER, nk_false);
    CHECK(popup_open);
    EXPECT("inside");
    press(NK_KEY_TAB, nk_false);
    EXPECT("");
    press(NK_KEY_ENTER, nk_false);
    CHECK(!popup_open && is_there("Titled"));
    EXPECT("row 0");

    press(NK_KEY_TAB, nk_true); /* backwards: closing comes last */
    press(NK_KEY_ENTER, nk_false);
    CHECK(nk_window_is_hidden(ctx, "Titled"));
    CHECK(is_there("Other"));
    press(NK_KEY_TAB, nk_false);
    EXPECT("other window");
    nk_free(ctx);

    /* in the background it is active without being the last one */
    titled_flags = NK_WINDOW_BACKGROUND;
    start(titled_windows);
    press_pad(NK_PAD_RIGHT_SHOULDER); /* the next window */
    CHECK(ctx->active == nk_window_find(ctx, "Titled"));
    other = nk_window_find(ctx, "Other");
    CHECK(ctx->end == other);
    press(NK_KEY_TAB, nk_true);
    press(NK_KEY_ENTER, nk_false);
    CHECK(is_there("Titled") && nk_window_is_hidden(ctx, "Titled"));
    CHECK(nk_window_find(ctx, "Other") == other); /* not a new one */
    press(NK_KEY_TAB, nk_false);
    EXPECT("other window");
    nk_free(ctx);
}
