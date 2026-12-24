/*
 * All colors and measures of a node editor as a panel, a part of nk_node_editor.h.
 *
 * Needs the module color_row in a folder beside its own. Define the implementation in
 * one .c file only, after nk_node_editor.h:
 *
 *     #define NK_NODE_EDITOR_SETTINGS_IMPLEMENTATION
 *     #include "nk_node_editor_settings.h"
 *
 * Then between nk_begin() and nk_end() of any window:
 *
 *     nk_node_editor_settings(ctx, &editor);
 */
#ifndef NK_NODE_EDITOR_SETTINGS_H_
#define NK_NODE_EDITOR_SETTINGS_H_

#include "nk_node_editor.h"
#ifndef NK_COLOR_ROW_H_
#include "../color_row/nk_color_row.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

NK_API void nk_node_editor_settings(struct nk_context*, struct nk_node_editor*);

#ifdef __cplusplus
}
#endif

#endif /* NK_NODE_EDITOR_SETTINGS_H_ */

#if defined(NK_NODE_EDITOR_SETTINGS_IMPLEMENTATION) && !defined(NK_NODE_EDITOR_SETTINGS_IMPLEMENTED_)
#define NK_NODE_EDITOR_SETTINGS_IMPLEMENTED_

#ifndef NK_COLOR_ROW_IMPLEMENTATION
#define NK_COLOR_ROW_IMPLEMENTATION
#endif
#include "../color_row/nk_color_row.h"

static void
nkns_colors(struct nk_context *ctx, struct nk_node_editor_style *style)
{
    nk_color_row(ctx, "Background", &style->background);
    nk_color_row(ctx, "Grid", &style->grid);
    nk_color_row(ctx, "Selected Node Border", &style->selected_node_border);
    nk_color_row(ctx, "Node Border", &style->node_border);
    nk_color_row(ctx, "Quad Selection", &style->selection);
    nk_color_row(ctx, "Quad Selection Border", &style->selection_border);
    nk_color_row(ctx, "Default Slot", &style->slot);
    nk_color_row(ctx, "Frame when has focus", &style->focus_border);
}

/* Up to four numbers that share a name. */
static void
nkns_numbers(struct nk_context *ctx, const char *name, float *const *values, int count,
    float low, float high, float step)
{
    int i;
    nk_id_push(ctx, name);
    nk_layout_row_begin(ctx, NK_DYNAMIC, ctx->style.font->height + 8, count + 1);
    for (i = 0; i < count; ++i) {
        nk_layout_row_push(ctx, 0.64f / (float)count);
        nk_property_float(ctx, "#", low, values[i], high, step, step);
    }
    nk_layout_row_push(ctx, 0.34f);
    nk_label(ctx, name, NK_TEXT_LEFT);
    nk_layout_row_end(ctx);
    nk_id_pop(ctx);
}

static void
nkns_number(struct nk_context *ctx, const char *name, float *value, float low, float high,
    float step)
{
    nkns_numbers(ctx, name, &value, 1, low, high, step);
}

static void
nkns_options(struct nk_context *ctx, struct nk_node_editor *editor)
{
    struct nk_node_editor_style *style = &editor->style;
    float *values[4];
    values[0] = &style->minimap.x;
    values[1] = &style->minimap.y;
    values[2] = &style->minimap.w;
    values[3] = &style->minimap.h;
    nkns_numbers(ctx, "Minimap", values, 4, 0, 1, 0.01f);
    nkns_number(ctx, "Line Thickness", &style->line_thickness, 1, 30, 0.1f);
    nkns_number(ctx, "Grid Size", &style->grid_size, 4, 1000, 1);
    nkns_number(ctx, "Rounding", &style->rounding, 0, 30, 0.1f);
    nkns_number(ctx, "Zoom Ratio", &style->zoom_ratio, 0.01f, 1, 0.01f);
    nkns_number(ctx, "Zoom Lerp Factor", &style->zoom_lerp_factor, 0.05f, 1, 0.01f);
    nkns_number(ctx, "Border Selection Thickness", &style->selected_border_thickness, 0, 30, 0.1f);
    nkns_number(ctx, "Border Thickness", &style->border_thickness, 0, 30, 0.1f);
    nkns_number(ctx, "Slot Radius", &style->slot_radius, 1, 40, 0.1f);
    nkns_number(ctx, "Slot Hover Factor", &style->slot_hover_factor, 1, 4, 0.01f);
    values[0] = &style->zoom_min;
    values[1] = &style->zoom_max;
    nkns_numbers(ctx, "Zoom min/max", values, 2, 0.05f, 10, 0.01f);
    style->zoom_max = NK_MAX(style->zoom_max, style->zoom_min);
    nkns_number(ctx, "Snap", &style->snap, 0, 200, 1);

    nk_layout_row_dynamic(ctx, ctx->style.font->height + 8, 1);
    if (nk_option_label(ctx, "Curved Links", !style->straight_links))
        style->straight_links = nk_false;
    if (nk_option_label(ctx, "Straight Links", style->straight_links))
        style->straight_links = nk_true;
    nk_checkbox_label(ctx, "Allow Quad Selection", &style->allow_box);
    nk_checkbox_label(ctx, "Render Grid", &editor->show_grid);
    nk_checkbox_label(ctx, "Render Minimap", &style->show_minimap);
    nk_checkbox_label(ctx, "Draw IO names on hover", &style->names_on_hover);
}

NK_API void
nk_node_editor_settings(struct nk_context *ctx, struct nk_node_editor *editor)
{
    if (nk_tree_push(ctx, NK_TREE_TAB, "Colors", NK_MAXIMIZED)) {
        nkns_colors(ctx, &editor->style);
        nk_tree_pop(ctx);
    }
    if (nk_tree_push(ctx, NK_TREE_TAB, "Options", NK_MAXIMIZED)) {
        nkns_options(ctx, editor);
        nk_tree_pop(ctx);
    }
}

#endif /* NK_NODE_EDITOR_SETTINGS_IMPLEMENTATION */
