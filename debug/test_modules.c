/*
 * Tests of the folder "modules" without a window. The functions for files are
 * written here, on a small tree in memory: a program with a window layer of its own
 * connects the modules in the same way.
 *
 *     cl debug\test_modules.c
 *     cc debug/test_modules.c -lm
 */
#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_IMPLEMENTATION
#include "../neuklear.h"
#include "../src/system/neuklear_system.h" /* only the declarations */

#define NK_FILE_BROWSER_IMPLEMENTATION
#include "../modules/file_browser/nk_file_browser.h"
#define NK_NODE_EDITOR_IMPLEMENTATION
#include "../modules/node_editor/nk_node_editor.h"
#define NK_TEXT_EDITOR_IMPLEMENTATION
#include "../modules/text_editor/nk_text_editor.h"
#define NK_STYLE_EDITOR_IMPLEMENTATION
#include "../modules/style_editor/nk_style_editor.h"
#define NK_STYLE_FILES_IMPLEMENTATION
#include "../modules/style_editor/nk_style_files.h"
#include "../example/common/style_configurator.c"

static int failures, checks;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #e); } } while (0)

/* ------------------------------------------------------------ files in memory */

struct thing {
    char path[128];
    char *text; /* 0 for a folder */
    nk_size size;
};
static struct thing things[128];
static int thing_count;

static struct thing *thing_find(const char *path)
{
    char clean[128];
    size_t length = strlen(path);
    int i;
    if (length >= sizeof(clean)) return 0;
    strcpy(clean, path);
    if (length > 1 && clean[length - 1] == '/') clean[length - 1] = 0;
    for (i = 0; i < thing_count; ++i)
        if (!strcmp(things[i].path, clean)) return &things[i];
    return 0;
}
NK_API int nk_system_write_file(const char *path, const void *data, nk_size size)
{
    struct thing *t = thing_find(path);
    if (!t) { t = &things[thing_count++]; strcpy(t->path, path); }
    free(t->text);
    t->text = (char*)malloc(size + 1);
    memcpy(t->text, data, size);
    t->text[size] = 0;
    t->size = size;
    return 1;
}
NK_API void *nk_system_read_file(const char *path, nk_size *size)
{
    const struct thing *t = thing_find(path);
    char *copy;
    if (!t || !t->text) return 0;
    copy = (char*)malloc(t->size + 1);
    memcpy(copy, t->text, t->size + 1);
    if (size) *size = t->size;
    return copy;
}
NK_API void nk_system_free(void *p) { free(p); }
NK_API char *nk_system_beside(const char *name)
{
    char *path = (char*)malloc(strlen(name) + 6);
    sprintf(path, "/app/%s", name);
    return path;
}
NK_API int nk_system_make_folder(const char *path)
{
    if (thing_find(path)) return 0;
    strcpy(things[thing_count++].path, path);
    return 1;
}
NK_API int nk_system_file_info(const char *path, struct nk_system_file *info)
{
    const struct thing *t = thing_find(path);
    memset(info, 0, sizeof(*info));
    if (!t) return 0;
    info->is_folder = !t->text;
    info->size = (double)t->size;
    return 1;
}
static char *list(const char *folder, const char *ending, int folders)
{
    char *names = (char*)calloc(1, 4096), *to = names;
    size_t length = strlen(folder);
    int i;
    if (!thing_find(folder)) { free(names); return 0; }
    if (folder[length - 1] == '/') --length;
    for (i = 0; i < thing_count; ++i) {
        const char *name = things[i].path + length + 1;
        if (strlen(things[i].path) <= length + 1 ||
            strncmp(things[i].path, folder, length) || things[i].path[length] != '/' ||
            strchr(name, '/') || (!things[i].text) != folders) continue;
        if (ending && (strlen(name) <= strlen(ending) ||
            strcmp(name + strlen(name) - strlen(ending), ending))) continue;
        strcpy(to, name);
        to += strlen(name) + 1;
    }
    return names;
}
NK_API char *nk_system_list_files(const char *folder, const char *ending)
{ return list(folder, ending, 0); }
NK_API char *nk_system_list_folders(const char *folder) { return list(folder, 0, 1); }
NK_API char *nk_system_list_drives(void) { return (char*)calloc(1, 2); }

/* ------------------------------------------------------------------- one frame */

