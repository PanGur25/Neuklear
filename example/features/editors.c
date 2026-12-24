/* The modules zoom_slider, sequencer (with curve_editor), vector_editor and node_editor.
 * Every one has a window of its own; the list opens and closes them. */
#include "setup.h"

#define NK_SEQUENCER_IMPLEMENTATION
#include "../../modules/sequencer/nk_sequencer.h"
#define NK_VECTOR_EDITOR_IMPLEMENTATION
#include "../../modules/vector_editor/nk_vector_editor.h"
#define NK_NODE_EDITOR_IMPLEMENTATION
#include "../../modules/node_editor/nk_node_editor.h"
#define NK_NODE_EDITOR_SETTINGS_IMPLEMENTATION
#include "../../modules/node_editor/nk_node_editor_settings.h"

enum { PICTURE = 256 };

/* ------------------------------------------------------------------- picture */

static struct nk_image picture;

static struct nk_image
make_picture(struct nk_system *window)
{
    static unsigned char pixels[PICTURE * PICTURE * 4];
    int x, y, i;
    for (y = 0; y < PICTURE; ++y) for (x = 0; x < PICTURE; ++x) {
        const double at = (x * 0.35 + y) * 0.12 + sin(x * 0.02) * 2;
        unsigned char *p = &pixels[(y * PICTURE + x) * 4];
        for (i = 0; i < 3; ++i)
            p[i] = (unsigned char)(150 + 105 * sin(at + i * 2.1 + (x ^ y) % 7 * 0.05));
        p[3] = 255;
    }
    return nk_system_add_image(window, pixels, PICTURE, PICTURE);
}

/* The sliders choose which part of the picture is seen. */
static void
show_picture(struct nk_context *ctx)
{
    static struct nk_zoom_slider across, down;
    const float bar = 14;
    int row;
    if (across.end == 0) {
        nk_zoom_slider_init(&across);
        nk_zoom_slider_init(&down);
        across.smallest = down.smallest = 0.02f;
    }
    picture.w = picture.h = PICTURE;
    picture.region[0] = (nk_ushort)(across.begin * PICTURE);
    picture.region[1] = (nk_ushort)(down.begin * PICTURE);
    picture.region[2] = (nk_ushort)MAX((across.end - across.begin) * PICTURE, 1);
    picture.region[3] = (nk_ushort)MAX((down.end - down.begin) * PICTURE, 1);
    for (row = 0; row < 2; ++row) {
        nk_layout_row_template_begin(ctx, row ? bar :
            MAX(nk_window_get_content_region(ctx).h - bar - 20, 60));
        nk_layout_row_template_push_dynamic(ctx);
        nk_layout_row_template_push_static(ctx, bar);
        nk_layout_row_template_end(ctx);
        if (row) {
            nk_zoom_slider_horizontal(ctx, &across);
            nk_spacer(ctx);
        } else {
            nk_image(ctx, picture);
            nk_zoom_slider_vertical(ctx, &down);
        }
    }
}

/* ----------------------------------------------------------------- sequencer */

static struct nk_sequencer sequencer;
static struct nk_sequence_item kinds[5];

