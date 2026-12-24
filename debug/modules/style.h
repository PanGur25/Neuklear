/*
 * style.h - the style editor and the files of styles. Part of test_modules.c.
 */

static void show_styles(struct nk_style_editor *e)
{
    int i;
    ctx.style.window.scrollbar_size = nk_vec2(0, 0);
    for (i = 0; i < 3; ++i) { /* everything is opened, row by row */
        input(0, 0, 0, NK_KEY_NONE);
        if (nk_begin(&ctx, "Style", nk_rect(0, 0, 400, 60000), 0)) {
            struct nk_table *table;
            CHECK(nk_style_editor_show(&ctx, e) == NK_STYLE_EDITOR_NOTHING);
            for (table = ctx.current->tables; table; table = table->next) {
                unsigned int k;
                for (k = 0; k < table->size; ++k) table->values[k] = NK_MAXIMIZED;
            }
        }
        nk_end(&ctx);
        nk_clear(&ctx);
    }
}
static nk_bool text_has(struct nk_style_editor *e, const char *part)
{
    nk_size len, i;
    const char *text = nk_style_editor_text(e, &len);
    for (i = 0; i + strlen(part) <= len; ++i) if (!memcmp(text + i, part, strlen(part))) return nk_true;
    return nk_false;
}
static nk_bool text_is(struct nk_style_editor *e, const char *wanted)
{
    nk_size len;
    const char *text = nk_style_editor_text(e, &len);
    const nk_bool same = len == strlen(wanted) && !memcmp(text, wanted, len);
    if (!same) printf("--- is\n%.*s--- not\n%s---\n", (int)len, text, wanted);
    return same;
}
static void test_styles(void)
{
    static const struct nk_style_files files = {"styles", "style.txt", "fixed"};
    static struct nk_style_editor e, next;
    const struct thing *t;
    nk_style_files_start(&ctx, &e, &files);
    CHECK(!strcmp(e.current, "classic") && !e.fixed && e.name_count == 1);
    CHECK(thing_find("/app/styles/classic.nks") != 0);
    show_styles(&e);
    CHECK(!e.changed && !e.apply && !e.message[0]);

    e.style.button.rounding = 9;
    e.changed = e.apply = nk_true;
    strcpy(e.wanted, "no/name");
    nk_style_files_update(&ctx, &e, &files, NK_STYLE_EDITOR_SAVE_AS);
    CHECK(ctx.style.button.rounding == 9 && e.changed);
    strcpy(e.wanted, "fixed");
    nk_style_files_update(&ctx, &e, &files, NK_STYLE_EDITOR_SAVE_AS);
    CHECK(!e.changed && e.name_count == 2 && !strcmp(e.current, "fixed"));
    t = thing_find("/app/style.txt");
    CHECK(t && !strcmp(t->text, "fixed"));
    t = thing_find("/app/styles/fixed.nks");
    CHECK(t && strstr(t->text, "style \"fixed\"\n") && strstr(t->text, "button {\n    rounding  9\n}\n"));
    CHECK(t && strstr(t->text, "// background, text and selected are for all states"));

    nk_style_default(&ctx);
    nk_style_files_start(&ctx, &next, &files); /* the program starts again */
    CHECK(!strcmp(next.current, "fixed") && next.fixed);
    CHECK(ctx.style.button.rounding == 9);
    nk_style_files_end(&next);
    nk_style_files_end(&e);
}

/* A sheet as somebody has written it stays that way, but for the changed lines. */
struct program_look {struct nk_color axis, frame; float line;};
static const struct nk_style_own_value program_values[] = {
    {"axis", NK_STYLE_VALUE_COLOR, NK_OFFSETOF(struct program_look, axis), "#ff0000"},
    {"frame", NK_STYLE_VALUE_COLOR, NK_OFFSETOF(struct program_look, frame), "button.active"},
    {"line", NK_STYLE_VALUE_NUMBER, NK_OFFSETOF(struct program_look, line), "2"},
    {0, NK_STYLE_VALUE_NONE, 0, 0}
};
static const struct nk_style_own program_own = {"tool", nk_false, program_values};

