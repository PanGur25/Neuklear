/*
 * Tests of the control without a mouse: every element keeps its number, the focus
 * moves with Tab, arrows and a gamepad, and a hotkey acts where the focus is.
 *
 *     cl /Zi /fsanitize=address debug\test_focus.c
 *     cc -g -fsanitize=address,undefined debug/test_focus.c -lm
 */
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_IMPLEMENTATION
#include "../neuklear.h"

static int failures, checks;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #e); } } while (0)

static struct nk_context context, *const ctx = &context;
static struct nk_user_font font;

static float
text_width(nk_handle handle, float height, const char *text, int length)
{
    (void)handle; (void)height; (void)text;
    return 7.0f * (float)length;
}

/* Which element has the focus, by the name the test gives it. */
static char focused[32];

static void
note(const char *name)
{
    if (nk_widget_has_focus(ctx)) strcpy(focused, name);
}

typedef void (*interface)(void);
static interface shown;

static void
frame(void)
{
    focused[0] = 0;
    shown();
    nk_clear(ctx);
}

static void
start(interface what)
{
    CHECK(nk_init_default(ctx, &font));
    shown = what;
    frame();
}

/* A key goes down in one frame and up in the next. The focus moves at the end of a
 * frame, so there is one more. */
static void
press(enum nk_keys key, nk_bool shift)
{
    int step;
    for (step = 0; step < 3; ++step) {
        nk_input_begin(ctx);
        if (shift) nk_input_key(ctx, NK_KEY_SHIFT, step == 0);
        if (step < 2) nk_input_key(ctx, key, step == 0);
        nk_input_end(ctx);
        frame();
    }
}

static void
press_pad(enum nk_pads button)
{
    int step;
    for (step = 0; step < 3; ++step) {
        nk_input_begin(ctx);
        nk_input_pad(ctx, button, step == 0);
        nk_input_end(ctx);
        frame();
    }
}

static void
type(const char *text)
{
    nk_input_begin(ctx);
    for (; *text; ++text) nk_input_char(ctx, *text);
    nk_input_end(ctx);
    frame();
}

static void
click(struct nk_rect at)
{
    const int x = (int)(at.x + at.w / 2), y = (int)(at.y + at.h / 2);
    int step;
    for (step = 0; step < 4; ++step) {
        nk_input_begin(ctx);
        nk_input_motion(ctx, x, y);
        if (step == 1 || step == 2)
            nk_input_button(ctx, NK_BUTTON_LEFT, x, y, step == 1);
        nk_input_end(ctx);
        frame();
    }
}

#define EXPECT(name) do { ++checks; if (strcmp(focused, name)) { ++failures; \
    printf("  FAILED %s:%d: focus is on \"%s\", not \"%s\"\n", __FILE__, \
        __LINE__, focused, name); } } while (0)

/* ---------------------------------------------------------- one of a kind */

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

/* ---------------------------------------------------------------- numbers */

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

/* ------------------------------------------------- groups and scrolling */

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

/* ------------------------------------------------- windows and hotkeys */

static int saved_in[3];
static char field[16];

static void
two_windows(void)
{
    int i;
    for (i = 0; i < 2; ++i) {
        const char *name = i ? "Second" : "First";
        if (nk_begin(ctx, name, nk_rect((float)i * 200, 0, 190, 200), NK_WINDOW_TITLE)) {
            nk_layout_row_dynamic(ctx, 25, 1);
            if (i) nk_edit_string_zero_terminated(ctx, NK_EDIT_FIELD, field, 16, 0);
            if (i) note("field");
            nk_button_label(ctx, "Button");
            note(name);
            if (nk_hotkey(ctx, NK_MOD_CTRL, NK_SCAN_S)) ++saved_in[i];
            if (i && nk_hotkey(ctx, NK_MOD_NONE, NK_SCAN_Q)) saved_in[i] += 10;
        }
        nk_end(ctx);
    }
    if (nk_hotkey(ctx, NK_MOD_CTRL, NK_SCAN_S)) ++saved_in[2];
    if (nk_hotkey(ctx, NK_MOD_CTRL, NK_SCAN_O)) saved_in[2] += 100;
}