static void
sequencer_begin(void)
{
    static const char *const names[] = {"Camera", "Music", "ScreenEffect", "FadeIn", "Animation"};
    struct nk_sequence_item *item;
    struct nk_curve *curve;
    int i;
    for (i = 0; i < 5; ++i) nk_sequence_item_init(&kinds[i], names[i], 0, 20);

    nk_sequencer_init(&sequencer, -100, 1000);
    sequencer.kinds = kinds;
    sequencer.kind_count = 5;
    sequencer.frame = 100;
    nk_sequencer_look_at(&sequencer, 0, 70);

    item = nk_sequencer_add(&sequencer, &kinds[0]);
    item->start = 10;
    item->end = 31;
    item = nk_sequencer_add(&sequencer, &kinds[1]);
    item->start = 20;
    item->end = 31;
    curve = nk_sequence_item_curve(item, "Translation", nk_rgb(230, 40, 40));
    nk_curve_add(curve, nk_vec2(-10, 0));
    nk_curve_add(curve, nk_vec2(20, 0.6f));
    nk_curve_add(curve, nk_vec2(25, 0.2f));
    nk_curve_add(curve, nk_vec2(70, 0.4f));
    curve = nk_sequence_item_curve(item, "Rotation", nk_rgb(40, 220, 40));
    nk_curve_add(curve, nk_vec2(-5, 0.5f));
    nk_curve_add(curve, nk_vec2(33, 0.7f));
    nk_curve_add(curve, nk_vec2(80, 0.2f));
    curve = nk_sequence_item_curve(item, "Scale", nk_rgb(70, 90, 255));
    nk_curve_add(curve, nk_vec2(40, 0));
    nk_curve_add(curve, nk_vec2(60, 0.1f));
    nk_curve_add(curve, nk_vec2(90, 0.8f));
    nk_curve_editor_fit(&item->editor, item->curves, item->curve_count);
    item->open = nk_true;
    item = nk_sequencer_add(&sequencer, &kinds[3]);
    item->start = 12;
    item->end = 61;
    item = nk_sequencer_add(&sequencer, &kinds[2]);
    item->start = 61;
    item->end = 90;
    item = nk_sequencer_add(&sequencer, &kinds[4]);
    item->start = 90;
    item->end = 99;
}

/* -------------------------------------------------------------------- graph */

static struct nk_node_editor graph;

static void
graph_begin(void)
{
    static const char *const inputs[] = {"color", "normal"};
    static const char *const outputs[] = {"result"};
    static const struct nk_color colors[] = {{230, 120, 60, 255}};
    struct nk_node *a, *b, *c;
    nk_node_editor_init(&graph);
    a = nk_node_editor_add(&graph, "Texture", nk_rect(0, 0, 160, 110), 0, 1);
    b = nk_node_editor_add(&graph, "Bumps", nk_rect(0, 170, 160, 110), 0, 1);
    c = nk_node_editor_add(&graph, "Surface", nk_rect(300, 80, 160, 110), 2, 1);
    a->output_names = b->output_names = c->output_names = outputs;
    a->output_colors = colors;
    c->input_names = inputs;
    nk_node_editor_link(&graph, a->id, 0, c->id, 0);
    nk_node_editor_link(&graph, b->id, 0, c->id, 1);
    nk_node_editor_fit(&graph);
}

static void
node_content(struct nk_context *ctx, struct nk_node *node, float zoom, void *userdata)
{
    NK_UNUSED(userdata);
    nk_layout_row_dynamic(ctx, 22 * zoom, 1);
    nk_labelf(ctx, NK_TEXT_LEFT, "in %d, out %d", node->input_count, node->output_count);
}

static void
node_menu(struct nk_context *ctx, struct nk_node_editor *editor, struct nk_vec2 at,
    void *userdata)
{
    NK_UNUSED(userdata);
    if (nk_contextual_item_label(ctx, "New", NK_TEXT_CENTERED))
        nk_node_editor_add(editor, "New", nk_rect(at.x, at.y, 160, 110), 1, 1);
    if (editor->selected && nk_contextual_item_label(ctx, "Remove", NK_TEXT_CENTERED))
        nk_node_editor_remove(editor, editor->selected->id);
}

/* ------------------------------------------------------------------ windows */

static const nk_flags window_flags = NK_WINDOW_BORDER | NK_WINDOW_TITLE | NK_WINDOW_MOVABLE |
    NK_WINDOW_SCALABLE | NK_WINDOW_CLOSABLE;

/* The height that is left in the window below "used" pixels. */
static float
rest_of_height(struct nk_context *ctx, float used)
{
    return MAX(nk_window_get_content_region(ctx).h - used, 100);
}

static void
zoom_slider_window(struct nk_context *ctx)
{
    if (nk_begin(ctx, "Zoom Slider", nk_rect(20, 200, 400, 340),
        window_flags | (nk_flags)NK_WINDOW_NO_SCROLLBAR))
        show_picture(ctx);
    nk_end(ctx);
}