static struct nk_context ctx;
static struct nk_user_font font;
static float width(nk_handle handle, float height, const char *s, int len)
{
    NK_UNUSED(handle); NK_UNUSED(height); NK_UNUSED(s);
    return (float)len * 7;
}
static void input(int x, int y, int down, enum nk_keys key)
{
    static nk_bool was[NK_KEY_MAX];
    nk_input_begin(&ctx);
    nk_input_motion(&ctx, x, y);
    nk_input_button(&ctx, NK_BUTTON_LEFT, x, y, down);
    if (key != NK_KEY_NONE) nk_input_key(&ctx, key, was[key] = !was[key]);
    nk_input_end(&ctx);
}

/* ---------------------------------------------------------------- file browser */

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

/* ----------------------------------------------------------------- node editor */

static int nodes_filled;
static void fill_node(struct nk_context *c, struct nk_node *node, float zoom, void *userdata)
{
    CHECK(userdata == (void*)&nodes_filled);
    nk_layout_row_dynamic(c, 25 * zoom, 1);
    nk_label(c, node->title, NK_TEXT_LEFT);
    ++nodes_filled;
}
static void show_nodes(struct nk_node_editor *e, const struct nk_node_program *program)
{
    static struct nk_style before;
    input(890, 590, 0, NK_KEY_NONE);
    before = ctx.style;
    if (nk_begin(&ctx, "Nodes", nk_rect(0, 0, 900, 600), NK_WINDOW_NO_SCROLLBAR))
        nk_node_editor_show(&ctx, e, program);
    CHECK(!memcmp(&before, &ctx.style, sizeof(before)));
    nk_end(&ctx);
    nk_clear(&ctx);
}
static struct nk_vec2 menu_at;
static void node_menu(struct nk_context *c, struct nk_node_editor *e, struct nk_vec2 at,
    void *userdata)
{
    NK_UNUSED(userdata);
    if (!nk_contextual_item_label(c, "New", NK_TEXT_CENTERED)) return;
    menu_at = at;
    nk_node_editor_add(e, "New", nk_rect(at.x, at.y, 100, 80), 1, 1);
}
/* The right button opens the menu, the left one takes its first line. */
static void test_node_menu(void)
{
    static struct nk_node_editor e;
    struct nk_node_program program = {0, node_menu, 0};
    int i;
    nk_node_editor_init(&e);
    e.zoom = 0.5f;
    e.scrolling = nk_vec2(30, 40);
    for (i = 0; i < 12; ++i) {
        const int x = i < 6 ? 400 : 440, y = i < 6 ? 300 : 316;
        nk_input_begin(&ctx);
        nk_input_motion(&ctx, x, y);
        nk_input_button(&ctx, NK_BUTTON_RIGHT, x, y, i == 2);
        nk_input_button(&ctx, NK_BUTTON_LEFT, x, y, i == 8);
        nk_input_end(&ctx);
        if (nk_begin(&ctx, "Nodes", nk_rect(0, 0, 900, 600), NK_WINDOW_NO_SCROLLBAR))
            nk_node_editor_show(&ctx, &e, &program);
        nk_end(&ctx);
        nk_clear(&ctx);
    }
    CHECK(e.node_count == 1);
    /* the place in the window without its padding, then zoom and scrolling */
    CHECK(menu_at.x == (400 - ctx.style.window.padding.x) * 2 + 30);
    CHECK(menu_at.y > 300 * 2 && menu_at.y <= 300 * 2 + 40);
}
/* With the middle button held, a node and the grid follow the mouse. */
static void drag_view(struct nk_node_editor *e, int x, int y, nk_bool down)
{
    nk_input_begin(&ctx);
    nk_input_motion(&ctx, x, y);
    nk_input_button(&ctx, NK_BUTTON_MIDDLE, x, y, down);
    nk_input_end(&ctx);
    if (nk_begin(&ctx, "Nodes", nk_rect(0, 0, 900, 600), NK_WINDOW_NO_SCROLLBAR))
        nk_node_editor_show(&ctx, e, 0);
    nk_end(&ctx);
    nk_clear(&ctx);
}
static void test_node_view(void)
{
    static const float zooms[] = {1, 0.5f, 2};
    int i;
    for (i = 0; i < 3; ++i) {
        static struct nk_node_editor e;
        const struct nk_node *node;
        struct nk_vec2 before;
        nk_node_editor_init(&e);
        e.zoom = zooms[i];
        node = nk_node_editor_add(&e, "A", nk_rect(300, 200, 100, 80), 0, 0);
        drag_view(&e, 200, 200, nk_false);
        drag_view(&e, 200, 200, nk_true);
        before = nk_vec2((node->bounds.x - e.scrolling.x) * e.zoom,
            (node->bounds.y - e.scrolling.y) * e.zoom);
        drag_view(&e, 260, 170, nk_true);
        drag_view(&e, 240, 220, nk_true);
        drag_view(&e, 240, 220, nk_false);
        CHECK(NK_ABS((node->bounds.x - e.scrolling.x) * e.zoom - before.x - 40) < 0.01f);
        CHECK(NK_ABS((node->bounds.y - e.scrolling.y) * e.zoom - before.y - 20) < 0.01f);
    }
}
static void test_nodes(void)
{
    static struct nk_node_editor e, other;
    struct nk_node_program program;
    struct nk_node *a, *b, *c;
    int i, id;
    program.content = fill_node;
    program.menu = 0;
    program.userdata = &nodes_filled;
    nk_node_editor_init(&e);
    nk_node_editor_init(&other);
    show_nodes(&e, 0); /* nothing inside, nothing from the program */
    a = nk_node_editor_add(&e, "A", nk_rect(10, 10, 180, 100), 0, 1);
    b = nk_node_editor_add(&e, "a title that is much longer than the place for it",
        nk_rect(300, 10, 180, 100), 2, 1);
    c = nk_node_editor_add(&e, "C", nk_rect(600, 10, 180, 100), 1, 0);
    CHECK(a && b && c && a->id && a->id != b->id && b->id != c->id);
    CHECK(strlen(b->title) == sizeof(b->title) - 1);
    CHECK(nk_node_editor_link(&e, a->id, 0, b->id, 0));
    CHECK(nk_node_editor_link(&e, a->id, 0, b->id, 1));
    CHECK(nk_node_editor_link(&e, b->id, 0, c->id, 0));
    CHECK(!nk_node_editor_link(&e, a->id, 1, b->id, 0)); /* no such slot */
    CHECK(!nk_node_editor_link(&e, a->id, 0, b->id, 2));
    CHECK(!nk_node_editor_link(&e, 77, 0, b->id, 0));
    CHECK(e.link_count == 3);
    CHECK(nk_node_editor_link(&e, a->id, 0, c->id, 0)); /* takes the place */
    CHECK(e.link_count == 3);
    nk_node_editor_unlink(&e, b->id, 1);
    nk_node_editor_unlink(&e, b->id, 1);
    CHECK(e.link_count == 2);

    nk_node_editor_add(&other, "Other", nk_rect(10, 10, 100, 100), 1, 1);
    e.zoom = 0.5f;
    show_nodes(&e, &program);
    CHECK(nodes_filled == 3);
    show_nodes(&other, &program);
    CHECK(nodes_filled == 4);

    id = a->id;
    e.selected = a;
    nk_node_editor_remove(&e, id);
    CHECK(e.node_count == 2 && e.link_count == 0 && !e.selected);
    CHECK(!nk_node_editor_find(&e, id) && nk_node_editor_find(&e, b->id) == b);
    show_nodes(&e, &program);
    for (i = 0; nk_node_editor_add(&e, "", nk_rect(0, 0, 50, 50), 0, 0); ++i);
    CHECK(e.node_count == NK_NODE_EDITOR_NODES && i == NK_NODE_EDITOR_NODES - 2);
    while (e.begin) nk_node_editor_remove(&e, e.begin->id);
    CHECK(!e.end && !e.node_count);
    show_nodes(&e, &program);
}

/* ----------------------------------------------------------------- text editor */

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

/* ---------------------------------------------------------------- style editor */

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

int main(void)
{
    font.height = 13;
    font.width = width;
    nk_init_default(&ctx, &font);
    nk_system_make_folder("/");
    nk_system_make_folder("/app");
    nk_system_make_folder("/work");
    nk_system_make_folder("/work/inner");
    nk_system_write_file("/work/a.txt", "a", 1);
    nk_system_write_file("/work/b.txt", "b", 1);
    test_open();
    test_browser_focus();
    test_save();
    test_kinds();
    test_nodes();
    test_node_menu();
    test_node_view();
    test_text();
    test_styles();
    test_style_sheet();
    test_module_looks();
    test_configurator();
    while (thing_count) free(things[--thing_count].text);
    nk_free(&ctx);
    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
