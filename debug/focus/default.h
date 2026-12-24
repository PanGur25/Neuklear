/*
 * default.h - the button that Enter presses without a frame. Part of test_focus.c.
 */

static int saved, others;
static nk_bool question_list, question_popup, save_disabled;
static nk_flags name_flags;
static char name_text[32];
static struct nk_rect check_place, name_place, list_place;

static void
question(void)
{
    static nk_bool on;
    static int number_value;
    if (nk_begin(ctx, "Question", nk_rect(0, 0, 300, 300), 0)) {
        nk_focus_default(ctx, nk_id(ctx, "Save"));
        nk_layout_row_dynamic(ctx, 25, 1);
        name_place = nk_widget_bounds(ctx);
        nk_edit_string_zero_terminated(ctx, NK_EDIT_FIELD | name_flags, name_text, 32, 0);
        check_place = nk_widget_bounds(ctx);
        nk_checkbox_label(ctx, "Check", &on);
        nk_property_int(ctx, "Number", 0, &number_value, 100, 1, 1);
        note("number");
        list_place = nk_widget_bounds(ctx);
        question_list = nk_false;
        if (nk_combo_begin_label(ctx, "List", nk_vec2(200, 100))) {
            question_list = nk_true;
            nk_layout_row_dynamic(ctx, 25, 1);
            nk_combo_item_label(ctx, "Entry", NK_TEXT_LEFT);
            nk_combo_end(ctx);
        }
        if (nk_button_label(ctx, "Cancel")) others += 1;
        note("cancel");
        if (save_disabled) nk_widget_disable_begin(ctx);
        if (nk_button_label(ctx, "Save")) ++saved;
        note("save");
        if (save_disabled) nk_widget_disable_end(ctx);
        if (question_popup && nk_popup_begin(ctx, NK_POPUP_STATIC, "Sure?", 0,
            nk_rect(10, 10, 200, 100))) {
            nk_focus_default(ctx, nk_id(ctx, "Yes"));
            nk_layout_row_dynamic(ctx, 25, 1);
            if (nk_button_label(ctx, "Yes")) {
                others += 100;
                question_popup = nk_false;
                nk_popup_close(ctx);
            }
            nk_popup_end(ctx);
        }
    }
    nk_end(ctx);
    if (nk_begin(ctx, "Beside", nk_rect(400, 0, 100, 100), 0)) {
        nk_focus_default(ctx, nk_id(ctx, "Save"));
        nk_layout_row_dynamic(ctx, 25, 1);
        if (nk_button_label(ctx, "Save")) others += 10000;
    }
    nk_end(ctx);
}

static void
test_default(void)
{
    int i;
    printf("the default button\n");
    saved = others = 0;
    start(question);
    nk_window_set_focus(ctx, "Question");
    frame();
    press(NK_KEY_ENTER, nk_false);
    CHECK(saved == 1 && others == 0);
    CHECK(!nk_focus_is_shown(ctx));

    /* a held key repeats, but is one press */
    for (i = 0; i < 4; ++i) {
        nk_input_begin(ctx);
        nk_input_key(ctx, NK_KEY_ENTER, nk_false);
        nk_input_key(ctx, NK_KEY_ENTER, i < 3);
        nk_input_end(ctx);
        frame();
    }
    CHECK(saved == 2);

    /* the mouse has chosen another element: it stays the default */
    click(check_place);
    press(NK_KEY_ENTER, nk_false);
    CHECK(saved == 3);
    press_scan(NK_SCAN_SPACE, nk_false); /* only Enter */
    CHECK(saved == 3);

    /* a field with one line has no use for Enter */
    click(name_place);
    CHECK(nk_wants_text_input(ctx));
    type("a");
    press(NK_KEY_ENTER, nk_false);
    CHECK(saved == 4 && !strcmp(name_text, "a"));
    name_flags = NK_EDIT_SIG_ENTER; /* but this one has */
    frame();
    press(NK_KEY_ENTER, nk_false);
    CHECK(saved == 4);
    name_flags = NK_EDIT_MULTILINE;
    frame();
    press(NK_KEY_ENTER, nk_false);
    CHECK(saved == 4 && strchr(name_text, '\n'));
    name_flags = 0;
    name_text[0] = 0;

    /* an open list is closer */
    click(list_place);
    CHECK(question_list);
    press(NK_KEY_ENTER, nk_false);
    CHECK(saved == 4);
    click(check_place);
    frame();
    CHECK(!question_list);

    /* the default of the popup, then that of the window again */
    question_popup = nk_true;
    frame();
    press(NK_KEY_ENTER, nk_false);
    CHECK(others == 100 && saved == 4 && !question_popup);
    press(NK_KEY_ENTER, nk_false);
    CHECK(others == 100 && saved == 5);

    save_disabled = nk_true;
    frame();
    press(NK_KEY_ENTER, nk_false);
    CHECK(saved == 5);
    save_disabled = nk_false;

    /* with a frame Enter belongs to the element in it */
    press(NK_KEY_TAB, nk_false);
    for (i = 0; i < 9 && strcmp(focused, "number"); ++i) press(NK_KEY_TAB, nk_false);
    EXPECT("number");
    press(NK_KEY_ENTER, nk_false); /* ends the number */
    CHECK(saved == 5);
    for (i = 0; i < 9 && strcmp(focused, "cancel"); ++i) press(NK_KEY_TAB, nk_false);
    EXPECT("cancel");
    press(NK_KEY_ENTER, nk_false);
    CHECK(saved == 5 && others == 101);

    nk_focus_enable(ctx, nk_false);
    click(check_place);
    press(NK_KEY_ENTER, nk_false);
    CHECK(saved == 5);
    nk_free(ctx);
}

/* Below the visible part Enter first shows the button. */
static void
long_question(void)
{
    int i;
    if (nk_begin(ctx, "Long", nk_rect(0, 0, 300, 200), 0)) {
        nk_focus_default(ctx, nk_id(ctx, "Save"));
        nk_layout_row_dynamic(ctx, 25, 1);
        for (i = 0; i < 20; ++i) nk_label(ctx, "row", NK_TEXT_LEFT);
        if (nk_button_label(ctx, "Save")) ++saved;
    }
    nk_end(ctx);
}

static void
test_hidden_default(void)
{
    saved = 0;
    start(long_question);
    press(NK_KEY_ENTER, nk_false);
    CHECK(saved == 0 && ctx->active->scrollbar.y > 0);
    press(NK_KEY_ENTER, nk_false);
    CHECK(saved == 1);
    nk_free(ctx);
}
