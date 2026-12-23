#include "../../neuklear.h"
#include "../../neuklear_internal.h"

/* ===============================================================
 *
 *                          DOCK TABS
 *
 * The bar above a group of panels.
 * ===============================================================*/
NK_LIB struct nk_rect
nk_dock_bar(const struct nk_style *style, const struct nk_dock_node *group)
{
    struct nk_rect bar = group->bounds;
    bar.h = NK_MIN(bar.h, nk_dock_tab_height(style));
    return bar;
}
/* The pin at the right end of a bar or title. */
NK_LIB struct nk_rect
nk_dock_pin(struct nk_rect bar)
{
    return nk_rect(bar.x + bar.w - bar.h, bar.y, bar.h, bar.h);
}
/* Places the tabs; if there is no room for all of them, they shrink. */
NK_LIB void
nk_dock_arrange_tabs(struct nk_dock *dock, const struct nk_style *style, int node)
{
    const struct nk_dock_node *group = &dock->nodes[node];
    const struct nk_user_font *font = style->font;
    const struct nk_rect bar = nk_dock_bar(style, group);
    const float room = NK_MAX(bar.w - bar.h, 0);
    float wanted = 0, x = bar.x, shrink = 1;
    int i;
    for (i = group->first; i != NK_DOCK_NONE; i = dock->panels[i].next) {
        struct nk_dock_panel *panel = &dock->panels[i];
        panel->tab = nk_rect(0,0,0,0);
        if (!panel->present || !group->visible) continue;
        panel->tab.w = 2 * style->dock.tab_padding.x + font->width(
            font->userdata, font->height, panel->name, nk_strlen(panel->name));
        wanted += panel->tab.w;
    }
    if (wanted > room) shrink = room / wanted;
    for (i = group->first; i != NK_DOCK_NONE; i = dock->panels[i].next) {
        struct nk_dock_panel *panel = &dock->panels[i];
        if (!(panel->tab.w > 0)) continue;
        panel->tab.w = (float)(int)(panel->tab.w * shrink);
        panel->tab.x = x;
        panel->tab.y = bar.y;
        panel->tab.h = bar.h;
        x += panel->tab.w;
    }
}
NK_LIB int
nk_dock_tab_at(const struct nk_dock *dock, int node, struct nk_vec2 pos)
{
    int i;
    for (i = dock->nodes[node].first; i != NK_DOCK_NONE; i = dock->panels[i].next) {
        const struct nk_rect tab = dock->panels[i].tab;
        if (NK_INBOX(pos.x, pos.y, tab.x, tab.y, tab.w, tab.h)) return i;
    }
    return NK_DOCK_NONE;
}
/* Exchanges a tab with the one behind it. */
NK_INTERN void
nk_dock_swap_tabs(struct nk_dock *dock, int node, int front)
{
    int *link = &dock->nodes[node].first;
    const int back = dock->panels[front].next;
    while (*link != front) link = &dock->panels[*link].next;
    *link = back;
    dock->panels[front].next = dock->panels[back].next;
    dock->panels[back].next = front;
}
/* Lets a held tab change places with its neighbours. It moves only if it lies
 * under the mouse afterwards, otherwise tabs of different width would jump
 * back and forth. */
NK_LIB void
nk_dock_slide_tab(struct nk_dock *dock, const struct nk_style *style,
    int panel, float mouse_x)
{
    const int node = dock->panels[panel].node;
    const struct nk_rect tab = dock->panels[panel].tab;
    int i, before = NK_DOCK_NONE, after;
    /* tabs without a place are not built at the moment: step over them */
    for (i = dock->nodes[node].first; i != panel; i = dock->panels[i].next)
        if (dock->panels[i].tab.w > 0) before = i;
    after = dock->panels[panel].next;
    while (after != NK_DOCK_NONE && !(dock->panels[after].tab.w > 0))
        after = dock->panels[after].next;

    if (after != NK_DOCK_NONE &&
        mouse_x >= NK_MAX(dock->panels[after].tab.x, tab.x + dock->panels[after].tab.w)) {
        do {
            i = dock->panels[panel].next;
            nk_dock_swap_tabs(dock, node, panel);
        } while (i != after);
    } else if (before != NK_DOCK_NONE &&
        mouse_x < NK_MIN(tab.x, dock->panels[before].tab.x + tab.w)) {
        do {
            for (i = dock->nodes[node].first; dock->panels[i].next != panel;)
                i = dock->panels[i].next;
            nk_dock_swap_tabs(dock, node, i);
        } while (i != before);
    } else return;
    dock->changed = nk_true;
    nk_dock_arrange_tabs(dock, style, node);
}

/* ----------------------------------------------------------------- drawing */

/* A pin: upright while the panel stays, lying when it is hidden. */
NK_LIB void
nk_dock_draw_pin(struct nk_command_buffer *out, struct nk_rect r,
    nk_bool lying, struct nk_color color)
{
    const float size = r.h * 0.62f;
    const struct nk_rect icon = nk_rect(r.x + (r.w - size) / 2,
        r.y + (r.h - size) / 2, size, size);
    nk_draw_icon(out, lying ? NK_SYMBOL_PIN_LYING : NK_SYMBOL_PIN, icon, 0, color);
}
NK_LIB void
nk_dock_draw_tabs(const struct nk_dock *dock, const struct nk_style *style,
    struct nk_command_buffer *out, int node, struct nk_vec2 mouse)
{
    const struct nk_style_dock *look = &style->dock;
    const struct nk_dock_node *group = &dock->nodes[node];
    const struct nk_rect bar = nk_dock_bar(style, group);
    const struct nk_rect pin = nk_dock_pin(bar);
    const int shown = nk_dock_shown_tab(dock, node);
    int i;
    nk_fill_rect(out, bar, 0, look->bar);
    for (i = group->first; i != NK_DOCK_NONE; i = dock->panels[i].next) {
        const struct nk_dock_panel *panel = &dock->panels[i];
        const struct nk_rect tab = panel->tab;
        struct nk_text text;
        float rounding;
        if (!(tab.w > 0)) continue;
        text.padding = nk_vec2(NK_MIN(look->tab_padding.x, tab.w / 4), 0);
        if (i == shown) {
            text.background = look->tab_active;
            text.text = look->text_active;
        } else if (NK_INBOX(mouse.x, mouse.y, tab.x, tab.y, tab.w, tab.h)) {
            text.background = look->tab_hover;
            text.text = look->text_hover;
        } else {
            text.background = look->tab_normal;
            text.text = look->text_normal;
        }
        rounding = NK_MIN(look->tab_rounding, tab.h / 2);
        nk_fill_rect(out, tab, rounding, text.background);
        if (rounding > 0) /* the lower corners stay sharp */
            nk_fill_rect(out, nk_rect(tab.x, tab.y + tab.h / 2, tab.w, tab.h / 2),
                0, text.background);
        if (i == shown && look->accent_size > 0)
            nk_fill_rect(out, nk_rect(tab.x + rounding, tab.y,
                tab.w - 2 * rounding, look->accent_size), 0, look->tab_accent);
        nk_widget_text(out, tab, panel->name, nk_strlen(panel->name), &text,
            NK_TEXT_CENTERED, style->font);
    }
    if (group->home != NK_DOCK_NONE) return; /* only the area has edges to hide at */
    nk_dock_draw_pin(out, pin, nk_false,
        NK_INBOX(mouse.x, mouse.y, pin.x, pin.y, pin.w, pin.h) ?
        look->pin_hover : look->pin_normal);
}
