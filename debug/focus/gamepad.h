/*
 * gamepad.h - gamepad and menus. Part of test_focus.c.
 */

/* ---------------------------------------------------------------- gamepad */

static void
test_gamepad(void)
{
    int i;
    printf("gamepad\n");
    checked = nk_false;
    chosen = 0;
    start(all_kinds);
    press_pad(NK_PAD_DOWN);
    EXPECT("left");
    press_pad(NK_PAD_DOWN);
    EXPECT("check");
    press_pad(NK_PAD_SOUTH);
    CHECK(checked);
    press_pad(NK_PAD_DOWN);
    press_pad(NK_PAD_SOUTH);
    CHECK(nk_wants_text_input(ctx));
    press_pad(NK_PAD_EAST);
    CHECK(!nk_wants_text_input(ctx));
    EXPECT("text");

    /* the stick repeats while it is held */
    ctx->delta_time_seconds = 0.05f;
    for (i = 0; i < 8; ++i) {
        nk_input_begin(ctx);
        nk_input_pad_stick(ctx, 0, 0.1f, -0.9f);
        nk_input_end(ctx);
        frame();
    }
    EXPECT("check");
    for (i = 0; i < 3; ++i) {
        nk_input_begin(ctx);
        nk_input_end(ctx);
        frame();
    }
    EXPECT("left");
    nk_focus_enable(ctx, nk_false);
    press_pad(NK_PAD_DOWN);
    press(NK_KEY_TAB, nk_false);
    CHECK(!nk_focus_is_shown(ctx));
    nk_free(ctx);
}

/* ------------------------------------------------------------------- menus */

static const char *open_menu;
static int commands;

static void
menu_bar(void)
{
    static const char *const names[] = {"File", "Edit"};
    int i;
    open_menu = "";
    if (nk_begin(ctx, "Menu", nk_rect(0, 0, 300, 300), 0)) {
        nk_menubar_begin(ctx);
        nk_layout_row_static(ctx, 25, 60, 2);
        for (i = 0; i < 2; ++i) {
            if (nk_menu_begin_label(ctx, names[i], NK_TEXT_LEFT, nk_vec2(100, 200))) {
                open_menu = names[i];
                nk_layout_row_dynamic(ctx, 25, 1);
                if (nk_menu_item_label(ctx, "First", NK_TEXT_LEFT)) commands += 1;
                if (nk_menu_item_label(ctx, "Second", NK_TEXT_LEFT)) commands += 10;
                nk_menu_end(ctx);
            }
        }
        nk_menubar_end(ctx);
    }
    nk_end(ctx);
}

static void
test_menus(void)
{
    printf("menus\n");
    start(menu_bar);
    press(NK_KEY_TAB, nk_false);
    press(NK_KEY_RIGHT, nk_false);
    press(NK_KEY_ENTER, nk_false);
    CHECK(!strcmp(open_menu, "Edit"));
    press(NK_KEY_DOWN, nk_false);
    press(NK_KEY_ENTER, nk_false);
    CHECK(commands == 10 && !open_menu[0]);
    press(NK_KEY_LEFT, nk_false);
    press(NK_KEY_ENTER, nk_false);
    CHECK(!strcmp(open_menu, "File"));
    press(NK_KEY_ENTER, nk_false);
    CHECK(commands == 11 && !open_menu[0]);
    nk_free(ctx);
}
