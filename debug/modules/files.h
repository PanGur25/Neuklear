/*
 * files.h - the file browser. Part of test_modules.c.
 */

static enum nk_file_browser_answer browse(struct nk_file_browser *b, int x, int y,
    int down, enum nk_keys key)
{
    static struct nk_style before;
    enum nk_file_browser_answer answer = NK_FILE_BROWSER_BUSY;
    input(x, y, down, key);
    before = ctx.style;
    if (nk_begin(&ctx, "Files", nk_rect(0, 0, 900, 600), NK_WINDOW_NO_SCROLLBAR))
        answer = nk_file_browser_show(&ctx, b);
    CHECK(!memcmp(&before, &ctx.style, sizeof(before))); /* own look again */
    nk_end(&ctx);
    nk_clear(&ctx);
    return answer;
}
static enum nk_file_browser_answer browse_key(struct nk_file_browser *b, enum nk_keys key)
{
    enum nk_file_browser_answer answer = browse(b, 899, 599, 0, key);
    const enum nk_file_browser_answer after = browse(b, 899, 599, 0, key);
    return answer ? answer : after;
}
static enum nk_file_browser_answer browse_click(struct nk_file_browser *b, int x, int y)
{
    enum nk_file_browser_answer answer = NK_FILE_BROWSER_BUSY;
    int i;
    for (i = 0; i < 5; ++i) {
        const enum nk_file_browser_answer now = browse(b, x, y, i == 2, NK_KEY_NONE);
        if (now) answer = now;
    }
    return answer;
}
#define SAVE_X 640  /* the first button at the bottom */
#define CANCEL_X 820
#define BOTTOM_Y 572

static void test_open(void)
{
    struct nk_file_browser *b =
        nk_file_browser_create(NK_FILE_BROWSER_OPEN, "/work", "/app/places.txt");
    CHECK(b != 0);
    if (!b) return;
    CHECK(!nk_file_browser_path(b)[0]);
    CHECK(browse_key(b, NK_KEY_NONE) == NK_FILE_BROWSER_BUSY);
    CHECK(b->folder.count == 3); /* one folder, two files */
    browse_key(b, NK_KEY_DOWN);
    CHECK(browse_key(b, NK_KEY_ENTER) == NK_FILE_BROWSER_BUSY); /* a folder */
    CHECK(!strcmp(b->folder.path, "/work/inner/"));
    browse_key(b, NK_KEY_BACKSPACE);
    CHECK(!strcmp(b->folder.path, "/work/") && b->selected == 0);
    browse_key(b, NK_KEY_DOWN);
    CHECK(browse_key(b, NK_KEY_ENTER) == NK_FILE_BROWSER_CHOSEN);
    CHECK(!strcmp(nk_file_browser_path(b), "/work/a.txt"));
    CHECK(browse_key(b, NK_KEY_NONE) == NK_FILE_BROWSER_BUSY); /* given once */
    CHECK(browse_click(b, CANCEL_X, BOTTOM_Y) == NK_FILE_BROWSER_CANCELLED);
    /* Escape does the same, but ends typing first */
    CHECK(browse_key(b, NK_KEY_TEXT_RESET_MODE) == NK_FILE_BROWSER_CANCELLED);
    browse_click(b, 400, BOTTOM_Y);
    CHECK(nk_wants_text_input(&ctx));
    CHECK(browse_key(b, NK_KEY_TEXT_RESET_MODE) == NK_FILE_BROWSER_BUSY);
    CHECK(!nk_wants_text_input(&ctx));
    b->naming = 1;
    browse_key(b, NK_KEY_NONE);
    CHECK(browse_key(b, NK_KEY_TEXT_RESET_MODE) == NK_FILE_BROWSER_BUSY && !b->naming);
    CHECK(browse_key(b, NK_KEY_TEXT_RESET_MODE) == NK_FILE_BROWSER_CANCELLED);
    nk_file_browser_set_name(b, "missing.txt");
    CHECK(browse_click(b, SAVE_X, BOTTOM_Y) == NK_FILE_BROWSER_BUSY);
    CHECK(b->message[0]);

    /* keys that are meant for another window change nothing */
    nk_file_browser_set_name(b, "a.txt");
    if (nk_begin(&ctx, "Other", nk_rect(0, 0, 10, 10), 0)) {}
    nk_end(&ctx);
    browse(b, 899, 599, 0, NK_KEY_NONE); /* a new window would take the focus */
    nk_window_set_focus(&ctx, "Other");
    input(899, 599, 0, NK_KEY_ENTER);
    if (nk_begin(&ctx, "Files", nk_rect(0, 0, 900, 600), NK_WINDOW_NO_SCROLLBAR))
        CHECK(nk_file_browser_show(&ctx, b) == NK_FILE_BROWSER_BUSY);
    nk_end(&ctx);
    if (nk_begin(&ctx, "Other", nk_rect(0, 0, 10, 10), 0)) {}
    nk_end(&ctx);
    nk_clear(&ctx);
    input(899, 599, 0, NK_KEY_ENTER);
    nk_window_set_focus(&ctx, "Files");

    nk_file_browser_free(b);
    CHECK(thing_find("/app/places.txt") != 0);
    b = nk_file_browser_create(NK_FILE_BROWSER_OPEN, "/no such folder", "/app/places.txt");
    CHECK(b && b->places.lists[NKFB_PLACES_RECENT].count >= 2); /* remembered */
    nk_file_browser_free(b);
    nk_file_browser_free(0);
}

