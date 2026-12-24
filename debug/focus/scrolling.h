/*
 * scrolling.h - groups, lists and what scrolls by itself. Part of
 * test_focus.c.
 */

static int seen_row;

static void
long_group(void)
{
    int i;
    char name[16];
    if (nk_begin(ctx, "Long", nk_rect(0, 0, 400, 200), 0)) {
        nk_layout_row_dynamic(ctx, 150, 2);
        if (nk_group_begin(ctx, "Left", 0)) {
            nk_layout_row_dynamic(ctx, 25, 1);
            for (i = 0; i < 20; ++i) {
                struct nk_rect place = nk_widget_bounds(ctx);
                const struct nk_rect clip = ctx->current->layout->clip;
                sprintf(name, "row %d", i);
                nk_button_label(ctx, name);
                if (nk_widget_has_focus(ctx) && place.y >= clip.y &&
                    place.y + place.h <= clip.y + clip.h) seen_row = i;
                note(name);
            }
            nk_group_end(ctx);
        }
        if (nk_group_begin(ctx, "Right", 0)) {
            nk_layout_row_dynamic(ctx, 25, 1);
            nk_button_label(ctx, "row 0"); /* the same name, another group */
            note("other");
            nk_group_end(ctx);
        }
    }
    nk_end(ctx);
}

static void
test_scrolling(void)
{
    int i;
    char name[16];
    printf("scrolling\n");
    start(long_group);
    press(NK_KEY_TAB, nk_false);
    for (i = 1; i < 20; ++i) {
        press(NK_KEY_DOWN, nk_false);
        sprintf(name, "row %d", i);
        EXPECT(name);
        CHECK(seen_row == i); /* it was scrolled into view */
    }
    for (i = 0; i < 19; ++i) press(NK_KEY_UP, nk_false);
    EXPECT("row 0");
    press(NK_KEY_RIGHT, nk_false);
    EXPECT("other");
    press(NK_KEY_LEFT, nk_false);
    EXPECT("row 0");
    nk_free(ctx);
}

static void
long_list(void)
{
    struct nk_list_view view;
    char name[16];
    int i;
    if (nk_begin(ctx, "List", nk_rect(0, 0, 400, 300), 0)) {
        nk_layout_row_dynamic(ctx, 25, 1);
        nk_button_label(ctx, "Above");
        note("above");
        nk_layout_row_dynamic(ctx, 150, 1);
        if (nk_list_view_begin(ctx, &view, "Rows", 0, 25, 100)) {
            nk_layout_row_dynamic(ctx, 25, 1);
            for (i = view.begin; i < view.end; ++i) {
                sprintf(name, "row %d", i);
                nk_button_label(ctx, name);
                note(name);
            }
            nk_list_view_end(&view);
        }
        nk_layout_row_dynamic(ctx, 25, 1);
        nk_button_label(ctx, "Below");
        note("below");
    }
    nk_end(ctx);
}

/* Only the visible rows are built, nevertheless none may be passed over. */
static void
test_list(void)
{
    char name[16];
    int i;
    printf("list\n");
    start(long_list);
    press(NK_KEY_TAB, nk_false);
    for (i = 0; i < 100; ++i) {
        press(NK_KEY_DOWN, nk_false);
        frame();
        sprintf(name, "row %d", i);
        EXPECT(name);
    }
    press(NK_KEY_DOWN, nk_false);
    EXPECT("below");
    press(NK_KEY_UP, nk_false);
    for (i = 98; i >= 0; --i) {
        press(NK_KEY_UP, nk_false);
        frame();
        sprintf(name, "row %d", i);
        EXPECT(name);
    }
    press(NK_KEY_UP, nk_false);
    EXPECT("above");
    nk_free(ctx);
}
