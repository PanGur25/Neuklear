/*
 * color.h - colors and widgets of the program. Part of test_focus.c.
 */

static struct nk_colorf color;
static enum nk_color_format color_format;
static int own_presses;

static void
color_and_own(void)
{
    struct nk_rect bounds;
    enum nk_widget_layout_states state;
    if (nk_begin(ctx, "Color", nk_rect(0, 0, 300, 400), 0)) {
        nk_layout_row_dynamic(ctx, 25, 1);
        nk_button_label(ctx, "Before");
        note("before");
        nk_layout_row_dynamic(ctx, 150, 1);
        nk_color_pick(ctx, &color, color_format);
        note("color");
        nk_layout_row_dynamic(ctx, 25, 1);
        state = nk_widget(&bounds, ctx);
        own_presses += nk_focus_widget(ctx, "Own", bounds, state);
        note("own");
    }
    nk_end(ctx);
}

static nk_bool
is_close(float a, float b)
{
    return NK_ABS(a - b) < 0.005f;
}

static void
test_color(void)
{
    float hsva[4], before[4];
    int i;
    printf("color\n");
    color.r = 0.8f; color.g = 0.4f; color.b = 0.4f; color.a = 0.5f;
    color_format = NK_RGBA;
    start(color_and_own);
    press(NK_KEY_TAB, nk_false);
    press(NK_KEY_DOWN, nk_false);
    EXPECT("color");
    nk_colorf_hsva_fv(before, color);
    press(NK_KEY_ENTER, nk_false);
    press(NK_KEY_RIGHT, nk_false);
    press(NK_KEY_RIGHT, nk_false);
    press(NK_KEY_UP, nk_false);
    EXPECT("color");
    nk_colorf_hsva_fv(hsva, color);
    CHECK(is_close(hsva[1], before[1] + 0.04f) && is_close(hsva[2], before[2] + 0.02f));
    CHECK(is_close(color.a, 0.5f));
    for (i = 0; i < 60; ++i) press(NK_KEY_DOWN, nk_false); /* black ... */
    CHECK(color.r < 0.01f && color.g < 0.01f);
    for (i = 0; i < 60; ++i) press(NK_KEY_UP, nk_false); /* ... and back */
    nk_colorf_hsva_fv(hsva, color);
    CHECK(is_close(hsva[1], before[1] + 0.04f) && is_close(hsva[2], 1));
    press(NK_KEY_TEXT_RESET_MODE, nk_false); /* arrows move again */

    press(NK_KEY_RIGHT, nk_false);
    press(NK_KEY_ENTER, nk_false);
    press(NK_KEY_DOWN, nk_false);
    nk_colorf_hsva_fv(hsva, color);
    CHECK(is_close(hsva[0], 0.02f) && is_close(hsva[1], before[1] + 0.04f));
    press(NK_KEY_ENTER, nk_false);
    press(NK_KEY_RIGHT, nk_false);
    press(NK_KEY_ENTER, nk_false);
    press(NK_KEY_UP, nk_false);
    CHECK(is_close(color.a, 0.52f));
    EXPECT("color");
    press(NK_KEY_TAB, nk_false); /* leaves it at once */
    EXPECT("own");
    press(NK_KEY_ENTER, nk_false);
    CHECK(own_presses == 1);
    press(NK_KEY_UP, nk_false);
    press(NK_KEY_UP, nk_false);
    EXPECT("before");
    CHECK(is_close(color.a, 0.52f));

    /* white has no hue, it is found again nevertheless */
    color_format = NK_RGB;
    color.r = color.g = color.b = 1;
    press(NK_KEY_TAB, nk_false);
    press(NK_KEY_TAB, nk_false);
    press(NK_KEY_ENTER, nk_false);
    for (i = 0; i < 10; ++i) press(NK_KEY_DOWN, nk_false);
    nk_colorf_hsva_fv(hsva, color);
    CHECK(NK_ABS(hsva[0] - 0.2f) < 0.02f && hsva[1] < 0.01f);
    press(NK_KEY_TAB, nk_false); /* no alpha now */
    EXPECT("own");
    nk_free(ctx);
}