/* With the frame of the focus: Tab, arrows, Enter. The names of the elements are not
 * known here, what is selected shows where the focus is. */
static void test_browser_focus(void)
{
    struct nk_file_browser *b =
        nk_file_browser_create(NK_FILE_BROWSER_OPEN, "/work", "/app/places.txt");
    char path[64];
    int i, look;
    CHECK(b != 0);
    if (!b) return;
    nk_system_make_folder("/work/long");
    for (i = 0; i < 40; ++i) {
        sprintf(path, "/work/long/%02d.txt", i);
        nk_system_write_file(path, "x", 1);
    }
    for (look = 0; look < 2; ++look) {
        b->tiles = look;
        browse_key(b, NK_KEY_NONE);
        nkfb_browser_go(b, "/work/");
        browse_key(b, NK_KEY_NONE);
        for (i = 0; i < 60 && b->selected != 0; ++i) browse_key(b, NK_KEY_TAB);
        CHECK(b->selected == 0 && nk_focus_is_shown(&ctx));
        browse_key(b, look ? NK_KEY_RIGHT : NK_KEY_DOWN);
        CHECK(b->selected == 1);
        browse_key(b, NK_KEY_ENTER); /* into the folder */
        CHECK(!strcmp(b->folder.path, "/work/long/"));
        browse_key(b, NK_KEY_NONE);
        for (i = 0; i < 60 && b->selected != 0; ++i) browse_key(b, NK_KEY_TAB);
        for (i = 0; i < 39 && b->selected != 39; ++i) {
            /* down as far as it goes, then to the right */
            const int last_row = look && b->selected + b->columns > 39;
            browse_key(b, last_row ? NK_KEY_RIGHT : NK_KEY_DOWN);
            browse(b, 899, 599, 0, NK_KEY_NONE); /* a list scrolls first */
        }
        CHECK(b->selected == 39); /* the end, although it was scrolled away */
        CHECK(browse_key(b, NK_KEY_ENTER) == NK_FILE_BROWSER_CHOSEN);
        CHECK(!strcmp(nk_file_browser_path(b), "/work/long/39.txt"));
        browse_key(b, NK_KEY_BACKSPACE);
        CHECK(!strcmp(b->folder.path, "/work/"));
    }
    nk_file_browser_free(b);
}

static int shows(const struct nk_file_browser *b, const char *name)
{
    int i;
    for (i = 0; i < b->folder.shown_count; ++i)
        if (!strcmp(b->folder.shown[i]->name, name)) return 1;
    return 0;
}

