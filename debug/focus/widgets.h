/*
 * widgets.h - every kind of widget with the keyboard. Part of test_focus.c.
 */

static char text[32];
static struct nk_rect text_place;
static int number, slider_value, chosen, presses, extra_rows;
static nk_bool checked, tree_open, list_open, menu_open;
static nk_size progress;

static void
all_kinds(void)
{
    static const char *const items[] = {"One", "Two", "Three"};
    int i;
    list_open = menu_open = tree_open = nk_false;
    if (nk_begin(ctx, "All", nk_rect(0, 0, 300, 600), 0)) {
        nk_layout_row_dynamic(ctx, 25, 2);
        for (i = 0; i < extra_rows; ++i) {
            static char other[8];
            nk_edit_string_zero_terminated(ctx, NK_EDIT_FIELD, other, 8, 0);
            nk_label(ctx, "row", NK_TEXT_LEFT);
        }
        if (nk_button_label(ctx, "Left")) ++presses;
        note("left");
        if (nk_button_label(ctx, "Right")) presses += 100;
        note("right");
        nk_layout_row_dynamic(ctx, 25, 1);
        nk_checkbox_label(ctx, "Check", &checked);
        note("check");
        text_place = nk_widget_bounds(ctx);
        nk_edit_string_zero_terminated(ctx, NK_EDIT_FIELD, text, sizeof(text), 0);
        note("text");
        nk_property_int(ctx, "Number", 0, &number, 100, 5, 1);
        note("number");
        nk_slider_int(ctx, 0, &slider_value, 100, 10);
        note("slider");
        nk_progress(ctx, &progress, 100, nk_true);
        note("progress");
        chosen = nk_combo(ctx, items, 3, chosen, 25, nk_vec2(200, 200));
        note("list");
        list_open = ctx->current->popup.win != 0;
        if (nk_tree_push(ctx, NK_TREE_TAB, "Tree", NK_MINIMIZED)) {
            tree_open = nk_true;
            nk_button_label(ctx, "Left"); /* the same name as above */
            note("inner");
            nk_tree_pop(ctx);
        }
        nk_layout_row_dynamic(ctx, 25, 1);
        if (nk_contextual_begin(ctx, 0, nk_vec2(100, 100), nk_widget_bounds(ctx))) {
            menu_open = nk_true;
            nk_layout_row_dynamic(ctx, 25, 1);
            if (nk_contextual_item_label(ctx, "Do it", NK_TEXT_LEFT)) presses += 1000;
            nk_contextual_end(ctx);
        }
        nk_button_label(ctx, "Last");
        note("last");
    }
    nk_end(ctx);
}

static void
test_tab(void)
{
    static const char *const order[] = {"left", "right", "check", "text",
        "number", "slider", "progress", "list"};
    int i;
    printf("tab\n");
    start(all_kinds);
    EXPECT("");
    press(NK_KEY_DOWN, nk_false); /* does nothing before Tab */
    press(NK_KEY_ENTER, nk_false);
    EXPECT("");
    CHECK(!nk_focus_is_shown(ctx) && !presses);
    for (i = 0; i < 8; ++i) {
        press(NK_KEY_TAB, nk_false);
        EXPECT(order[i]);
        CHECK(nk_wants_text_input(ctx) == (i == 3 || i == 4));
    }
    for (i = 6; i >= 0; --i) {
        press(NK_KEY_TAB, nk_true);
        EXPECT(order[i]);
    }
    press(NK_KEY_TAB, nk_true); /* around the edge and back */
    EXPECT("last");
    press(NK_KEY_TAB, nk_false);
    EXPECT("left");
    nk_free(ctx);
}

static void
test_elements(void)
{
    printf("elements\n");
    presses = 0;
    start(all_kinds);
    press(NK_KEY_TAB, nk_false);
    press(NK_KEY_ENTER, nk_false);
    CHECK(presses == 1);
    press(NK_KEY_RIGHT, nk_false);
    EXPECT("right");
    press(NK_KEY_RIGHT, nk_false); /* the row ends here */
    EXPECT("right");
    nk_input_begin(ctx);
    nk_input_scan(ctx, NK_SCAN_SPACE, nk_true);
    nk_input_end(ctx);
    frame();
    CHECK(presses == 101);
    press(NK_KEY_DOWN, nk_false);
    EXPECT("check");
    press(NK_KEY_ENTER, nk_false);
    CHECK(checked);

    /* arrows only select the field, Enter starts typing, Escape ends it */
    press(NK_KEY_DOWN, nk_false);
    EXPECT("text");
    CHECK(!nk_wants_text_input(ctx));
    press(NK_KEY_ENTER, nk_false);
    CHECK(nk_wants_text_input(ctx) && !text[0]);
    type("word");
    CHECK(!strcmp(text, "word"));
    press(NK_KEY_TEXT_RESET_MODE, nk_false);
    CHECK(!nk_wants_text_input(ctx) && nk_focus_is_shown(ctx));
    EXPECT("text");
    press(NK_KEY_ENTER, nk_false); /* everything is selected now */
    type("new");
    CHECK(!strcmp(text, "new"));

    /* a number: Tab keeps what was typed */
    press(NK_KEY_TAB, nk_false);
    EXPECT("number");
    type("42");
    press(NK_KEY_TAB, nk_false);
    EXPECT("slider");
    CHECK(number == 42);
    press(NK_KEY_UP, nk_false);
    EXPECT("number");
    press(NK_KEY_RIGHT, nk_false);
    CHECK(number == 47);
    press(NK_KEY_LEFT, nk_false);
    CHECK(number == 42);

    press(NK_KEY_DOWN, nk_false);
    press(NK_KEY_RIGHT, nk_false);
    press(NK_KEY_RIGHT, nk_false);
    EXPECT("slider");
    CHECK(slider_value == 20);
    press(NK_KEY_DOWN, nk_false);
    press(NK_KEY_RIGHT, nk_false);
    EXPECT("progress");
    CHECK(progress == 5);
    nk_free(ctx);
}

static void
test_lists(void)
{
    printf("lists\n");
    presses = 0;
    start(all_kinds);
    press(NK_KEY_TAB, nk_true);
    press(NK_KEY_UP, nk_false);
    press(NK_KEY_UP, nk_false);
    EXPECT("list");
    press(NK_KEY_ENTER, nk_false);
    CHECK(list_open);
    press(NK_KEY_DOWN, nk_false);
    press(NK_KEY_DOWN, nk_false);
    CHECK(chosen == 0);
    press(NK_KEY_ENTER, nk_false);
    CHECK(chosen == 2 && !list_open);
    EXPECT("list");
    press(NK_KEY_ENTER, nk_false);
    CHECK(list_open);
    press(NK_KEY_TEXT_RESET_MODE, nk_false);
    CHECK(chosen == 2 && !list_open);
    EXPECT("list");

    /* the tree opens to the right and closes to the left */
    press(NK_KEY_DOWN, nk_false);
    press(NK_KEY_RIGHT, nk_false);
    CHECK(tree_open);
    press(NK_KEY_DOWN, nk_false);
    EXPECT("inner");
    press(NK_KEY_UP, nk_false);
    press(NK_KEY_LEFT, nk_false);
    CHECK(!tree_open);

    /* the menu of the right mouse button */
    press(NK_KEY_DOWN, nk_false);
    EXPECT("last");
    press(NK_KEY_F10, nk_true);
    CHECK(menu_open);
    press(NK_KEY_ENTER, nk_false);
    CHECK(!menu_open && presses == 1000);
    nk_free(ctx);
}
