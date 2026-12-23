/* A window with modules/node_editor: every node has a color to change. */
#define NK_NODE_EDITOR_IMPLEMENTATION
#include "../../modules/node_editor/nk_node_editor.h"

struct node_demo {
    int initialized;
    struct nk_node_editor editor;
    struct nk_color colors[NK_NODE_EDITOR_NODES];
};
static struct node_demo node_demo;

static struct nk_node*
node_demo_add(struct node_demo *demo, const char *title, struct nk_rect bounds,
    struct nk_color color, int inputs, int outputs)
{
    struct nk_node *node = nk_node_editor_add(&demo->editor, title, bounds, inputs, outputs);
    struct nk_color *own;
    if (!node) return 0;
    /* a node keeps its place in the editor, so the color can lie at the same one */
    own = &demo->colors[node - demo->editor.nodes];
    *own = color;
    node->userdata = nk_handle_ptr(own);
    return node;
}

static void
node_demo_init(struct node_demo *demo)
{
    const struct nk_node *a, *b, *c;
    nk_node_editor_init(&demo->editor);
    a = node_demo_add(demo, "Source", nk_rect(40, 10, 180, 220), nk_rgb(255, 0, 0), 0, 1);
    b = node_demo_add(demo, "Source", nk_rect(40, 260, 180, 220), nk_rgb(0, 255, 0), 0, 1);
    c = node_demo_add(demo, "Combine", nk_rect(400, 100, 180, 220), nk_rgb(0, 0, 255), 2, 2);
    nk_node_editor_link(&demo->editor, a->id, 0, c->id, 0);
    nk_node_editor_link(&demo->editor, b->id, 0, c->id, 1);
    demo->initialized = 1;
}

/* The widgets inside of a node. */
static void
node_demo_content(struct nk_context *ctx, struct nk_node *node, float zoom, void *userdata)
{
    struct nk_color *color = (struct nk_color*)node->userdata.ptr;
    NK_UNUSED(userdata);
    nk_layout_row_dynamic(ctx, 25 * zoom, 1);
    nk_button_color(ctx, *color);
    color->r = (nk_byte)nk_propertyi(ctx, "#R:", 0, color->r, 255, 1,1);
    color->g = (nk_byte)nk_propertyi(ctx, "#G:", 0, color->g, 255, 1,1);
    color->b = (nk_byte)nk_propertyi(ctx, "#B:", 0, color->b, 255, 1,1);
    color->a = (nk_byte)nk_propertyi(ctx, "#A:", 0, color->a, 255, 1,1);
}

static void
node_demo_menu(struct nk_context *ctx, struct nk_node_editor *editor, struct nk_vec2 at,
    void *userdata)
{
    if (nk_contextual_item_label(ctx, "New", NK_TEXT_CENTERED))
        node_demo_add((struct node_demo*)userdata, "New", nk_rect(at.x, at.y, 180, 220),
            nk_rgb(255, 255, 255), 1, 2);
    if (editor->selected && nk_contextual_item_label(ctx, "Remove", NK_TEXT_CENTERED))
        nk_node_editor_remove(editor, editor->selected->id);
}

static int
node_editor(struct nk_context *ctx)
{
    struct nk_node_program program;
    program.content = node_demo_content;
    program.menu = node_demo_menu;
    program.userdata = &node_demo;
    if (!node_demo.initialized) node_demo_init(&node_demo);

    if (nk_begin(ctx, "NodeEdit", nk_rect(0, 0, 800, 600),
        NK_WINDOW_BORDER|NK_WINDOW_NO_SCROLLBAR|NK_WINDOW_MOVABLE|NK_WINDOW_CLOSABLE))
        nk_node_editor_show(ctx, &node_demo.editor, &program);
    nk_end(ctx);
    return !nk_window_is_closed(ctx, "NodeEdit");
}
