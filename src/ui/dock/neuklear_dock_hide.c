#include "../../neuklear.h"
#include "../../neuklear_internal.h"

/* ===============================================================
 *
 *                          DOCK AUTO-HIDE
 *
 * The pin sends a whole group of tabs to the nearest edge. It keeps its node
 * in the tree, only without space, and so returns to exactly the same place.
 * Until then its tabs lie in a strip at the edge, and the panel under the
 * mouse slides out: that one is called the flyout.
 * ===============================================================*/
NK_INTERN float
nk_dock_strip_size(const struct nk_style *style)
{
    return nk_dock_tab_height(style);
}
NK_LIB nk_bool
nk_dock_is_upright(enum nk_dock_side edge)
{
    return edge == NK_DOCK_LEFT || edge == NK_DOCK_RIGHT;
}
/* The edge that is nearest to a group. A tall group prefers left and right, a
 * wide one top and bottom. */
NK_INTERN enum nk_dock_side
nk_dock_nearest_edge(const struct nk_dock *dock, struct nk_rect r)
{
    NK_STORAGE const enum nk_dock_side order[2][4] = {
        {NK_DOCK_BOTTOM, NK_DOCK_TOP, NK_DOCK_LEFT, NK_DOCK_RIGHT},
        {NK_DOCK_LEFT, NK_DOCK_RIGHT, NK_DOCK_BOTTOM, NK_DOCK_TOP}};
    const struct nk_rect all = dock->inner;
    enum nk_dock_side best = NK_DOCK_LEFT;
    float gap[4], least = 0;
    int i;
    gap[NK_DOCK_LEFT] = r.x - all.x;
    gap[NK_DOCK_RIGHT] = all.x + all.w - r.x - r.w;
    gap[NK_DOCK_TOP] = r.y - all.y;
    gap[NK_DOCK_BOTTOM] = all.y + all.h - r.y - r.h;
    for (i = 0; i < 4; ++i) {
        const enum nk_dock_side edge = order[r.h > r.w][i];
        if (i && gap[edge] >= least) continue;
        best = edge;
        least = gap[edge];
    }
    return best;
}
/* Hides a group of tabs or shows it again. */
NK_LIB void
nk_dock_toggle_pin(struct nk_dock *dock, int node)
{
    struct nk_dock_node *group = &dock->nodes[node];
    if (!group->hidden) {
        group->edge = nk_dock_nearest_edge(dock, group->bounds);
        group->size = nk_dock_is_upright(group->edge) ?
            group->bounds.w : group->bounds.h;
    }
    group->hidden = !group->hidden;
    dock->flyout = NK_DOCK_NONE;
    dock->changed = nk_true;
}

/* ------------------------------------------------------------------ strips */

/* Length of a tab in a strip. If the renderer cannot turn text, the letters
 * stand one below the other at the left and right edge. */
NK_INTERN float
nk_dock_strip_tab_length(const struct nk_style *style, const char *name,
    nk_bool stacked)
{
    const struct nk_user_font *font = style->font;
    const int len = nk_strlen(name);
    const float text = stacked ? font->height * (float)nk_utf_len(name, len) :
        font->width(font->userdata, font->height, name, len);
    return text + 2 * style->dock.tab_padding.x;
}
/* Reserves the strips and places the tabs in them. */
NK_LIB void
nk_dock_arrange_strips(struct nk_dock *dock, const struct nk_style *style)
{
    const float size = nk_dock_strip_size(style);
    struct nk_rect inner = dock->area;
    float at[4];
    nk_bool used[4];
    int n, i;
    nk_zero(used, sizeof(used));
    for (n = 0; n < dock->node_count; ++n)
        if (dock->nodes[n].used && dock->nodes[n].hidden &&
            nk_dock_shown_tab(dock, n) != NK_DOCK_NONE)
            used[dock->nodes[n].edge] = nk_true;
    if (used[NK_DOCK_LEFT]) {inner.x += size; inner.w -= size;}
    if (used[NK_DOCK_RIGHT]) inner.w -= size;
    if (used[NK_DOCK_TOP]) {inner.y += size; inner.h -= size;}
    if (used[NK_DOCK_BOTTOM]) inner.h -= size;
    inner.w = NK_MAX(inner.w, 0);
    inner.h = NK_MAX(inner.h, 0);
    dock->inner = inner;

    at[NK_DOCK_LEFT] = at[NK_DOCK_RIGHT] = inner.y;
    at[NK_DOCK_TOP] = at[NK_DOCK_BOTTOM] = inner.x;
    for (n = 0; n < dock->node_count; ++n) {
        const struct nk_dock_node *group = &dock->nodes[n];
        const nk_bool upright = nk_dock_is_upright(group->edge);
        if (!group->used || !group->hidden) continue;
        for (i = group->first; i != NK_DOCK_NONE; i = dock->panels[i].next) {
            struct nk_dock_panel *panel = &dock->panels[i];
            float length;
            panel->tab = nk_rect(0,0,0,0);
            if (!panel->present) continue;
            length = nk_dock_strip_tab_length(style, panel->name,
                upright && !dock->turns_text);
            panel->tab = upright ?
                nk_rect(dock->area.x, at[group->edge], size, length) :
                nk_rect(at[group->edge], dock->area.y, length, size);
            if (group->edge == NK_DOCK_RIGHT)
                panel->tab.x += dock->area.w - size;
            if (group->edge == NK_DOCK_BOTTOM)
                panel->tab.y += dock->area.h - size;
            at[group->edge] += length + 2;
        }
    }
}
/* Letters one below the other. */
NK_INTERN void
nk_dock_draw_stacked_name(struct nk_command_buffer *out, struct nk_rect r,
    const char *name, const struct nk_text *text, const struct nk_user_font *font)
{
    int left = nk_strlen(name);
    r.h = font->height;
    while (left > 0) {
        nk_rune unicode;
        const int bytes = nk_utf_decode(name, &unicode, left);
        if (bytes <= 0) break;
        nk_widget_text(out, r, name, bytes, text, NK_TEXT_CENTERED, font);
        r.y += font->height;
        name += bytes;
        left -= bytes;
    }
}
NK_LIB void
nk_dock_draw_strips(const struct nk_dock *dock, const struct nk_style *style,
    struct nk_command_buffer *out)
{
    const struct nk_style_dock *look = &style->dock;
    const struct nk_user_font *font = style->font;
    int i;
    for (i = 0; i < dock->panel_count; ++i) {
        const struct nk_dock_panel *panel = &dock->panels[i];
        const struct nk_dock_node *group;
        const int len = nk_strlen(panel->name);
        struct nk_rect tab = panel->tab, line;
        struct nk_text text;
        if (panel->node == NK_DOCK_NONE || !panel->present) continue;
        group = &dock->nodes[panel->node];
        if (!group->hidden) continue;

        text.padding = nk_vec2(0,0);
        text.background = i == dock->flyout ? look->tab_active : look->tab_normal;
        text.text = i == dock->flyout ? look->text_active : look->text_normal;
        nk_fill_rect(out, tab, 0, text.background);
        line = tab;
        if (nk_dock_is_upright(group->edge)) line.w = look->accent_size;
        else line.h = look->accent_size;
        if (group->edge == NK_DOCK_RIGHT) line.x += tab.w - line.w;
        if (group->edge == NK_DOCK_BOTTOM) line.y += tab.h - line.h;
        if (i == dock->flyout) nk_fill_rect(out, line, 0, look->tab_accent);

        if (!nk_dock_is_upright(group->edge)) {
            nk_widget_text(out, tab, panel->name, len, &text, NK_TEXT_CENTERED, font);
            continue;
        }
        tab.y += look->tab_padding.x;
        tab.h -= 2 * look->tab_padding.x;
        if (!dock->turns_text) {
            nk_dock_draw_stacked_name(out, tab, panel->name, &text, font);
            continue;
        }
        tab.x += (float)(int)((tab.w - font->height) / 2);
        tab.w = font->height;
        tab.h += 1; /* the width of a text may be a fraction */
        nk_draw_text_turned(out, tab, panel->name, len, font, text.background,
            text.text, group->edge == NK_DOCK_LEFT ?
            NK_TEXT_UPWARD : NK_TEXT_DOWNWARD);
    }
}

