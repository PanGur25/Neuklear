#include "../../neuklear.h"
#include "../../neuklear_internal.h"

/* ===============================================================
 *
 *                          DOCK LAYOUT
 *
 * The layout as text:
 *
 *     neuklear-dock 2
 *     columns 2500                     two parts side by side, the first one
 *     tabs 1 0 open 0                  gets 2500/10000 of the space;
 *     panel 0 0 0 0 Objects            tabs: count, the one on top, open or
 *     rows 7000                        the edge where they are hidden, size
 *     tabs 2 1 open 0                  when they slide out
 *     panel 0 0 0 0 Scene              panel: x, y, width and height as a
 *     panel 40 40 300 260 Text         floating window
 *     tabs 1 0 bottom 180
 *     panel 0 0 0 0 Console
 *     floating 1
 *     window 200 90 320 240            a floating window: x, y, width, height
 *     tabs 1 0 open 0                  and a tree of its own
 *     panel 200 90 320 240 Colors
 *     end
 *
 * A line that divides is followed by its two parts. Without docked panels the
 * line "empty" stands for the tree of the area. The floating windows are listed
 * from the lowest to the highest. Only whole numbers are used, so that the
 * text is the same in every language.
 * ===============================================================*/
#define NK_DOCK_RATIO_SCALE 10000
#define NK_DOCK_MAX_NUMBER 1000000L
#define NK_DOCK_MAX_DEPTH 100

/* Names in the order of enum nk_dock_side, then the one for not hidden. */
NK_GLOBAL const char *nk_dock_edge_names[] =
    {"left", "right", "top", "bottom", "open"};

/* ----------------------------------------------------------------- writing */

NK_INTERN void
nk_dock_put_number(struct nk_text_writer *out, float value)
{
    char digits[NK_MAX_NUMBER_BUFFER];
    const float limit = (float)NK_DOCK_MAX_NUMBER;
    if (!(value > -limit)) value = -limit; /* also catches NaN */
    if (value > limit) value = limit;
    nk_write_char(out, ' ');
    /* without the sign: nk_itoa returns the text behind it */
    if (value <= -0.5f) nk_write_char(out, '-');
    nk_write_text(out, nk_itoa(digits, (long)(NK_ABS(value) + 0.5f)));
}
NK_INTERN void
nk_dock_put_bounds(struct nk_text_writer *out, struct nk_rect r)
{
    nk_dock_put_number(out, r.x);
    nk_dock_put_number(out, r.y);
    nk_dock_put_number(out, r.w);
    nk_dock_put_number(out, r.h);
}
NK_INTERN void
nk_dock_put_panel(struct nk_text_writer *out, const struct nk_dock_panel *panel)
{
    const char *c;
    nk_write_text(out, "panel");
    nk_dock_put_bounds(out, panel->bounds);
    nk_write_char(out, ' ');
    for (c = panel->name; *c; ++c) { /* a name must not break the line */
        if (*c == '\\') nk_write_text(out, "\\\\");
        else if (*c == '\n') nk_write_text(out, "\\n");
        else if (*c == '\r') nk_write_text(out, "\\r");
        else nk_write_char(out, *c);
    }
    nk_write_char(out, '\n');
}
NK_INTERN void
nk_dock_put_node(struct nk_text_writer *out, const struct nk_dock *dock, int index)
{
    const struct nk_dock_node *node = &dock->nodes[index];
    int i, count = 0, active = 0;
    if (node->child[0] != NK_DOCK_NONE) {
        nk_write_text(out, node->stacked ? "rows" : "columns");
        nk_dock_put_number(out, NK_CLAMP(1, node->ratio * NK_DOCK_RATIO_SCALE,
            NK_DOCK_RATIO_SCALE - 1));
        nk_write_char(out, '\n');
        nk_dock_put_node(out, dock, node->child[0]);
        nk_dock_put_node(out, dock, node->child[1]);
        return;
    }
    for (i = node->first; i != NK_DOCK_NONE; i = dock->panels[i].next) {
        if (i == node->active) active = count;
        count++;
    }
    nk_write_text(out, "tabs");
    nk_dock_put_number(out, (float)count);
    nk_dock_put_number(out, (float)active);
    nk_write_char(out, ' ');
    nk_write_text(out, nk_dock_edge_names[node->hidden ? (int)node->edge : 4]);
    nk_dock_put_number(out, node->size);
    nk_write_char(out, '\n');
    for (i = node->first; i != NK_DOCK_NONE; i = dock->panels[i].next)
        nk_dock_put_panel(out, &dock->panels[i]);
}
NK_API nk_size
nk_dock_save(const struct nk_dock *dock, char *text, nk_size size)
{
    struct nk_text_writer out;
    nk_uint stack = 0;
    int i, floating = 0;
    NK_ASSERT(dock);
    if (!dock) return 0;
    nk_write_begin(&out, text, size);

    nk_write_text(&out, "neuklear-dock 2\n");
    if (dock->root == NK_DOCK_NONE) nk_write_text(&out, "empty\n");
    else nk_dock_put_node(&out, dock, dock->root);
    for (i = 0; i < dock->float_count; ++i) floating += dock->floats[i].used != 0;
    nk_write_text(&out, "floating");
    nk_dock_put_number(&out, (float)floating);
    nk_write_char(&out, '\n');
    while ((i = nk_dock_next_float(dock, stack)) != NK_DOCK_NONE) {
        const struct nk_dock_float *window = &dock->floats[i];
        nk_write_text(&out, "window");
        nk_dock_put_bounds(&out, window->bounds);
        nk_write_char(&out, '\n');
        nk_dock_put_node(&out, dock, window->root);
        stack = window->stack;
    }
    nk_write_text(&out, "end\n");
    return nk_write_end(&out);
}