static void
press_scan(enum nk_scans key, nk_bool ctrl)
{
    int step;
    for (step = 0; step < 2; ++step) {
        nk_input_begin(ctx);
        if (ctrl) nk_input_key(ctx, NK_KEY_CTRL, step == 0);
        nk_input_scan(ctx, key, step == 0);
        nk_input_end(ctx);
        frame();
    }
}

static void
test_hotkeys(void)
{
    struct nk_rect place;
    printf("hotkeys\n");
    start(two_windows);
    nk_window_set_focus(ctx, "First");
    frame();
    frame();
    press_scan(NK_SCAN_S, nk_true);
    CHECK(saved_in[0] == 1 && saved_in[1] == 0 && saved_in[2] == 0);
    press_scan(NK_SCAN_S, nk_false); /* without Ctrl */
    CHECK(saved_in[0] == 1);
    press_scan(NK_SCAN_O, nk_true); /* nobody else has it */
    CHECK(saved_in[2] == 100);

    /* Ctrl+Tab leads into the other window */
    nk_input_begin(ctx);
    nk_input_key(ctx, NK_KEY_CTRL, nk_true);
    nk_input_key(ctx, NK_KEY_TAB, nk_true);
    nk_input_end(ctx);
    frame();
    nk_input_begin(ctx);
    nk_input_key(ctx, NK_KEY_CTRL, nk_false);
    nk_input_key(ctx, NK_KEY_TAB, nk_false);
    nk_input_end(ctx);
    frame();
    CHECK(!strcmp(ctx->active->name_string, "Second"));
    EXPECT("field");
    CHECK(!nk_wants_text_input(ctx));
    press_scan(NK_SCAN_S, nk_true);
    CHECK(saved_in[0] == 1 && saved_in[1] == 1 && saved_in[2] == 100);
    press_scan(NK_SCAN_Q, nk_false);
    CHECK(saved_in[1] == 11);

    /* on a French keyboard Q is where A is on a US one */
    nk_input_scan_letter(ctx, NK_SCAN_A, NK_SCAN_Q);
    press_scan(NK_SCAN_A, nk_false);
    CHECK(saved_in[1] == 21);

    /* a letter that is being typed is no hotkey */
    place = nk_rect(210, 30, 100, 25);
    click(place);
    CHECK(nk_wants_text_input(ctx));
    press_scan(NK_SCAN_A, nk_false);
    CHECK(saved_in[1] == 21);
    press_scan(NK_SCAN_S, nk_true);
    CHECK(saved_in[1] == 22);
    nk_free(ctx);
}

/* ----------------------------------------------------------------- title */

static nk_flags titled_flags;
static nk_bool popup_open;

static nk_bool
is_there(const char *name)
{
    const struct nk_window *win;
    for (win = ctx->begin; win; win = win->next)
        if (!strcmp(win->name_string, name)) return nk_true;
    return nk_false;
}

static void
titled_windows(void)
{
    const nk_flags both = NK_WINDOW_TITLE|NK_WINDOW_CLOSABLE|NK_WINDOW_MINIMIZABLE;
    int i;
    if (nk_begin(ctx, "Titled", nk_rect(0, 0, 300, 200), both|titled_flags)) {
        nk_layout_row_dynamic(ctx, 25, 1);
        for (i = 0; i < 12; ++i) {
            char name[16];
            sprintf(name, "row %d", i);
            if (nk_button_label(ctx, name)) popup_open = nk_true;
            note(name);
        }
        if (popup_open) {
            if (nk_popup_begin(ctx, NK_POPUP_STATIC, "Popup", NK_WINDOW_TITLE|
                NK_WINDOW_CLOSABLE, nk_rect(20, 20, 200, 100))) {
                nk_layout_row_dynamic(ctx, 25, 1);
                nk_button_label(ctx, "Inside");
                note("inside");
                nk_popup_end(ctx);
            } else popup_open = nk_false;
        }
    }
    nk_end(ctx);
    if (nk_begin(ctx, "Other", nk_rect(400, 0, 100, 100), 0)) {
        nk_layout_row_dynamic(ctx, 25, 1);
        nk_button_label(ctx, "Other");
        note("other window");
    }
    nk_end(ctx);
}