static void test_style_sheet(void)
{
    static const struct nk_style_files files = {"styles", 0, 0};
    static const char sheet[] =
        "// mine\nstyle \"Mine\"\nbase  below\n\ncolors {\n  accent  #102030 // loved\n}\n"
        "button {\n  hover accent\n  shine 5\n  rounding 3\n}\nmenu_button like button\n"
        "program tool {\n  axis lighter(accent, 10%)\n}\nprogram other {\n  what ever\n}\n";
    static const char old[] = "neuklear-style 1\nbutton.rounding 5\ntool.line 7\n";
    static const char below[] = "style \"Below\"\nbutton {\n  padding 7\n  rounding 4\n}\n";
    static struct nk_style_editor e;
    struct program_look look;
    struct nk_style before;
    nk_system_write_file("/app/styles/mine.nks", sheet, sizeof(sheet) - 1);
    nk_system_write_file("/app/styles/below.nks", below, sizeof(below) - 1);
    nk_system_write_file("/app/styles/old.txt", old, sizeof(old) - 1);
    nk_style_files_start(&ctx, &e, &files);
    strcpy(e.wanted, "mine");
    nk_style_files_update(&ctx, &e, &files, NK_STYLE_EDITOR_LOAD);
    CHECK(!strcmp(e.current, "mine") && ctx.style.menu_button.padding.x != 0);
    CHECK(strstr(e.message, "line 10") || strstr(e.message, "Line 10")); /* "shine" */
    nk_style_own(&ctx, &program_own, &look);
    CHECK(look.line == 2 && look.axis.r == 0x28);
    show_styles(&e);
    CHECK(!e.changed && text_is(&e, sheet));

    /* a named color goes to all of its places, and to the program */
    CHECK(nkse_set(&e, "colors.accent", "#ff0000"));
    CHECK(e.changed && e.apply && ctx.style.button.hover.data.color.r != 255);
    nk_style_files_update(&ctx, &e, &files, NK_STYLE_EDITOR_NOTHING);
    CHECK(ctx.style.button.hover.data.color.r == 255 && ctx.style.menu_button.hover.data.color.r == 255);
    CHECK(nkse_set(&e, "program tool.line", "4"));
    nk_style_editor_apply(&e, &ctx);
    nk_style_own(&ctx, &program_own, &look);
    CHECK(look.line == 4 && look.axis.r == 255);
    CHECK(nkse_set(&e, "colors.accent", "#102030") && nkse_set(&e, "program tool.line", 0));
    CHECK(text_is(&e, sheet));
    /* the value of the base needs no line */
    CHECK(nkse_set(&e, "button.rounding", "4") && nkse_set(&e, "button.padding", "7"));
    CHECK(!nkse_set(&e, "button.like", "menu_button") && strstr(e.message, "ring"));
    CHECK(nkse_set(&e, "button.rounding", "4"));
    CHECK(!text_has(&e, "  rounding"));
    CHECK(e.style.button.rounding == 4);
    /* a program changes the copy of the style itself */
    e.style.focus.border = 5;
    e.apply = nk_true;
    nk_style_editor_apply(&e, &ctx);
    CHECK(ctx.style.focus.border == 5);
    CHECK(text_has(&e, "// loved"));
    /* a theme from outside; its look is written on the same base */
    nk_style_set_theme(&ctx, NK_THEME_BLUE);
    before = ctx.style;
    nk_style_editor_notice(&e, &ctx);
    CHECK(e.changed && !memcmp(&before.button.normal.data.color,
        &e.style.button.normal.data.color, 4) && before.button.rounding == e.style.button.rounding);
    show_styles(&e);

    /* an old file becomes a sheet when it is saved */
    strcpy(e.wanted, "old");
    nk_style_files_update(&ctx, &e, &files, NK_STYLE_EDITOR_LOAD);
    CHECK(ctx.style.button.rounding == 5 && !strcmp(e.current, "old"));
    nk_style_files_update(&ctx, &e, &files, NK_STYLE_EDITOR_SAVE);
    CHECK(thing_find("/app/styles/old.nks") && !strcmp(thing_find("/app/styles/old.txt")->text, old));
    CHECK(!strcmp(thing_find("/app/styles/old.nks")->text, "style \"old\"\nbase  classic\n\n"
        "button {\n    rounding  5\n}\n\nprogram tool {\n    line  7\n}\n"));
    /* a damaged one tells its line and changes nothing */
    nk_system_write_file("/app/styles/mine.nks", "style \"M\"\nbutton {\n  hover no\n}\n", 32);
    strcpy(e.wanted, "mine");
    nk_style_files_update(&ctx, &e, &files, NK_STYLE_EDITOR_LOAD);
    CHECK(!strcmp(e.current, "old") && strstr(e.message, "Line 3") && ctx.style.button.rounding == 5);
    nk_style_files_end(&e);
    nk_style_default(&ctx);
}

