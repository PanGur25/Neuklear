#include "../../../neuklear.h"
#include "../../../neuklear_internal.h"
#include "neuklear_sheet.h"

/* ===============================================================
 *
 *                          NAMES OF A STYLE SHEET
 *
 * What people write, and the members of struct nk_style behind it. The same
 * thing has the same name everywhere: "handle" is what one drags, "mark" shows
 * that something is on, "caret" is the place in a text. A name can stand for
 * several members, bigger groups come first. A part has the beginnings of its
 * members instead: "header." or "cursor_".
 * Every member of neuklear_style_fields.c needs a name of its own here.
 * ===============================================================*/
#define NK_NAME(name) {#name, #name, 0}
#define NK_NAME_LAST {0, 0, 0}
#define NK_NAMES_STATES \
    {"normal", "normal", 0}, {"hover", "hover", 0}, {"active", "active", 0}
#define NK_NAMES_TEXT \
    {"text", "text_normal text_hover text_active", 0}, \
    NK_NAME(text_normal), NK_NAME(text_hover), NK_NAME(text_active)
#define NK_NAMES_LABEL \
    {"text", "label_normal label_hover label_active", 0}, \
    {"text_normal", "label_normal", 0}, {"text_hover", "label_hover", 0}, \
    {"text_active", "label_active", 0}
#define NK_NAME_BORDER {"border", "border border_color", 0}
#define NK_NAMES_FACTORS NK_NAME(color_factor), NK_NAME(disabled_factor)