static void
test_title(void)
{
    const struct nk_window *other;
    int i;
    printf("title\n");
    titled_flags = 0;
    start(titled_windows);
    nk_window_set_focus(ctx, "Titled");
    frame();
    press(NK_KEY_TAB, nk_false);
    EXPECT("row 0"); /* not a button of the title */
    press(NK_KEY_UP, nk_false);
    EXPECT("");
    press(NK_KEY_ENTER, nk_false);
    CHECK(nk_window_is_collapsed(ctx, "Titled"));
    for (i = 0; i < 5; ++i) frame();
    press(NK_KEY_ENTER, nk_false); /* the button is still there */
    CHECK(!nk_window_is_collapsed(ctx, "Titled"));
    press(NK_KEY_DOWN, nk_false);
    EXPECT("row 0");

    /* what lies above is scrolled into view before the title has its turn */
    for (i = 0; i < 11; ++i) press(NK_KEY_DOWN, nk_false);
    EXPECT("row 11");
    for (i = 0; i < 11; ++i) press(NK_KEY_UP, nk_false);
    EXPECT("row 0");

    /* the popup is closed with its own button */
    press(NK_KEY_ENTER, nk_false);
    CHECK(popup_open);
    EXPECT("inside");
    press(NK_KEY_TAB, nk_false);
    EXPECT("");
    press(NK_KEY_ENTER, nk_false);
    CHECK(!popup_open && is_there("Titled"));
    EXPECT("row 0");

    press(NK_KEY_TAB, nk_true); /* backwards: closing comes last */
    press(NK_KEY_ENTER, nk_false);
    CHECK(nk_window_is_hidden(ctx, "Titled"));
    CHECK(is_there("Other"));
    press(NK_KEY_TAB, nk_false);
    EXPECT("other window");
    nk_free(ctx);

    /* in the background it is active without being the last one */
    titled_flags = NK_WINDOW_BACKGROUND;
    start(titled_windows);
    press_pad(NK_PAD_RIGHT_SHOULDER); /* the next window */
    CHECK(ctx->active == nk_window_find(ctx, "Titled"));
    other = nk_window_find(ctx, "Other");
    CHECK(ctx->end == other);
    press(NK_KEY_TAB, nk_true);
    press(NK_KEY_ENTER, nk_false);
    CHECK(is_there("Titled") && nk_window_is_hidden(ctx, "Titled"));
    CHECK(nk_window_find(ctx, "Other") == other); /* not a new one */
    press(NK_KEY_TAB, nk_false);
    EXPECT("other window");
    nk_free(ctx);
}

/* ----------------------------------------------------- color, own widgets */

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

/* ------------------------------------------------------------------ mouse */

static void
move_mouse(int x, int y, nk_bool down)
{
    nk_input_begin(ctx);
    nk_input_motion(ctx, x, y);
    if (ctx->input.mouse.buttons[NK_BUTTON_LEFT].down != down)
        nk_input_button(ctx, NK_BUTTON_LEFT, x, y, down);
    nk_input_end(ctx);
    frame();
}

static void
test_mouse(void)
{
    printf("mouse\n");
    start(all_kinds);
    move_mouse(500, 100, nk_false);
    CHECK(!nk_wants_mouse(ctx));
    move_mouse(500, 100, nk_true); /* a camera turns ... */
    move_mouse(100, 100, nk_true); /* ... and goes on over the window */
    CHECK(!nk_wants_mouse(ctx));
    move_mouse(100, 100, nk_false);
    move_mouse(100, 100, nk_false);
    CHECK(nk_wants_mouse(ctx));
    move_mouse(100, 100, nk_true); /* and the other way round */
    move_mouse(500, 100, nk_true);
    CHECK(nk_wants_mouse(ctx));
    move_mouse(500, 100, nk_false);
    move_mouse(500, 100, nk_false);
    CHECK(!nk_wants_mouse(ctx));
    nk_free(ctx);
}