/* ----------------------------------------------------------------- reading */

struct nk_dock_reader {const char *text; nk_size len, at;};

/* Goes over the next word if it is this one. */
NK_INTERN nk_bool
nk_dock_read_word(struct nk_dock_reader *in, const char *word)
{
    nk_size at = in->at;
    while (at < in->len && nk_is_blank(in->text[at])) ++at;
    while (*word) {
        if (at >= in->len || in->text[at] != *word) return nk_false;
        ++at; ++word;
    }
    if (at < in->len && !nk_is_blank(in->text[at])) return nk_false;
    in->at = at;
    return nk_true;
}
NK_INTERN nk_bool
nk_dock_read_number(struct nk_dock_reader *in, long min, long max, long *value)
{
    nk_bool minus = nk_false;
    int digits = 0;
    long number = 0;
    while (in->at < in->len && nk_is_blank(in->text[in->at])) in->at++;
    if (in->at < in->len && in->text[in->at] == '-') {
        minus = nk_true;
        in->at++;
    }
    for (; in->at < in->len; in->at++, digits++) {
        const char c = in->text[in->at];
        if (c < '0' || c > '9') break;
        number = number * 10 + (c - '0');
        if (number > NK_DOCK_MAX_NUMBER) return nk_false;
    }
    if (!digits || in->at >= in->len || !nk_is_blank(in->text[in->at]))
        return nk_false;
    *value = minus ? -number : number;
    return *value >= min && *value <= max;
}
NK_INTERN nk_bool
nk_dock_read_bounds(struct nk_dock_reader *in, struct nk_rect *bounds)
{
    const long max = NK_DOCK_MAX_NUMBER;
    long x, y, w, h;
    if (!nk_dock_read_number(in, -max, max, &x) ||
        !nk_dock_read_number(in, -max, max, &y) ||
        !nk_dock_read_number(in, 0, max, &w) ||
        !nk_dock_read_number(in, 0, max, &h)) return nk_false;
    *bounds = nk_rect((float)x, (float)y, (float)w, (float)h);
    return nk_true;
}
/* Returns the new panel or NK_DOCK_NONE. */
NK_INTERN int
nk_dock_read_panel(struct nk_dock_reader *in, struct nk_dock *dock)
{
    struct nk_rect bounds;
    char name[NK_WINDOW_MAX_NAME];
    int len = 0, panel;
    if (!nk_dock_read_word(in, "panel") || !nk_dock_read_bounds(in, &bounds) ||
        in->text[in->at] != ' ')
        return NK_DOCK_NONE;
    for (in->at++; in->at < in->len; in->at++) {
        char c = in->text[in->at];
        if (c == '\n' || c == '\r') break;
        if (c == '\\') {
            if (++in->at >= in->len) return NK_DOCK_NONE;
            c = in->text[in->at];
            if (c == 'n') c = '\n';
            else if (c == 'r') c = '\r';
            else if (c != '\\') return NK_DOCK_NONE;
        }
        if (!c || len >= NK_WINDOW_MAX_NAME - 1) return NK_DOCK_NONE;
        name[len++] = c;
    }
    if (!len || nk_dock_find_panel(dock, name, len) != NK_DOCK_NONE)
        return NK_DOCK_NONE;
    panel = nk_dock_add_panel(dock, name, len);
    if (panel != NK_DOCK_NONE)
        dock->panels[panel].bounds = bounds;
    return panel;
}
/* Returns the new node or NK_DOCK_NONE. Only groups of the area can be hidden. */
NK_INTERN int
nk_dock_read_node(struct nk_dock_reader *in, struct nk_dock *dock,
    nk_bool floating, int depth)
{
    long value, count, active;
    int node, i, edge;
    nk_bool stacked;
    if (depth > NK_DOCK_MAX_DEPTH || !nk_dock_reserve_nodes(dock, 1))
        return NK_DOCK_NONE;
    node = nk_dock_new_node(dock);

    stacked = nk_dock_read_word(in, "rows");
    if (stacked || nk_dock_read_word(in, "columns")) {
        if (!nk_dock_read_number(in, 1, NK_DOCK_RATIO_SCALE - 1, &value))
            return NK_DOCK_NONE;
        for (i = 0; i < 2; ++i) {
            const int child = nk_dock_read_node(in, dock, floating, depth + 1);
            if (child == NK_DOCK_NONE) return NK_DOCK_NONE;
            dock->nodes[node].child[i] = child;
            dock->nodes[child].parent = node;
        }
        dock->nodes[node].stacked = stacked;
        dock->nodes[node].ratio = (float)value / NK_DOCK_RATIO_SCALE;
        return node;
    }
    if (!nk_dock_read_word(in, "tabs") ||
        !nk_dock_read_number(in, 1, NK_DOCK_MAX_NUMBER, &count) ||
        !nk_dock_read_number(in, 0, count - 1, &active))
        return NK_DOCK_NONE;
    for (edge = 0; edge < (int)NK_LEN(nk_dock_edge_names); ++edge)
        if (nk_dock_read_word(in, nk_dock_edge_names[edge])) break;
    if (edge == (int)NK_LEN(nk_dock_edge_names) || (floating && edge != 4) ||
        !nk_dock_read_number(in, 0, NK_DOCK_MAX_NUMBER, &value))
        return NK_DOCK_NONE;
    dock->nodes[node].hidden = edge != 4;
    dock->nodes[node].edge = (enum nk_dock_side)edge;
    dock->nodes[node].size = (float)value;
    value = NK_DOCK_NONE;
    for (i = 0; i < count; ++i) {
        const int panel = nk_dock_read_panel(in, dock);
        if (panel == NK_DOCK_NONE) return NK_DOCK_NONE;
        nk_dock_add_tab(dock, node, panel);
        if (i == active) value = panel;
    }
    dock->nodes[node].active = (int)value;
    return node;
}
NK_INTERN nk_bool
nk_dock_read(struct nk_dock_reader *in, struct nk_dock *dock)
{
    long count;
    if (!nk_dock_read_word(in, "neuklear-dock") ||
        !nk_dock_read_number(in, 2, 2, &count))
        return nk_false;
    if (!nk_dock_read_word(in, "empty")) {
        dock->root = nk_dock_read_node(in, dock, nk_false, 0);
        if (dock->root == NK_DOCK_NONE) return nk_false;
    }
    if (!nk_dock_read_word(in, "floating") ||
        !nk_dock_read_number(in, 0, NK_DOCK_MAX_NUMBER, &count))
        return nk_false;
    while (count--) {
        struct nk_rect bounds;
        int root;
        if (!nk_dock_read_word(in, "window") || !nk_dock_read_bounds(in, &bounds))
            return nk_false;
        root = nk_dock_read_node(in, dock, nk_true, 0);
        if (root == NK_DOCK_NONE || !nk_dock_reserve_float(dock)) return nk_false;
        nk_dock_new_float(dock, root, bounds);
    }
    return nk_dock_read_word(in, "end");
}
/* Everything is read into a new dock first: whatever is wrong with the text,
 * the layout in use is not touched. */