/* ------------------------------------------------------------------ flyout */

NK_LIB struct nk_rect
nk_dock_flyout_bounds(const struct nk_dock *dock, const struct nk_style *style)
{
    const struct nk_dock_node *group = &dock->nodes[dock->panels[dock->flyout].node];
    const nk_bool upright = nk_dock_is_upright(group->edge);
    struct nk_rect r = dock->inner;
    const float room = upright ? r.w : r.h;
    const float least = upright ? style->dock.min_size.x :
        style->dock.min_size.y + nk_dock_tab_height(style);
    const float size = (float)(int)(dock->slide *
        NK_MIN(NK_MAX(group->size, least), room));
    if (group->edge == NK_DOCK_RIGHT) r.x += r.w - size;
    if (group->edge == NK_DOCK_BOTTOM) r.y += r.h - size;
    if (upright) r.w = size;
    else r.h = size;
    return r;
}
/* Opens the panel whose tab is under the mouse and closes it a moment after
 * the mouse has left. `over` is the window under the mouse. */
NK_LIB void
nk_dock_update_flyout(struct nk_context *ctx, struct nk_dock *dock,
    const struct nk_window *over)
{
    const struct nk_style_dock *look = &ctx->style.dock;
    const struct nk_vec2 mouse = ctx->input.mouse.pos;
    const float passed = ctx->delta_time_seconds;
    const struct nk_window *win;
    nk_bool inside = nk_false;
    int i;
    if (dock->flyout != NK_DOCK_NONE && !dock->panels[dock->flyout].present)
        dock->flyout = NK_DOCK_NONE;
    if (!over && !dock->mouse_down && !nk_dock_mouse_rests(ctx)) {
        for (i = 0; i < dock->panel_count; ++i) {
            const struct nk_dock_panel *panel = &dock->panels[i];
            if (panel->node == NK_DOCK_NONE || !dock->nodes[panel->node].hidden ||
                !panel->present || !NK_INBOX(mouse.x, mouse.y, panel->tab.x,
                panel->tab.y, panel->tab.w, panel->tab.h)) continue;
            inside = nk_true;
            if (i == dock->flyout) continue;
            dock->flyout = i;
            dock->nodes[panel->node].active = i;
            dock->slide = 0;
            dock->raise = nk_true;
        }
    }
    if (dock->flyout == NK_DOCK_NONE) return;

    /* without a clock it opens and closes at once */
    if (passed > 0 && look->slide_time > 0)
        dock->slide = NK_MIN(dock->slide + passed / look->slide_time, 1);
    else dock->slide = 1;

    win = nk_window_find(ctx, dock->panels[dock->flyout].name);
    if (dock->enter == dock->flyout || (win && win == ctx->active && ctx->focus.shown))
        inside = nk_true; /* the keyboard is there or on the way */
    if (win && (win == over || (win == ctx->active && win->edit.active)))
        inside = nk_true; /* also while somebody types in it */
    if (inside || dock->mouse_down) {
        dock->away = 0;
        return;
    }
    dock->away += passed;
    if (!(passed > 0) || dock->away >= look->hide_delay)
        dock->flyout = NK_DOCK_NONE;
}
