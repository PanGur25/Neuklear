/*
 * numbers.h - numbers with the keyboard. Part of test_focus.c.
 */

static void
test_numbers(void)
{
    printf("numbers\n");
    extra_rows = 0;
    start(all_kinds);
    click(text_place);
    CHECK(nk_wants_text_input(ctx) && !nk_focus_is_shown(ctx));
    EXPECT("text");
    press(NK_KEY_TEXT_END, nk_false);
    strcpy(text, "a");
    extra_rows = 2; /* fields appear above the one that is typed into */
    type("b");
    type("c");
    CHECK(strlen(text) == 3);
    EXPECT("text");
    extra_rows = 0;
    type("d");
    CHECK(strlen(text) == 4);
    EXPECT("text");
    nk_free(ctx);

    /* an open list keeps being that list */
    start(all_kinds);
    press(NK_KEY_TAB, nk_true);
    press(NK_KEY_UP, nk_false);
    press(NK_KEY_UP, nk_false);
    press(NK_KEY_ENTER, nk_false);
    extra_rows = 1;
    frame();
    frame();
    CHECK(list_open);
    extra_rows = 0;
    nk_free(ctx);
}

/* Memory of its own for the same text in every frame, as programs do that build
 * their data anew. */
static void
moving_memory(void)
{
    static char memory[4][32];
    static int turn;
    turn = (turn + 1) % 4;
    strcpy(memory[turn], text);
    if (nk_begin(ctx, "Moving", nk_rect(0, 0, 300, 200), 0)) {
        nk_layout_row_dynamic(ctx, 25, 1);
        text_place = nk_widget_bounds(ctx);
        nk_edit_string_zero_terminated(ctx, NK_EDIT_FIELD, memory[turn], 32, 0);
    }
    nk_end(ctx);
    strcpy(text, memory[turn]);
}

static int rows[4], deleted;

static void
equal_rows(void)
{
    static char label[16];
    static int count;
    int i;
    sprintf(label, "Times %d", ++count);
    if (nk_begin(ctx, "Rows", nk_rect(0, 0, 300, 300), 0)) {
        nk_layout_row_dynamic(ctx, 25, 1);
        nk_button_label(ctx, label); /* another number in every frame */
        note("times");
        nk_id_next(ctx, "named");
        nk_button_label(ctx, label);
        CHECK(nk_widget_id(ctx) == nk_id(ctx, "named"));
        note("named");
        for (i = 0; i < 4; ++i) {
            char name[8];
            if (!rows[i]) continue;
            sprintf(name, "row %d", rows[i]);
            nk_id_push_int(ctx, rows[i]);
            if (nk_button_label(ctx, "Delete")) deleted = rows[i];
            note(name);
            nk_id_pop(ctx);
        }
    }
    nk_end(ctx);
}

static void
test_changing_numbers(void)
{
    int i;
    printf("changing numbers\n");
    text[0] = 0;
    start(moving_memory);
    click(text_place);
    for (i = 0; i < 5; ++i) type("x");
    CHECK(!strcmp(text, "xxxxx"));
    nk_free(ctx);

    for (i = 0; i < 4; ++i) rows[i] = i + 1;
    start(equal_rows);
    press(NK_KEY_TAB, nk_false);
    EXPECT("times");
    press(NK_KEY_TAB, nk_false);
    EXPECT("named");
    for (i = 0; i < 3; ++i) press(NK_KEY_TAB, nk_false);
    EXPECT("row 3");
    rows[0] = 0; /* the first row disappears */
    frame();
    EXPECT("row 3");
    press(NK_KEY_ENTER, nk_false);
    CHECK(deleted == 3);
    rows[2] = 0; /* now the row itself; the next one is the nearest */
    frame();
    EXPECT("");
    press(NK_KEY_UP, nk_false);
    EXPECT("row 2");
    nk_free(ctx);
}
