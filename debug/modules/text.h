/*
 * text.h - the text editor. Part of test_modules.c.
 */

static void test_text(void)
{
    static const char *const names[] = {"One", "Two"};
    static char text[64] = "text";
    struct nk_text_editor e;
    int i;
    nk_text_editor_init(&e, text, sizeof(text));
    for (i = 0; i < 2; ++i) {
        input(0, 0, 0, NK_KEY_NONE);
        if (nk_begin(&ctx, "Text", nk_rect(0, 0, 400, 300), NK_WINDOW_NO_SCROLLBAR))
            CHECK(!nk_text_editor_show(&ctx, &e));
        nk_end(&ctx);
        nk_clear(&ctx);
        e.fonts = names;
        e.font_count = 2;
    }
    e.wanted_font = 1;
    nk_text_editor_font_done(&e, nk_false);
    CHECK(e.font == 0 && e.wanted_font == 0 && e.font_failed);
    e.wanted_font = 1;
    nk_text_editor_font_done(&e, nk_true);
    CHECK(e.font == 1 && e.wanted_font == 1 && !e.font_failed);
}