NK_GLOBAL const struct nk_style_name nk_names_text[] = {
    NK_NAME(color), NK_NAME(padding), NK_NAMES_FACTORS, NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_link[] = {
    NK_NAMES_TEXT, NK_NAME(underline), NK_NAME(underline_thickness),
    NK_NAME(padding), NK_NAME(touch_padding), NK_NAMES_FACTORS, NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_button[] = {
    {"background", "normal hover active text_background", 0}, NK_NAMES_STATES,
    NK_NAMES_TEXT, NK_NAME(text_background), NK_NAME_BORDER, NK_NAME(rounding),
    NK_NAME(padding), NK_NAME(image_padding), NK_NAME(touch_padding),
    {"align", "text_alignment", 0},
    {"background_factor", "color_factor_background", 0},
    {"text_factor", "color_factor_text", 0}, NK_NAME(disabled_factor), NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_toggle[] = {
    {"background", "normal hover active", 0}, NK_NAMES_STATES,
    {"mark", "cursor_normal cursor_hover", 0},
    {"mark_normal", "cursor_normal", 0}, {"mark_hover", "cursor_hover", 0},
    NK_NAME(symbol), NK_NAME(symbol_color), NK_NAMES_TEXT, NK_NAME(text_background),
    NK_NAME_BORDER, NK_NAME(rounding), NK_NAME(padding), NK_NAME(touch_padding),
    NK_NAME(spacing), {"align", "text_alignment", 0}, NK_NAMES_FACTORS, NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_selectable[] = {
    {"background", "normal hover pressed", 0}, NK_NAME(normal), NK_NAME(hover),
    {"active", "pressed", 0},
    {"selected", "normal_active hover_active pressed_active", 0},
    {"selected_normal", "normal_active", 0}, {"selected_hover", "hover_active", 0},
    {"selected_active", "pressed_active", 0},
    {"text", "text_normal text_hover text_pressed", 0},
    NK_NAME(text_normal), NK_NAME(text_hover), {"text_active", "text_pressed", 0},
    {"text_selected", "text_normal_active text_hover_active text_pressed_active", 0},
    {"text_selected_normal", "text_normal_active", 0},
    {"text_selected_hover", "text_hover_active", 0},
    {"text_selected_active", "text_pressed_active", 0},
    NK_NAME(text_background), NK_NAME(rounding), NK_NAME(padding),
    NK_NAME(touch_padding), NK_NAME(image_padding), {"align", "text_alignment", 0},
    NK_NAMES_FACTORS, NK_NAME_LAST
};
/* The buttons at both ends: "less" is left or up, "more" right or down. */
#define NK_NAMES_BUTTONS \
    {"buttons", "inc_button. dec_button.", nk_names_button}, \
    {"button_less", "dec_button.", nk_names_button}, \
    {"button_more", "inc_button.", nk_names_button}
#define NK_NAMES_ENDS NK_NAME(show_buttons), NK_NAMES_BUTTONS, \
    {"symbol_less", "dec_symbol", 0}, {"symbol_more", "inc_symbol", 0}

NK_GLOBAL const struct nk_style_name nk_names_slider_bar[] = {
    {"background", "normal hover active", 0}, NK_NAMES_STATES, NK_NAME(height),
    NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_slider_handle[] = {
    {"background", "normal hover active", 0}, NK_NAMES_STATES, NK_NAME(size),
    NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_slider[] = {
    {"background", "normal hover active", 0}, NK_NAMES_STATES,
    {"filled", "bar_filled", 0}, NK_NAME_BORDER, NK_NAME(rounding),
    NK_NAME(padding), NK_NAME(spacing), {"bar", "bar_", nk_names_slider_bar},
    {"handle", "cursor_", nk_names_slider_handle}, NK_NAMES_ENDS, NK_NAMES_FACTORS,
    NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_knob_dial[] = {
    {"background", "normal hover active", 0}, NK_NAMES_STATES, NK_NAME_BORDER,
    NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_knob_mark[] = {
    {"background", "normal hover active", 0}, NK_NAMES_STATES, NK_NAME(width),
    NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_knob[] = {
    {"background", "normal hover active", 0}, NK_NAMES_STATES, NK_NAME_BORDER,
    NK_NAME(padding), NK_NAME(spacing), {"dial", "knob_", nk_names_knob_dial},
    {"mark", "cursor_", nk_names_knob_mark}, NK_NAMES_FACTORS, NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_progress_filled[] = {
    {"background", "normal hover active", 0}, NK_NAMES_STATES, NK_NAME_BORDER,
    NK_NAME(rounding), NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_progress[] = {
    {"background", "normal hover active", 0}, NK_NAMES_STATES, NK_NAME_BORDER,
    NK_NAME(rounding), NK_NAME(padding),
    {"filled", "cursor_", nk_names_progress_filled}, NK_NAMES_FACTORS, NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_scrollbar_handle[] = {
    {"background", "cursor_normal cursor_hover cursor_active", 0},
    {"normal", "cursor_normal", 0}, {"hover", "cursor_hover", 0},
    {"active", "cursor_active", 0}, {"border", "border_cursor cursor_border_color", 0},
    {"rounding", "rounding_cursor", 0}, NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_scrollbar[] = {
    {"background", "normal hover active", 0}, NK_NAMES_STATES, NK_NAME_BORDER,
    NK_NAME(rounding), NK_NAME(padding), {"handle", "", nk_names_scrollbar_handle},
    NK_NAMES_ENDS, NK_NAMES_FACTORS, NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_edit[] = {
    {"background", "normal hover active", 0}, NK_NAMES_STATES, NK_NAMES_TEXT,
    {"selected", "selected_normal selected_hover", 0},
    NK_NAME(selected_normal), NK_NAME(selected_hover),
    {"text_selected", "selected_text_normal selected_text_hover", 0},
    {"text_selected_normal", "selected_text_normal", 0},
    {"text_selected_hover", "selected_text_hover", 0},
    {"caret", "cursor_normal cursor_hover", 0},
    {"caret_normal", "cursor_normal", 0}, {"caret_hover", "cursor_hover", 0},
    {"text_caret", "cursor_text_normal cursor_text_hover", 0},
    {"text_caret_normal", "cursor_text_normal", 0},
    {"text_caret_hover", "cursor_text_hover", 0}, {"caret_width", "cursor_size", 0},
    NK_NAME_BORDER, NK_NAME(rounding), NK_NAME(padding), NK_NAME(row_padding),
    NK_NAME(scrollbar_size), {"scrollbar", "scrollbar.", nk_names_scrollbar},
    NK_NAMES_FACTORS, NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_property[] = {
    {"background", "normal hover active", 0}, NK_NAMES_STATES, NK_NAMES_LABEL,
    NK_NAME_BORDER, NK_NAME(rounding), NK_NAME(padding), NK_NAMES_BUTTONS,
    {"symbol_less", "sym_left", 0}, {"symbol_more", "sym_right", 0},
    {"edit", "edit.", nk_names_edit}, NK_NAMES_FACTORS, NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_chart[] = {
    NK_NAME(background), NK_NAME(color), {"selected", "selected_color", 0},
    NK_NAME_BORDER, NK_NAME(rounding), NK_NAME(padding), NK_NAME(show_markers),
    NK_NAMES_FACTORS, NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_tree[] = {
    NK_NAME(background), NK_NAME(text), NK_NAME_BORDER, NK_NAME(rounding),
    NK_NAME(indent), NK_NAME(padding), NK_NAME(spacing),
    {"symbol_open", "sym_maximize", 0}, {"symbol_closed", "sym_minimize", 0},
    {"buttons", "tab_maximize_button. tab_minimize_button. "
        "node_maximize_button. node_minimize_button.", nk_names_button},
    {"tab_buttons", "tab_maximize_button. tab_minimize_button.", nk_names_button},
    {"node_buttons", "node_maximize_button. node_minimize_button.", nk_names_button},
    {"tab_button_open", "tab_maximize_button.", nk_names_button},
    {"tab_button_closed", "tab_minimize_button.", nk_names_button},
    {"node_button_open", "node_maximize_button.", nk_names_button},
    {"node_button_closed", "node_minimize_button.", nk_names_button},
    NK_NAMES_FACTORS, NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_combo[] = {
    {"background", "normal hover active", 0}, NK_NAMES_STATES, NK_NAMES_LABEL,
    {"symbol", "sym_normal sym_hover sym_active", 0},
    {"symbol_normal", "sym_normal", 0}, {"symbol_hover", "sym_hover", 0},
    {"symbol_active", "sym_active", 0},
    {"symbol_color", "symbol_normal symbol_hover symbol_active", 0},
    {"symbol_color_normal", "symbol_normal", 0},
    {"symbol_color_hover", "symbol_hover", 0},
    {"symbol_color_active", "symbol_active", 0},
    NK_NAME_BORDER, NK_NAME(rounding), {"padding", "content_padding", 0},
    NK_NAME(button_padding), NK_NAME(spacing), {"button", "button.", nk_names_button},
    NK_NAMES_FACTORS, NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_header[] = {
    {"background", "normal hover active", 0}, NK_NAMES_STATES, NK_NAMES_LABEL,
    NK_NAME(align), NK_NAME(padding), {"text_padding", "label_padding", 0},
    NK_NAME(spacing), {"symbol_close", "close_symbol", 0},
    {"symbol_open", "minimize_symbol", 0}, {"symbol_closed", "maximize_symbol", 0},
    {"buttons", "close_button. minimize_button.", nk_names_button},
    {"close_button", "close_button.", nk_names_button},
    {"minimize_button", "minimize_button.", nk_names_button}, NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_panel[] = {
    NK_NAME_BORDER, NK_NAME(padding), NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_tooltip[] = {
    NK_NAME_BORDER, NK_NAME(padding), NK_NAME(origin), NK_NAME(offset),
    NK_NAME(delay), NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_window[] = {
    {"background", "fixed_background background", 0},
    {"background_window", "fixed_background", 0},
    {"background_layout", "background", 0},
    NK_NAME_BORDER, NK_NAME(rounding), NK_NAME(padding), NK_NAME(spacing),
    NK_NAME(scaler), NK_NAME(min_size), NK_NAME(scrollbar_size),
    {"row_padding", "min_row_height_padding", 0},
    {"header", "header.", nk_names_header},
    {"panels", "popup_ combo_ contextual_ menu_ group_ tooltip_", nk_names_panel},
    {"popup", "popup_", nk_names_panel}, {"combo", "combo_", nk_names_panel},
    {"contextual", "contextual_", nk_names_panel}, {"menu", "menu_", nk_names_panel},
    {"group", "group_", nk_names_panel}, {"tooltip", "tooltip_", nk_names_tooltip},
    NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_dock_tab[] = {
    {"background", "tab_normal tab_hover tab_active", 0}, {"normal", "tab_normal", 0},
    {"hover", "tab_hover", 0}, {"active", "tab_active", 0}, NK_NAMES_TEXT,
    {"accent", "tab_accent", 0}, NK_NAME(accent_size), {"padding", "tab_padding", 0},
    {"rounding", "tab_rounding", 0}, NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_dock_splitter[] = {
    NK_NAME(hover), NK_NAME(active), NK_NAME(size), NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_dock_float[] = {
    NK_NAME_BORDER, NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_dock_guide[] = {
    {"background", "normal hover", 0}, NK_NAME(normal), NK_NAME(hover),
    {"border", "border", 0}, {"symbol_color", "symbol", 0}, NK_NAME(size),
    NK_NAME(spacing), NK_NAME(rounding), NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_dock_preview[] = {
    {"background", "preview", 0}, {"border", "preview_border", 0}, NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_dock[] = {
    NK_NAME(background), NK_NAME(bar), NK_NAME_BORDER,
    {"tab", "", nk_names_dock_tab}, {"pin", "pin_normal pin_hover", 0},
    NK_NAME(pin_normal), NK_NAME(pin_hover),
    {"splitter", "splitter_", nk_names_dock_splitter},
    {"float", "float_", nk_names_dock_float}, {"guide", "guide_", nk_names_dock_guide},
    {"preview", "", nk_names_dock_preview}, NK_NAME(min_size), NK_NAME(edge_share),
    NK_NAME(drag_distance), NK_NAME(slide_time), NK_NAME(hide_delay), NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_focus[] = {
    {"border", "border color", 0}, NK_NAME(rounding), NK_NAME(spacing), NK_NAME_LAST
};
NK_GLOBAL const struct nk_style_name nk_names_style[] = {
    {"text", "text.", nk_names_text},
    {"link", "link.", nk_names_link},
    {"button", "button.", nk_names_button},
    {"contextual_button", "contextual_button.", nk_names_button},
    {"menu_button", "menu_button.", nk_names_button},
    {"checkbox", "checkbox.", nk_names_toggle},
    {"option", "option.", nk_names_toggle},
    {"selectable", "selectable.", nk_names_selectable},
    {"scrollbars", "scrollh. scrollv.", nk_names_scrollbar},
    {"scrollbar_horizontal", "scrollh.", nk_names_scrollbar},
    {"scrollbar_vertical", "scrollv.", nk_names_scrollbar},
    {"slider", "slider.", nk_names_slider},
    {"knob", "knob.", nk_names_knob},
    {"progress", "progress.", nk_names_progress},
    {"edit", "edit.", nk_names_edit},
    {"property", "property.", nk_names_property},
    {"chart", "chart.", nk_names_chart},
    {"tree", "tab.", nk_names_tree},
    {"combo", "combo.", nk_names_combo},
    {"window", "window.", nk_names_window},
    {"dock", "dock.", nk_names_dock},
    {"focus", "focus.", nk_names_focus},
    NK_NAME_LAST
};

#undef NK_NAME
#undef NK_NAME_LAST
#undef NK_NAMES_STATES
#undef NK_NAMES_TEXT
#undef NK_NAMES_LABEL
#undef NK_NAME_BORDER
#undef NK_NAMES_FACTORS
#undef NK_NAMES_BUTTONS
#undef NK_NAMES_ENDS

/* The colors of nk_style_from_table(), in the order of enum nk_style_colors. */
NK_GLOBAL const char *const nk_names_colors[] = {
    "text", "window", "header", "border", "button", "button_hover", "button_active",
    "toggle", "toggle_hover", "toggle_mark", "select", "selected", "slider",
    "slider_handle", "slider_handle_hover", "slider_handle_active", "property",
    "edit", "caret", "combo", "chart", "chart_color", "chart_selected", "scrollbar",
    "scrollbar_handle", "scrollbar_handle_hover", "scrollbar_handle_active", "tree",
    "knob", "knob_mark", "knob_mark_hover", "knob_mark_active"
};
/* does not compile when a color has no name */
typedef char nk_check_color_names[
    (NK_LEN(nk_names_colors) == NK_COLOR_COUNT) ? 1 : -1];

NK_API const char*
nk_style_color_name(enum nk_style_colors color)
{
    if ((int)color < 0 || color >= NK_COLOR_COUNT) return "";
    return nk_names_colors[color];
}

/* ----------------------------------------------------------------- blocks */

/* The whole style, where every name is a part. */
NK_LIB void
nk_sheet_top(struct nk_sheet_block *block)
{
    block->names = nk_names_style;
    block->count = 1;
    block->tops = 0;
    block->at[0][0] = 0;
}
NK_LIB const struct nk_style_name*
nk_sheet_find(const struct nk_sheet_block *block, struct nk_style_word word)
{
    const struct nk_style_name *name;
    for (name = block->names; name->name; ++name)
        if (nk_style_word_is(word, name->name)) return name;
    return 0;
}
/* The word number "index" of a text with blanks in between. */
NK_INTERN struct nk_style_word
nk_sheet_word(const char *text, int index)
{
    struct nk_style_word word;
    word.text = text;
    word.len = 0;
    for (;;) {
        while (word.text[word.len] && word.text[word.len] != ' ') word.len++;
        if (!index--) return word;
        word.text += word.len;
        word.len = 0;
        if (!*word.text) return word;
        word.text++;
    }
}
NK_INTERN int
nk_sheet_count_words(const char *text)
{
    int count = 1;
    for (; *text; ++text) count += *text == ' ';
    return count;
}
/* The beginnings of the members of a part, for each beginning of its owner. */
NK_LIB void
nk_sheet_enter(const struct nk_sheet_block *owner, const struct nk_style_name *part,
    struct nk_sheet_block *block)
{
    const int words = nk_sheet_count_words(part->members);
    int i, k, n;
    NK_ASSERT(owner->count * words <= NK_SHEET_GROUP);
    block->names = part->part;
    block->count = owner->count * words;
    block->tops = owner->tops ? owner->tops : words;
    for (i = 0; i < block->count; ++i) {
        const char *from = owner->at[i / words];
        const struct nk_style_word word = nk_sheet_word(part->members, i % words);
        for (n = 0; from[n]; ++n) block->at[i][n] = from[n];
        for (k = 0; k < word.len; ++k) block->at[i][n++] = word.text[k];
        block->at[i][n] = 0;
    }
}
NK_LIB int
nk_sheet_count_members(const struct nk_sheet_block *block, const struct nk_style_name *name)
{
    return block->count * nk_sheet_count_words(name->members);
}
/* The members behind a name, one after the other. Returns its number in the
 * style, -1 behind the last one. */
NK_LIB int
nk_sheet_member(const struct nk_sheet_block *block, const struct nk_style_name *name,
    int index, struct nk_style *style, struct nk_style_value *value)
{
    char full[NK_STYLE_NAME_SIZE];
    const int words = nk_sheet_count_words(name->members);
    struct nk_style_word word;
    const char *from;
    int n, k, member = -1;
    if (index < 0 || index >= block->count * words) return -1;
    from = block->at[index / words];
    word = nk_sheet_word(name->members, index % words);
    for (n = 0; from[n]; ++n) full[n] = from[n];
    for (k = 0; k < word.len; ++k) full[n++] = word.text[k];
    member = nk_style_find_member(style, full, n, value);
    NK_ASSERT(member >= 0); /* a mistake in the tables above */
    return member;
}
/* Finds "slider.handle" or, with a name, "slider.handle.hover". */
NK_LIB nk_bool
nk_sheet_find_path(struct nk_style_word path, struct nk_sheet_block *block,
    const struct nk_style_name **name)
{
    struct nk_sheet_block owner;
    if (name) *name = 0;
    nk_sheet_top(block);
    while (path.len) {
        const struct nk_style_name *found;
        struct nk_style_word word = path;
        for (word.len = 0; word.len < path.len && path.text[word.len] != '.';) word.len++;
        if ((name && *name) || !word.len || word.len + 1 == path.len) return nk_false;
        found = nk_sheet_find(block, word);
        if (!found) return nk_false;
        if (found->part) {
            owner = *block;
            nk_sheet_enter(&owner, found, block);
        } else if (name) *name = found;
        else return nk_false;
        if (word.len == path.len) break;
        path.text += word.len + 1;
        path.len -= word.len + 1;
    }
    return !name || *name;
}

/* ---------------------------------------------------------- all the names */

/* Parts of the same kind have the same number. */
NK_INTERN int
nk_sheet_kind(const struct nk_style_name *names)
{
    NK_STORAGE const struct nk_style_name *const kinds[] = {
        nk_names_button, nk_names_toggle, nk_names_scrollbar, nk_names_scrollbar_handle,
        nk_names_edit, nk_names_panel};
    int i;
    for (i = 0; i < (int)NK_LEN(kinds); ++i) if (kinds[i] == names) return i;
    return -1; /* the only one of its kind */
}

struct nk_sheet_search {int index; struct nk_style_entry *entry;};

NK_INTERN nk_bool
nk_sheet_search_names(struct nk_sheet_search *search, const struct nk_sheet_block *block,
    int len, int depth)
{
    const struct nk_style_name *name;
    struct nk_style_entry *entry = search->entry;
    struct nk_sheet_block inside;
    struct nk_style_value value;
    int i, n;
    for (name = block->names; name->name; ++name) {
        for (n = len, i = 0; name->name[i]; ++i) entry->name[n++] = name->name[i];
        entry->name[n] = 0;
        if (!search->index--) {
            entry->depth = depth;
            entry->is_part = name->part != 0;
            entry->count = nk_sheet_count_members(block, name);
            entry->type = NK_STYLE_VALUE_NONE;
            entry->kind = -1; /* nothing else is like it */
            if (name->part) {
                entry->kind = nk_sheet_kind(name->part);
                return nk_true;
            }
            if (nk_style_word_is(nk_sheet_text_word(name->name), "border")) return nk_true;
            nk_sheet_member(block, name, 0, 0, &value);
            entry->type = value.type;
            return nk_true;
        }
        if (!name->part) continue;
        nk_sheet_enter(block, name, &inside);
        entry->name[n++] = '.';
        if (nk_sheet_search_names(search, &inside, n, depth + 1)) return nk_true;
    }
    return nk_false;
}
NK_API nk_bool
nk_style_get_entry(int index, struct nk_style_entry *entry)
{
    struct nk_sheet_search search;
    struct nk_sheet_block top;
    NK_ASSERT(entry);
    if (!entry || index < 0) return nk_false;
    search.index = index;
    search.entry = entry;
    nk_sheet_top(&top);
    return nk_sheet_search_names(&search, &top, 0, 0);
}
NK_API nk_bool
nk_style_entry_value(struct nk_style *style, const char *name, int index,
    struct nk_style_value *value)
{
    struct nk_sheet_block block;
    const struct nk_style_name *found;
    NK_ASSERT(style);
    NK_ASSERT(value);
    if (!style || !name || !value ||
        !nk_sheet_find_path(nk_sheet_text_word(name), &block, &found)) return nk_false;
    return nk_sheet_member(&block, found, index, style, value) >= 0;
}