static void
sequencer_window(struct nk_context *ctx)
{
    if (nk_begin(ctx, "Sequencer", nk_rect(240, 20, 700, 480),
        window_flags | (nk_flags)NK_WINDOW_NO_SCROLLBAR)) {
        nk_sequencer_frames(ctx, &sequencer);
        nk_layout_row_dynamic(ctx, rest_of_height(ctx, 45), 1);
        nk_sequencer_show(ctx, "sequencer", &sequencer);
    }
    nk_end(ctx);
}

static void
vector_editor_window(struct nk_context *ctx)
{
    static struct nk_vector_editor editor;
    if (!editor.zoom) {
        nk_vector_editor_init(&editor);
        nk_vector_editor_seed(&editor);
    }
    if (nk_begin(ctx, "Vector Editor", nk_rect(440, 200, 700, 560), window_flags)) {
        nk_vector_editor_tools(ctx, &editor);
        nk_layout_row_dynamic(ctx, 300, 1);
        nk_vector_editor_canvas(ctx, &editor);
        nk_vector_editor_status(ctx, &editor);
    }
    nk_end(ctx);
}

static void
graph_window(struct nk_context *ctx)
{
    struct nk_node_program program;
    program.content = node_content;
    program.menu = node_menu;
    program.userdata = 0;
    if (nk_begin(ctx, "Graph Editor", nk_rect(620, 60, 560, 560),
        window_flags | (nk_flags)NK_WINDOW_NO_SCROLLBAR)) {
        nk_layout_row_dynamic(ctx, 26, 1);
        if (nk_button_label(ctx, "Fit all nodes")) nk_node_editor_fit(&graph);
        nk_layout_row_dynamic(ctx, rest_of_height(ctx, 45), 1);
        if (nk_group_begin(ctx, "graph", NK_WINDOW_NO_SCROLLBAR)) {
            nk_node_editor_show(ctx, &graph, &program);
            nk_group_end(ctx);
        }
    }
    nk_end(ctx);
}

static void
graph_settings_window(struct nk_context *ctx)
{
    if (nk_begin(ctx, "Graph Editor Settings", nk_rect(240, 40, 580, 720), window_flags))
        nk_node_editor_settings(ctx, &graph);
    nk_end(ctx);
}

struct entry {
    const char *title;
    void (*show)(struct nk_context*);
    nk_bool open;
};
static struct entry entries[] = {
    {"Zoom Slider", zoom_slider_window, nk_false},
    {"Sequencer", sequencer_window, nk_false},
    {"Vector Editor", vector_editor_window, nk_false},
    {"Graph Editor", graph_window, nk_false},
    {"Graph Editor Settings", graph_settings_window, nk_false}
};

static void
show_windows(struct nk_context *ctx)
{
    int i;
    if (nk_begin(ctx, "Modules", nk_rect(20, 20, 200, 175), NK_WINDOW_BORDER |
        NK_WINDOW_TITLE | NK_WINDOW_MOVABLE | NK_WINDOW_NO_SCROLLBAR)) {
        nk_layout_row_dynamic(ctx, 22, 1);
        for (i = 0; i < (int)LEN(entries); ++i)
            if (nk_checkbox_label(ctx, entries[i].title, &entries[i].open) && entries[i].open) {
                nk_window_show(ctx, entries[i].title, NK_SHOWN);
                nk_window_set_focus(ctx, entries[i].title);
            }
    }
    nk_end(ctx);
    for (i = 0; i < (int)LEN(entries); ++i) {
        if (!entries[i].open) continue;
        entries[i].show(ctx);
        /* the cross in its title */
        if (nk_window_is_hidden(ctx, entries[i].title)) entries[i].open = nk_false;
    }
}

int
main(int argc, char *argv[])
{
    struct nk_system *window = window_open("Editors");
    font_from_arguments(window, argc, argv);
    picture = make_picture(window);
    sequencer_begin();
    graph_begin();
    while (nk_system_begin_frame(window)) {
        show_windows(nk_system_context(window));
        nk_system_end_frame(window, nk_rgb(20, 20, 20));
    }
    nk_system_close(window);
    return EXIT_SUCCESS;
}