/* Kinds of the program beside the standard ones. */
static void test_kinds(void)
{
    static const struct nk_file_kind kinds[] = {
        {"map", "Maps", "map  BSP", NK_FILE_SYMBOL_PICTURE, {1, 2, 3, 255}, 0},
        {"bundle", 0, "tar.gz", NK_FILE_SYMBOL_FILE, {0, 0, 0, 0}, 0},
        {"note", "Notes", "txt", NK_FILE_SYMBOL_TEXT, {0, 0, 0, 0}, 0}
    };
    static const char *const files[] = {"/kinds/E1L1.MAP", "/kinds/base.bsp",
        "/kinds/a.TAR.GZ", "/kinds/b.gz", "/kinds/read.txt", "/kinds/map", "/kinds/.map",
        "/kinds/x.maps", "/kinds/pic.png"};
    struct nk_file_browser *b;
    char text[64];
    int i;
    CHECK(nk_file_kind_find("x.MAP", kinds, 3) == &kinds[0]);
    CHECK(nk_file_kind_find("x.Bsp", kinds, 3) == &kinds[0]);
    CHECK(nk_file_kind_find("x.tar.gz", kinds, 3) == &kinds[1]);
    CHECK(!strcmp(nk_file_kind_find("x.gz", kinds, 3)->name, "archive"));
    CHECK(!strcmp(nk_file_kind_find("x.MAP", 0, 0)->name, "file"));
    CHECK(nk_file_kind_find("x.", kinds, 3) == nk_file_kind_standard(0));
    CHECK(nk_file_kind_find("", kinds, 3) == nk_file_kind_standard(0));
    CHECK(!nk_file_kind_standard(-1) && !nk_file_kind_standard(100));
    CHECK(!nk_file_kind_fits(&kinds[0], ".map") && !nk_file_kind_fits(&kinds[0], "map"));
    nk_file_kind_text(text, sizeof(text), &kinds[0], "x.map");
    CHECK(!strcmp(text, "MAP"));
    nk_file_kind_text(text, sizeof(text), &kinds[0], "x.bsp");
    CHECK(!strcmp(text, "BSP map"));
    nk_file_kind_text(text, sizeof(text), nk_file_kind_find("a.wav", 0, 0), "a.wav");
    CHECK(!strcmp(text, "WAV sound"));
    nk_file_kind_text(text, sizeof(text), nk_file_kind_standard(0), "Makefile");
    CHECK(!strcmp(text, "file"));
    for (i = 1; i < 12; ++i) { /* never more than there is room for */
        memset(text, 'x', sizeof(text));
        nk_file_kind_text(text, i, &kinds[0], "x.bsp");
        CHECK((int)strlen(text) < i && text[i] == 'x');
    }

    nk_system_make_folder("/kinds");
    nk_system_make_folder("/kinds/inner.map");
    for (i = 0; i < (int)NK_LEN(files); ++i) nk_system_write_file(files[i], "x", 1);
    b = nk_file_browser_create(NK_FILE_BROWSER_OPEN, "/kinds", 0);
    CHECK(b != 0);
    if (!b) return;
    CHECK(b->folder.shown_count == 10);
    CHECK(!nk_file_browser_choose_kind(b, "map"));
    nk_file_browser_set_kinds(b, kinds, 3);
    CHECK(b->folder.shown_count == 10);
    CHECK(nk_file_browser_choose_kind(b, "MAP"));
    CHECK(b->folder.shown_count == 3); /* folders are always there */
    CHECK(shows(b, "E1L1.MAP") && shows(b, "base.bsp") && shows(b, "inner.map"));
    browse_key(b, NK_KEY_NONE);
    CHECK(nk_file_browser_choose_kind(b, "note") && shows(b, "read.txt"));
    /* a standard kind keeps the ending that the program names in another way */
    CHECK(nk_file_browser_choose_kind(b, "text") && shows(b, "read.txt"));
    CHECK(nk_file_browser_choose_kind(b, "picture") && shows(b, "pic.png"));
    CHECK(!nk_file_browser_choose_kind(b, "nothing") && shows(b, "pic.png"));
    CHECK(nk_file_browser_choose_kind(b, 0) && b->folder.shown_count == 10);

    /* the list: "All files", then the kinds of the program */
    browse_click(b, 830, 20);
    browse_click(b, 830, 20 + 14 + 4 + 26 + 13);
    CHECK(b->folder.filter == &kinds[0]);
    browse_click(b, 830, 20);
    browse_click(b, 830, 20 + 14 + 4 + 13);
    CHECK(!b->folder.filter);

    b->folder.order = NKFB_ORDER_KIND;
    nkfb_browser_arrange(b);
    CHECK(b->folder.shown[0]->info.is_folder);
    CHECK(b->folder.shown[1]->kind == nk_file_kind_standard(0));
    b->tiles = 1;
    browse_key(b, NK_KEY_NONE);
    nk_file_browser_set_kinds(b, 0, 0); /* as before */
    browse_key(b, NK_KEY_NONE);
    CHECK(!nk_file_browser_choose_kind(b, "map"));
    nk_file_browser_free(b);
}