/* Tab to an element that is no field, then a number is dragged with the mouse: it
 * was opened for typing instead. */
static struct nk_rect number_place;
static void
button_and_number(void)
{
    if (nk_begin(ctx, "Two", nk_rect(0, 0, 300, 200), 0)) {
        nk_layout_row_dynamic(ctx, 25, 1);
        nk_button_label(ctx, "Button");
        note("button");
        number_place = nk_widget_bounds(ctx);
        nk_property_int(ctx, "Number", 0, &number, 100, 5, 1);
        note("number");
    }
    nk_end(ctx);
}
static void
test_drag_after_tab(void)
{
    int step;
    start(button_and_number);
    number = 10;
    press(NK_KEY_TAB, nk_false);
    EXPECT("button");
    for (step = 0; step < 5; ++step) { /* there, down, two steps to the right, up */
        const int x = (int)number_place.x + 60 + (step < 2 ? 0 : step == 2 ? 10 : 20);
        const int y = (int)(number_place.y + number_place.h / 2);
        nk_input_begin(ctx);
        nk_input_motion(ctx, x, y);
        nk_input_button(ctx, NK_BUTTON_LEFT, x, y, step >= 1 && step <= 3);
        nk_input_end(ctx);
        frame();
    }
    CHECK(number == 30);
    nk_free(ctx);
}

/* Escape: one press does one thing, from the top to the bottom. */
static nk_flags main_flags;
static nk_bool question_open, about_open, tool_open;
static int cancelled_main, cancelled_tool, cancelled_outside;
static struct nk_rect tool_place;

static void
layers(void)
{
    static const char *const items[] = {"One", "Two"};
    list_open = nk_false;
    if (nk_begin(ctx, "Main", nk_rect(0, 0, 300, 400), main_flags)) {
        /* asked before everything else is built: that must not matter */
        if (nk_cancel(ctx)) ++cancelled_main;
        nk_layout_row_dynamic(ctx, 25, 1);
        text_place = nk_widget_bounds(ctx);
        nk_edit_string_zero_terminated(ctx, NK_EDIT_FIELD, text, sizeof(text), 0);
        number_place = nk_widget_bounds(ctx);
        nk_property_int(ctx, "Number", 0, &number, 100, 5, 1);
        chosen = nk_combo(ctx, items, 2, chosen, 25, nk_vec2(200, 200));
        list_open = ctx->current->popup.win != 0;
        if (question_open) {
            if (nk_popup_begin(ctx, NK_POPUP_STATIC, "Question", 0, nk_rect(10, 50, 200, 150))) {
                nk_layout_row_dynamic(ctx, 25, 1);
                nk_edit_string_zero_terminated(ctx, NK_EDIT_FIELD, text, sizeof(text), 0);
                if (nk_cancel(ctx)) {
                    question_open = nk_false;
                    nk_popup_close(ctx);
                }
                nk_popup_end(ctx);
            } else question_open = nk_false;
        } else if (about_open) {
            if (nk_popup_begin(ctx, NK_POPUP_STATIC, "About", NK_WINDOW_CLOSABLE |
                (main_flags & NK_WINDOW_NO_CANCEL), nk_rect(10, 50, 200, 150)))
                nk_popup_end(ctx);
            else about_open = nk_false;
        }
    }
    nk_end(ctx);
    if (tool_open) {
        if (nk_begin(ctx, "Tool", nk_rect(350, 0, 200, 200), NK_WINDOW_CLOSABLE)) {
            nk_layout_row_dynamic(ctx, 25, 1);
            tool_place = nk_widget_bounds(ctx);
            nk_label(ctx, "tool", NK_TEXT_LEFT);
            if (nk_cancel(ctx)) ++cancelled_tool;
        } else tool_open = nk_false;
        nk_end(ctx);
    }
    if (nk_cancel(ctx)) ++cancelled_outside;
}