/* The modules take their colors from the style, each on its own. */
static void test_module_looks(void)
{
    static const char sheet[] = "style \"X\"\ncolors {\n  window #102030\n}\n"
        "module file_browser {\n  accent #010203\n  row_height 30\n}\n"
        "module node_editor {\n  slot #040506\n  grid #0a0a0a\n}\n";
    static struct nk_node_editor nodes;
    struct nk_style_report report;
    nk_style_default(&ctx);
    nk_node_editor_init(&nodes);
    nodes.style.grid = nk_rgb(1, 1, 1); /* chosen by the program */
    nkfb_read_look(&ctx);
    CHECK(nkfb_look.row_height == 24 &&
        !memcmp(&nkfb_look.window, &ctx.style.window.background, sizeof(struct nk_color)));
    CHECK(nk_style_load_sheet(&ctx, sheet, sizeof(sheet) - 1, 0, &report) && !report.line);
    nkfb_read_look(&ctx);
    CHECK(nkfb_look.row_height == 30 && nkfb_look.accent.b == 3 && nkfb_look.window.b == 0x30);
    nk_style_own_follow(&ctx, &nkne_style_own, &nodes.style, &nodes.last_style);
    CHECK(nodes.style.slot.r == 4 && nodes.style.grid.r == 1);
    nk_style_set_theme(&ctx, NK_THEME_WHITE);
    nkfb_read_look(&ctx);
    nk_style_own_follow(&ctx, &nkne_style_own, &nodes.style, &nodes.last_style);
    CHECK(nkfb_look.window.r > 150 && nodes.style.background.r > 130 && nodes.style.slot.r == 128);
    nk_style_default(&ctx);
}

/* The window "Configurator" of the examples: themes and kept styles. */
static void test_configurator(void)
{
    static struct configurator c;
    struct nk_style_editor *e = &c.editor;
    const struct nk_user_font *before = ctx.style.font;
    int i;
    nk_style_default(&ctx);
    configurator_start(&ctx, &c);
    CHECK(e->name_count == NK_THEME_COUNT && e->fixed && !e->changed);
    CHECK(!strcmp(e->current, nk_style_get_theme_name(NK_THEME_DEFAULT)));

    e->style.button.rounding = 9;
    e->changed = e->apply = nk_true;
    nk_style_editor_apply(e, &ctx);
    configurator_keep(&c, nk_style_get_theme_name(NK_THEME_RED));
    CHECK(e->changed && e->name_count == NK_THEME_COUNT); /* the name is taken */
    configurator_keep(&c, "mine");
    CHECK(!e->changed && !e->fixed && !strcmp(e->current, "mine"));

    configurator_load(&ctx, &c, nk_style_get_theme_name(NK_THEME_DEFAULT));
    CHECK(ctx.style.button.rounding != 9 && e->fixed);
    configurator_load(&ctx, &c, "mine");
    CHECK(ctx.style.button.rounding == 9 && e->style.button.rounding == 9 && !e->fixed);
    CHECK(ctx.style.font == before);

    e->style.button.rounding = 3;
    configurator_keep(&c, "mine"); /* the same name again takes no new place */
    CHECK(e->name_count == NK_THEME_COUNT + 1);
    for (i = 1; i <= CONFIGURATOR_KEPT; ++i) {
        char name[32];
        sprintf(name, "more %d", i);
        configurator_keep(&c, name);
    }
    CHECK(e->name_count == NK_THEME_COUNT + CONFIGURATOR_KEPT);
    CHECK(!strcmp(e->current, "more 7"));
    configurator_load(&ctx, &c, "more 8");
    CHECK(!strcmp(e->current, "more 7"));
    configurator_load(&ctx, &c, "mine");
    CHECK(ctx.style.button.rounding == 3);
    nk_style_default(&ctx);

    for (i = 0; i < 3; ++i) { /* another style from outside is taken over */
        if (i == 1) nk_style_set_theme(&ctx, NK_THEME_RED);
        input(0, 0, 0, NK_KEY_NONE);
        CHECK(style_configurator(&ctx));
        nk_clear(&ctx);
    }
    nk_style_default(&ctx);
}