static void test_save(void)
{
    struct nk_file_browser *b = nk_file_browser_create(NK_FILE_BROWSER_SAVE, "/work", 0);
    CHECK(b != 0);
    if (!b) return;
    nk_file_browser_set_name(b, "new.txt");
    CHECK(browse_click(b, SAVE_X, BOTTOM_Y) == NK_FILE_BROWSER_CHOSEN);
    CHECK(!strcmp(nk_file_browser_path(b), "/work/new.txt"));

    /* the name stays while the user looks for a folder */
    browse_key(b, NK_KEY_DOWN);
    browse_key(b, NK_KEY_ENTER);
    CHECK(!strcmp(b->folder.path, "/work/inner/"));
    CHECK(!strcmp(b->name_text, "new.txt"));
    CHECK(browse_click(b, SAVE_X, BOTTOM_Y) == NK_FILE_BROWSER_CHOSEN);
    CHECK(!strcmp(nk_file_browser_path(b), "/work/inner/new.txt"));

    nk_file_browser_set_name(b, "/nowhere/new.txt");
    CHECK(browse_click(b, SAVE_X, BOTTOM_Y) == NK_FILE_BROWSER_BUSY && b->message[0]);
    nk_file_browser_set_name(b, "new.txt/");
    CHECK(browse_click(b, SAVE_X, BOTTOM_Y) == NK_FILE_BROWSER_BUSY && b->message[0]);

    /* a file that exists: first "Cancel", then "Replace" in the question */
    nk_file_browser_set_name(b, "/work/a.txt");
    CHECK(browse_click(b, SAVE_X, BOTTOM_Y) == NK_FILE_BROWSER_BUSY && b->replacing);
    CHECK(browse_click(b, 280 + 12 + 262, 120 + 10 + 82) == NK_FILE_BROWSER_BUSY);
    CHECK(!b->replacing && !nk_file_browser_path(b)[0]);
    CHECK(browse_click(b, SAVE_X, BOTTOM_Y) == NK_FILE_BROWSER_BUSY && b->replacing);
    CHECK(browse_key(b, NK_KEY_TEXT_RESET_MODE) == NK_FILE_BROWSER_BUSY);
    CHECK(!b->replacing && !nk_file_browser_path(b)[0]);
    CHECK(browse_click(b, SAVE_X, BOTTOM_Y) == NK_FILE_BROWSER_BUSY && b->replacing);
    CHECK(browse_click(b, 280 + 12 + 150, 120 + 10 + 82) == NK_FILE_BROWSER_CHOSEN);
    CHECK(!strcmp(nk_file_browser_path(b), "/work/a.txt"));
    nk_file_browser_free(b);
}