static void
escape(int count)
{
    while (count-- > 0) press(NK_KEY_TEXT_RESET_MODE, nk_false);
}

static void
test_cancel(void)
{
    printf("cancel\n");
    text[0] = 0;
    main_flags = 0;
    start(layers);
    /* a field that the mouse has chosen */
    click(text_place);
    CHECK(nk_wants_text_input(ctx) && !nk_focus_is_shown(ctx));
    type("ab");
    escape(1);
    CHECK(!nk_wants_text_input(ctx) && !cancelled_main && !strcmp(text, "ab"));
    escape(1);
    CHECK(cancelled_main == 1);

    /* a key that repeats while it is held counts once */
    nk_input_begin(ctx);
    nk_input_key(ctx, NK_KEY_TEXT_RESET_MODE, nk_true);
    nk_input_scan(ctx, NK_SCAN_ESCAPE, nk_true);
    nk_input_end(ctx);
    frame(); frame(); frame();
    nk_input_begin(ctx);
    nk_input_key(ctx, NK_KEY_TEXT_RESET_MODE, nk_false);
    nk_input_scan(ctx, NK_SCAN_ESCAPE, nk_false);
    nk_input_end(ctx);
    frame();
    CHECK(cancelled_main == 2);

    /* a list */
    press(NK_KEY_TAB, nk_true);
    press(NK_KEY_ENTER, nk_false);
    CHECK(list_open);
    escape(1);
    CHECK(!list_open && cancelled_main == 2);
    press_pad(NK_PAD_EAST);
    CHECK(cancelled_main == 3);

    /* a question with a field in it: field, question, window */
    question_open = nk_true;
    frame();
    press(NK_KEY_TAB, nk_false);
    CHECK(nk_wants_text_input(ctx));
    escape(1);
    CHECK(question_open && !nk_wants_text_input(ctx));
    escape(1);
    CHECK(!question_open && cancelled_main == 3);
    escape(1);
    CHECK(cancelled_main == 4);

    /* the button in a title */
    about_open = nk_true;
    frame();
    escape(1);
    CHECK(!about_open && cancelled_main == 4);

    /* only the window with the focus */
    tool_open = nk_true;
    frame(); frame();
    click(tool_place);
    escape(1);
    CHECK(cancelled_tool == 1 && cancelled_main == 4 && tool_open);
    nk_window_set_focus(ctx, "Main");
    escape(1);
    CHECK(cancelled_tool == 1 && cancelled_main == 5 && !cancelled_outside);

    /* the program does not want it for this window */
    tool_open = nk_false;
    main_flags = NK_WINDOW_NO_CANCEL;
    frame();
    escape(1);
    CHECK(cancelled_main == 5 && cancelled_outside == 1);
    about_open = nk_true;
    frame();
    escape(2);
    CHECK(about_open && cancelled_outside == 1);
    click(nk_rect(280, 380, 4, 4));
    about_open = nk_false;
    frame(); frame();
    click(text_place);
    escape(1);
    CHECK(!nk_wants_text_input(ctx) && cancelled_outside == 1);
    main_flags = 0; /* and again */
    frame();
    escape(1);
    CHECK(cancelled_main == 6);

    /* control without a mouse is off */
    nk_focus_enable(ctx, nk_false);
    escape(1);
    CHECK(cancelled_main == 6);
    nk_free(ctx);
}

int main(void)
{
    font.height = 13;
    font.width = text_width;
    test_tab();
    test_elements();
    test_lists();
    test_numbers();
    test_changing_numbers();
    test_scrolling();
    test_list();
    test_hotkeys();
    test_title();
    test_color();
    test_gamepad();
    test_menus();
    test_mouse();
    test_drag_after_tab();
    test_cancel();
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
