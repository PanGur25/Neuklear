/*
 * mouse.h - mouse and keyboard in turns, and what Escape does. Part of
 * test_focus.c.
 */

static void
move_mouse(int x, int y, nk_bool down)
{
    nk_input_begin(ctx);
    nk_input_motion(ctx, x, y);
    if (ctx->input.mouse.buttons[NK_BUTTON_LEFT].down != down)
        nk_input_button(ctx, NK_BUTTON_LEFT, x, y, down);
    nk_input_end(ctx);
    frame();
}

static void
test_mouse(void)
{
    printf("mouse\n");
    start(all_kinds);
    move_mouse(500, 100, nk_false);
    CHECK(!nk_wants_mouse(ctx));
    move_mouse(500, 100, nk_true); /* a camera turns ... */
    move_mouse(100, 100, nk_true); /* ... and goes on over the window */
    CHECK(!nk_wants_mouse(ctx));
    move_mouse(100, 100, nk_false);
    move_mouse(100, 100, nk_false);
    CHECK(nk_wants_mouse(ctx));
    move_mouse(100, 100, nk_true); /* and the other way round */
    move_mouse(500, 100, nk_true);
    CHECK(nk_wants_mouse(ctx));
    move_mouse(500, 100, nk_false);
    move_mouse(500, 100, nk_false);
    CHECK(!nk_wants_mouse(ctx));
    nk_free(ctx);
}

/* Tab to an element that is no field, then a number is dragged with the mouse: it
 * was opened for typing instead. */
static struct nk_rect number_place;
static void
button_and_number(void)
{
    if (nk_begin(ctx, "Two", nk_rect(0, 0, 300, 200), 0)) {
        nk_layout_row_dynamic(ctx, 25, 1);
        nk_button_label(ctx, "Button");
        note("button");
        number_place = nk_widget_bounds(ctx);
        nk_property_int(ctx, "Number", 0, &number, 100, 5, 1);
        note("number");
    }
    nk_end(ctx);
}
static void
test_drag_after_tab(void)
{
    int step;
    start(button_and_number);
    number = 10;
    press(NK_KEY_TAB, nk_false);
    EXPECT("button");
    for (step = 0; step < 5; ++step) { /* there, down, two steps to the right, up */
        const int x = (int)number_place.x + 60 + (step < 2 ? 0 : step == 2 ? 10 : 20);
        const int y = (int)(number_place.y + number_place.h / 2);
        nk_input_begin(ctx);
        nk_input_motion(ctx, x, y);
        nk_input_button(ctx, NK_BUTTON_LEFT, x, y, step >= 1 && step <= 3);
        nk_input_end(ctx);
        frame();
    }
    CHECK(number == 30);
    nk_free(ctx);
}

/* Escape: one press does one thing, from the top to the bottom. */
static nk_flags main_flags;
static nk_bool question_open, about_open, tool_open;
static int cancelled_main, cancelled_tool, cancelled_outside;
static struct nk_rect tool_place;

static void
layers(void)
{
    static const char *const items[] = {"One", "Two"};
    list_open = nk_false;
    if (nk_begin(ctx, "Main", nk_rect(0, 0, 300, 400), main_flags)) {
        /* asked before everything else is built: that must not matter */
        if (nk_cancel(ctx)) ++cancelled_main;
        nk_layout_row_dynamic(ctx, 25, 1);
        text_place = nk_widget_bounds(ctx);
        nk_edit_string_zero_terminated(ctx, NK_EDIT_FIELD, text, sizeof(text), 0);
        number_place = nk_widget_bounds(ctx);
        nk_property_int(ctx, "Number", 0, &number, 100, 5, 1);
        chosen = nk_combo(ctx, items, 2, chosen, 25, nk_vec2(200, 200));
        list_open = ctx->current->popup.win != 0;
        if (question_open) {
            if (nk_popup_begin(ctx, NK_POPUP_STATIC, "Question", 0, nk_rect(10, 50, 200, 150))) {
                nk_layout_row_dynamic(ctx, 25, 1);
                nk_edit_string_zero_terminated(ctx, NK_EDIT_FIELD, text, sizeof(text), 0);
                if (nk_cancel(ctx)) {
                    question_open = nk_false;
                    nk_popup_close(ctx);
                }
                nk_popup_end(ctx);
            } else question_open = nk_false;
        } else if (about_open) {
            if (nk_popup_begin(ctx, NK_POPUP_STATIC, "About", NK_WINDOW_CLOSABLE |
                (main_flags & NK_WINDOW_NO_CANCEL), nk_rect(10, 50, 200, 150)))
                nk_popup_end(ctx);
            else about_open = nk_false;
        }
    }
    nk_end(ctx);
    if (tool_open) {
        if (nk_begin(ctx, "Tool", nk_rect(350, 0, 200, 200), NK_WINDOW_CLOSABLE)) {
            nk_layout_row_dynamic(ctx, 25, 1);
            tool_place = nk_widget_bounds(ctx);
            nk_label(ctx, "tool", NK_TEXT_LEFT);
            if (nk_cancel(ctx)) ++cancelled_tool;
        } else tool_open = nk_false;
        nk_end(ctx);
    }
    if (nk_cancel(ctx)) ++cancelled_outside;
}