NK_INTERN nk_bool
nk_dock_replace_layout(struct nk_dock *dock, const char *text, nk_size len)
{
    struct nk_dock fresh;
    struct nk_dock_reader in;
    in.text = text;
    in.len = text ? len : 0;
    in.at = 0;
    nk_dock_init(&fresh, &dock->pool);
    if (!nk_dock_read(&in, &fresh)) {
        nk_dock_free(&fresh);
        return nk_false;
    }
    if (dock->panels) dock->pool.free(dock->pool.userdata, dock->panels);
    if (dock->nodes) dock->pool.free(dock->pool.userdata, dock->nodes);
    if (dock->floats) dock->pool.free(dock->pool.userdata, dock->floats);
    dock->panels = fresh.panels;
    dock->panel_count = fresh.panel_count;
    dock->panel_capacity = fresh.panel_capacity;
    dock->nodes = fresh.nodes;
    dock->node_count = fresh.node_count;
    dock->node_capacity = fresh.node_capacity;
    dock->root = fresh.root;
    dock->floats = fresh.floats;
    dock->float_count = fresh.float_count;
    dock->float_capacity = fresh.float_capacity;
    dock->stack = fresh.stack;
    /* these all named something in the old layout */
    dock->current = dock->held = dock->target = dock->flyout = NK_DOCK_NONE;
    dock->enter = NK_DOCK_NONE;
    dock->wish = NK_DOCK_WISH_NONE;
    dock->action = NK_DOCK_IDLE;
    dock->has_target = nk_false;
    return nk_true;
}
NK_API nk_bool
nk_dock_load(struct nk_dock *dock, const char *text, nk_size len)
{
    NK_ASSERT(dock);
    if (!dock) return nk_false;
    if (nk_dock_replace_layout(dock, text, len)) {
        dock->changed = nk_false;
        return nk_true;
    }
    nk_dock_reset(dock);
    dock->changed = nk_false;
    return nk_false;
}
NK_API nk_bool
nk_dock_set_default(struct nk_dock *dock)
{
    char *text;
    nk_size size;
    NK_ASSERT(dock);
    if (!dock) return nk_false;
    size = nk_dock_save(dock, 0, 0) + 1;
    text = (char*)dock->pool.alloc(dock->pool.userdata, 0, size);
    if (!text) return nk_false;
    nk_dock_save(dock, text, size);
    if (dock->standard) dock->pool.free(dock->pool.userdata, dock->standard);
    dock->standard = text;
    dock->standard_size = size - 1;
    dock->changed = nk_false;
    return nk_true;
}
NK_API nk_bool
nk_dock_reset(struct nk_dock *dock)
{
    NK_ASSERT(dock);
    if (!dock) return nk_false;
    if (dock->standard) {
        if (!nk_dock_replace_layout(dock, dock->standard, dock->standard_size))
            return nk_false;
    } else {
        NK_STORAGE const char empty[] = "neuklear-dock 2 empty floating 0 end";
        if (!nk_dock_replace_layout(dock, empty, sizeof(empty) - 1))
            return nk_false;
    }
    dock->changed = nk_true;
    return nk_true;
}