static void
escape(int count)
{
    while (count-- > 0) press(NK_KEY_TEXT_RESET_MODE, nk_false);
}

static void
test_cancel(void)
{
    printf("cancel\n");
    text[0] = 0;
    main_flags = 0;
    start(layers);
    /* a field that the mouse has chosen */
    click(text_place);
    CHECK(nk_wants_text_input(ctx) && !nk_focus_is_shown(ctx));
    type("ab");
    escape(1);
    CHECK(!nk_wants_text_input(ctx) && !cancelled_main && !strcmp(text, "ab"));
    escape(1);
    CHECK(cancelled_main == 1);

    /* a key that repeats while it is held counts once */
    nk_input_begin(ctx);
    nk_input_key(ctx, NK_KEY_TEXT_RESET_MODE, nk_true);
    nk_input_scan(ctx, NK_SCAN_ESCAPE, nk_true);
    nk_input_end(ctx);
    frame(); frame(); frame();
    nk_input_begin(ctx);
    nk_input_key(ctx, NK_KEY_TEXT_RESET_MODE, nk_false);
    nk_input_scan(ctx, NK_SCAN_ESCAPE, nk_false);
    nk_input_end(ctx);
    frame();
    CHECK(cancelled_main == 2);

    /* a list */
    press(NK_KEY_TAB, nk_true);
    press(NK_KEY_ENTER, nk_false);
    CHECK(list_open);
    escape(1);
    CHECK(!list_open && cancelled_main == 2);
    press_pad(NK_PAD_EAST);
    CHECK(cancelled_main == 3);

    /* a question with a field in it: field, question, window */
    question_open = nk_true;
    frame();
    press(NK_KEY_TAB, nk_false);
    CHECK(nk_wants_text_input(ctx));
    escape(1);
    CHECK(question_open && !nk_wants_text_input(ctx));
    escape(1);
    CHECK(!question_open && cancelled_main == 3);
    escape(1);
    CHECK(cancelled_main == 4);

    /* the button in a title */
    about_open = nk_true;
    frame();
    escape(1);
    CHECK(!about_open && cancelled_main == 4);

    /* only the window with the focus */
    tool_open = nk_true;
    frame(); frame();
    click(tool_place);
    escape(1);
    CHECK(cancelled_tool == 1 && cancelled_main == 4 && tool_open);
    nk_window_set_focus(ctx, "Main");
    escape(1);
    CHECK(cancelled_tool == 1 && cancelled_main == 5 && !cancelled_outside);

    /* the program does not want it for this window */
    tool_open = nk_false;
    main_flags = NK_WINDOW_NO_CANCEL;
    frame();
    escape(1);
    CHECK(cancelled_main == 5 && cancelled_outside == 1);
    about_open = nk_true;
    frame();
    escape(2);
    CHECK(about_open && cancelled_outside == 1);
    click(nk_rect(280, 380, 4, 4));
    about_open = nk_false;
    frame(); frame();
    click(text_place);
    escape(1);
    CHECK(!nk_wants_text_input(ctx) && cancelled_outside == 1);
    main_flags = 0; /* and again */
    frame();
    escape(1);
    CHECK(cancelled_main == 6);

    /* control without a mouse is off */
    nk_focus_enable(ctx, nk_false);
    escape(1);
    CHECK(cancelled_main == 6);
    nk_free(ctx);
}
