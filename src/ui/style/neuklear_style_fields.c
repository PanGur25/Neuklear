#include "../../neuklear.h"
#include "../../neuklear_internal.h"

/* ===============================================================
 *
 *                          STYLE FIELDS
 *
 * Everything in struct nk_style that is stored in a style file, under the name
 * of the member: "button.padding", "window.header.align". A new member has to
 * be added here as well. Fonts, cursors and callbacks belong to the program
 * and are left out.
 * ===============================================================*/
struct nk_style_field {
    const char *name;
    enum nk_style_value_type type;
    nk_ptr offset;
    const struct nk_style_field *parts; /* of a member that is a struct itself */
};
#define NK_STYLE_FIELD(owner, name, type) \
    {#name, NK_STYLE_VALUE_##type, NK_OFFSETOF(struct owner, name), 0}
#define NK_STYLE_PART(owner, name, fields) \
    {#name, NK_STYLE_VALUE_NONE, NK_OFFSETOF(struct owner, name), fields}
#define NK_STYLE_LAST {0, NK_STYLE_VALUE_NONE, 0, 0}

NK_GLOBAL const struct nk_style_field nk_style_text_fields[] = {
    NK_STYLE_FIELD(nk_style_text, color, COLOR),
    NK_STYLE_FIELD(nk_style_text, padding, PAIR),
    NK_STYLE_FIELD(nk_style_text, color_factor, FACTOR),
    NK_STYLE_FIELD(nk_style_text, disabled_factor, FACTOR),
    NK_STYLE_LAST
};
NK_GLOBAL const struct nk_style_field nk_style_link_fields[] = {
    NK_STYLE_FIELD(nk_style_link, text_normal, COLOR),
    NK_STYLE_FIELD(nk_style_link, text_hover, COLOR),
    NK_STYLE_FIELD(nk_style_link, text_active, COLOR),
    NK_STYLE_FIELD(nk_style_link, underline, UNDERLINE),
    NK_STYLE_FIELD(nk_style_link, underline_thickness, NUMBER),
    NK_STYLE_FIELD(nk_style_link, padding, PAIR),
    NK_STYLE_FIELD(nk_style_link, touch_padding, PAIR),
    NK_STYLE_FIELD(nk_style_link, color_factor, FACTOR),
    NK_STYLE_FIELD(nk_style_link, disabled_factor, FACTOR),
    NK_STYLE_LAST
};
NK_GLOBAL const struct nk_style_field nk_style_button_fields[] = {
    NK_STYLE_FIELD(nk_style_button, normal, ITEM),
    NK_STYLE_FIELD(nk_style_button, hover, ITEM),
    NK_STYLE_FIELD(nk_style_button, active, ITEM),
    NK_STYLE_FIELD(nk_style_button, border_color, COLOR),
    NK_STYLE_FIELD(nk_style_button, color_factor_background, FACTOR),
    NK_STYLE_FIELD(nk_style_button, text_background, COLOR),
    NK_STYLE_FIELD(nk_style_button, text_normal, COLOR),
    NK_STYLE_FIELD(nk_style_button, text_hover, COLOR),
    NK_STYLE_FIELD(nk_style_button, text_active, COLOR),
    NK_STYLE_FIELD(nk_style_button, text_alignment, TEXT_ALIGN),
    NK_STYLE_FIELD(nk_style_button, color_factor_text, FACTOR),
    NK_STYLE_FIELD(nk_style_button, border, NUMBER),
    NK_STYLE_FIELD(nk_style_button, rounding, NUMBER),
    NK_STYLE_FIELD(nk_style_button, padding, PAIR),
    NK_STYLE_FIELD(nk_style_button, image_padding, PAIR),
    NK_STYLE_FIELD(nk_style_button, touch_padding, PAIR),
    NK_STYLE_FIELD(nk_style_button, disabled_factor, FACTOR),
    NK_STYLE_LAST
};
NK_GLOBAL const struct nk_style_field nk_style_toggle_fields[] = {
    NK_STYLE_FIELD(nk_style_toggle, normal, ITEM),
    NK_STYLE_FIELD(nk_style_toggle, hover, ITEM),
    NK_STYLE_FIELD(nk_style_toggle, active, ITEM),
    NK_STYLE_FIELD(nk_style_toggle, border_color, COLOR),
    NK_STYLE_FIELD(nk_style_toggle, cursor_normal, ITEM),
    NK_STYLE_FIELD(nk_style_toggle, cursor_hover, ITEM),
    NK_STYLE_FIELD(nk_style_toggle, symbol, SYMBOL),
    NK_STYLE_FIELD(nk_style_toggle, symbol_color, COLOR),
    NK_STYLE_FIELD(nk_style_toggle, text_normal, COLOR),
    NK_STYLE_FIELD(nk_style_toggle, text_hover, COLOR),
    NK_STYLE_FIELD(nk_style_toggle, text_active, COLOR),
    NK_STYLE_FIELD(nk_style_toggle, text_background, COLOR),
    NK_STYLE_FIELD(nk_style_toggle, text_alignment, TEXT_ALIGN),
    NK_STYLE_FIELD(nk_style_toggle, padding, PAIR),
    NK_STYLE_FIELD(nk_style_toggle, touch_padding, PAIR),
    NK_STYLE_FIELD(nk_style_toggle, spacing, NUMBER),
    NK_STYLE_FIELD(nk_style_toggle, border, NUMBER),
    NK_STYLE_FIELD(nk_style_toggle, rounding, NUMBER),
    NK_STYLE_FIELD(nk_style_toggle, color_factor, FACTOR),
    NK_STYLE_FIELD(nk_style_toggle, disabled_factor, FACTOR),
    NK_STYLE_LAST
};
NK_GLOBAL const struct nk_style_field nk_style_selectable_fields[] = {
    NK_STYLE_FIELD(nk_style_selectable, normal, ITEM),
    NK_STYLE_FIELD(nk_style_selectable, hover, ITEM),
    NK_STYLE_FIELD(nk_style_selectable, pressed, ITEM),
    NK_STYLE_FIELD(nk_style_selectable, normal_active, ITEM),
    NK_STYLE_FIELD(nk_style_selectable, hover_active, ITEM),
    NK_STYLE_FIELD(nk_style_selectable, pressed_active, ITEM),
    NK_STYLE_FIELD(nk_style_selectable, text_normal, COLOR),
    NK_STYLE_FIELD(nk_style_selectable, text_hover, COLOR),
    NK_STYLE_FIELD(nk_style_selectable, text_pressed, COLOR),
    NK_STYLE_FIELD(nk_style_selectable, text_normal_active, COLOR),
    NK_STYLE_FIELD(nk_style_selectable, text_hover_active, COLOR),
    NK_STYLE_FIELD(nk_style_selectable, text_pressed_active, COLOR),
    NK_STYLE_FIELD(nk_style_selectable, text_background, COLOR),
    NK_STYLE_FIELD(nk_style_selectable, text_alignment, TEXT_ALIGN),
    NK_STYLE_FIELD(nk_style_selectable, rounding, NUMBER),
    NK_STYLE_FIELD(nk_style_selectable, padding, PAIR),
    NK_STYLE_FIELD(nk_style_selectable, touch_padding, PAIR),
    NK_STYLE_FIELD(nk_style_selectable, image_padding, PAIR),
    NK_STYLE_FIELD(nk_style_selectable, color_factor, FACTOR),
    NK_STYLE_FIELD(nk_style_selectable, disabled_factor, FACTOR),
    NK_STYLE_LAST
};
NK_GLOBAL const struct nk_style_field nk_style_slider_fields[] = {
    NK_STYLE_FIELD(nk_style_slider, normal, ITEM),
    NK_STYLE_FIELD(nk_style_slider, hover, ITEM),
    NK_STYLE_FIELD(nk_style_slider, active, ITEM),
    NK_STYLE_FIELD(nk_style_slider, border_color, COLOR),
    NK_STYLE_FIELD(nk_style_slider, bar_normal, COLOR),
    NK_STYLE_FIELD(nk_style_slider, bar_hover, COLOR),
    NK_STYLE_FIELD(nk_style_slider, bar_active, COLOR),
    NK_STYLE_FIELD(nk_style_slider, bar_filled, COLOR),
    NK_STYLE_FIELD(nk_style_slider, cursor_normal, ITEM),
    NK_STYLE_FIELD(nk_style_slider, cursor_hover, ITEM),
    NK_STYLE_FIELD(nk_style_slider, cursor_active, ITEM),
    NK_STYLE_FIELD(nk_style_slider, border, NUMBER),
    NK_STYLE_FIELD(nk_style_slider, rounding, NUMBER),
    NK_STYLE_FIELD(nk_style_slider, bar_height, NUMBER),
    NK_STYLE_FIELD(nk_style_slider, padding, PAIR),
    NK_STYLE_FIELD(nk_style_slider, spacing, PAIR),
    NK_STYLE_FIELD(nk_style_slider, cursor_size, PAIR),
    NK_STYLE_FIELD(nk_style_slider, color_factor, FACTOR),
    NK_STYLE_FIELD(nk_style_slider, disabled_factor, FACTOR),
    NK_STYLE_FIELD(nk_style_slider, show_buttons, INT),
    NK_STYLE_PART(nk_style_slider, inc_button, nk_style_button_fields),
    NK_STYLE_PART(nk_style_slider, dec_button, nk_style_button_fields),
    NK_STYLE_FIELD(nk_style_slider, inc_symbol, SYMBOL),
    NK_STYLE_FIELD(nk_style_slider, dec_symbol, SYMBOL),
    NK_STYLE_LAST
};
NK_GLOBAL const struct nk_style_field nk_style_knob_fields[] = {
    NK_STYLE_FIELD(nk_style_knob, normal, ITEM),
    NK_STYLE_FIELD(nk_style_knob, hover, ITEM),
    NK_STYLE_FIELD(nk_style_knob, active, ITEM),
    NK_STYLE_FIELD(nk_style_knob, border_color, COLOR),
    NK_STYLE_FIELD(nk_style_knob, knob_normal, COLOR),
    NK_STYLE_FIELD(nk_style_knob, knob_hover, COLOR),
    NK_STYLE_FIELD(nk_style_knob, knob_active, COLOR),
    NK_STYLE_FIELD(nk_style_knob, knob_border_color, COLOR),
    NK_STYLE_FIELD(nk_style_knob, cursor_normal, COLOR),
    NK_STYLE_FIELD(nk_style_knob, cursor_hover, COLOR),
    NK_STYLE_FIELD(nk_style_knob, cursor_active, COLOR),
    NK_STYLE_FIELD(nk_style_knob, border, NUMBER),
    NK_STYLE_FIELD(nk_style_knob, knob_border, NUMBER),
    NK_STYLE_FIELD(nk_style_knob, padding, PAIR),
    NK_STYLE_FIELD(nk_style_knob, spacing, PAIR),
    NK_STYLE_FIELD(nk_style_knob, cursor_width, NUMBER),
    NK_STYLE_FIELD(nk_style_knob, color_factor, FACTOR),
    NK_STYLE_FIELD(nk_style_knob, disabled_factor, FACTOR),
    NK_STYLE_LAST
};
NK_GLOBAL const struct nk_style_field nk_style_progress_fields[] = {
    NK_STYLE_FIELD(nk_style_progress, normal, ITEM),
    NK_STYLE_FIELD(nk_style_progress, hover, ITEM),
    NK_STYLE_FIELD(nk_style_progress, active, ITEM),
    NK_STYLE_FIELD(nk_style_progress, border_color, COLOR),
    NK_STYLE_FIELD(nk_style_progress, cursor_normal, ITEM),
    NK_STYLE_FIELD(nk_style_progress, cursor_hover, ITEM),
    NK_STYLE_FIELD(nk_style_progress, cursor_active, ITEM),
    NK_STYLE_FIELD(nk_style_progress, cursor_border_color, COLOR),
    NK_STYLE_FIELD(nk_style_progress, rounding, NUMBER),
    NK_STYLE_FIELD(nk_style_progress, border, NUMBER),
    NK_STYLE_FIELD(nk_style_progress, cursor_border, NUMBER),
    NK_STYLE_FIELD(nk_style_progress, cursor_rounding, NUMBER),
    NK_STYLE_FIELD(nk_style_progress, padding, PAIR),
    NK_STYLE_FIELD(nk_style_progress, color_factor, FACTOR),
    NK_STYLE_FIELD(nk_style_progress, disabled_factor, FACTOR),
    NK_STYLE_LAST
};
NK_GLOBAL const struct nk_style_field nk_style_scrollbar_fields[] = {
    NK_STYLE_FIELD(nk_style_scrollbar, normal, ITEM),
    NK_STYLE_FIELD(nk_style_scrollbar, hover, ITEM),
    NK_STYLE_FIELD(nk_style_scrollbar, active, ITEM),
    NK_STYLE_FIELD(nk_style_scrollbar, border_color, COLOR),
    NK_STYLE_FIELD(nk_style_scrollbar, cursor_normal, ITEM),
    NK_STYLE_FIELD(nk_style_scrollbar, cursor_hover, ITEM),
    NK_STYLE_FIELD(nk_style_scrollbar, cursor_active, ITEM),
    NK_STYLE_FIELD(nk_style_scrollbar, cursor_border_color, COLOR),
    NK_STYLE_FIELD(nk_style_scrollbar, border, NUMBER),
    NK_STYLE_FIELD(nk_style_scrollbar, rounding, NUMBER),
    NK_STYLE_FIELD(nk_style_scrollbar, border_cursor, NUMBER),
    NK_STYLE_FIELD(nk_style_scrollbar, rounding_cursor, NUMBER),
    NK_STYLE_FIELD(nk_style_scrollbar, padding, PAIR),
    NK_STYLE_FIELD(nk_style_scrollbar, color_factor, FACTOR),
    NK_STYLE_FIELD(nk_style_scrollbar, disabled_factor, FACTOR),
    NK_STYLE_FIELD(nk_style_scrollbar, show_buttons, INT),
    NK_STYLE_PART(nk_style_scrollbar, inc_button, nk_style_button_fields),
    NK_STYLE_PART(nk_style_scrollbar, dec_button, nk_style_button_fields),
    NK_STYLE_FIELD(nk_style_scrollbar, inc_symbol, SYMBOL),
    NK_STYLE_FIELD(nk_style_scrollbar, dec_symbol, SYMBOL),
    NK_STYLE_LAST
};
NK_GLOBAL const struct nk_style_field nk_style_edit_fields[] = {
    NK_STYLE_FIELD(nk_style_edit, normal, ITEM),
    NK_STYLE_FIELD(nk_style_edit, hover, ITEM),
    NK_STYLE_FIELD(nk_style_edit, active, ITEM),
    NK_STYLE_FIELD(nk_style_edit, border_color, COLOR),
    NK_STYLE_PART(nk_style_edit, scrollbar, nk_style_scrollbar_fields),
    NK_STYLE_FIELD(nk_style_edit, cursor_normal, COLOR),
    NK_STYLE_FIELD(nk_style_edit, cursor_hover, COLOR),
    NK_STYLE_FIELD(nk_style_edit, cursor_text_normal, COLOR),
    NK_STYLE_FIELD(nk_style_edit, cursor_text_hover, COLOR),
    NK_STYLE_FIELD(nk_style_edit, text_normal, COLOR),
    NK_STYLE_FIELD(nk_style_edit, text_hover, COLOR),
    NK_STYLE_FIELD(nk_style_edit, text_active, COLOR),
    NK_STYLE_FIELD(nk_style_edit, selected_normal, COLOR),
    NK_STYLE_FIELD(nk_style_edit, selected_hover, COLOR),
    NK_STYLE_FIELD(nk_style_edit, selected_text_normal, COLOR),
    NK_STYLE_FIELD(nk_style_edit, selected_text_hover, COLOR),
    NK_STYLE_FIELD(nk_style_edit, border, NUMBER),
    NK_STYLE_FIELD(nk_style_edit, rounding, NUMBER),
    NK_STYLE_FIELD(nk_style_edit, cursor_size, NUMBER),
    NK_STYLE_FIELD(nk_style_edit, scrollbar_size, PAIR),
    NK_STYLE_FIELD(nk_style_edit, padding, PAIR),
    NK_STYLE_FIELD(nk_style_edit, row_padding, NUMBER),
    NK_STYLE_FIELD(nk_style_edit, color_factor, FACTOR),
    NK_STYLE_FIELD(nk_style_edit, disabled_factor, FACTOR),
    NK_STYLE_LAST
};
NK_GLOBAL const struct nk_style_field nk_style_property_fields[] = {
    NK_STYLE_FIELD(nk_style_property, normal, ITEM),
    NK_STYLE_FIELD(nk_style_property, hover, ITEM),
    NK_STYLE_FIELD(nk_style_property, active, ITEM),
    NK_STYLE_FIELD(nk_style_property, border_color, COLOR),
    NK_STYLE_FIELD(nk_style_property, label_normal, COLOR),
    NK_STYLE_FIELD(nk_style_property, label_hover, COLOR),
    NK_STYLE_FIELD(nk_style_property, label_active, COLOR),
    NK_STYLE_FIELD(nk_style_property, sym_left, SYMBOL),
    NK_STYLE_FIELD(nk_style_property, sym_right, SYMBOL),
    NK_STYLE_FIELD(nk_style_property, border, NUMBER),
    NK_STYLE_FIELD(nk_style_property, rounding, NUMBER),
    NK_STYLE_FIELD(nk_style_property, padding, PAIR),
    NK_STYLE_FIELD(nk_style_property, color_factor, FACTOR),
    NK_STYLE_FIELD(nk_style_property, disabled_factor, FACTOR),
    NK_STYLE_PART(nk_style_property, edit, nk_style_edit_fields),
    NK_STYLE_PART(nk_style_property, inc_button, nk_style_button_fields),
    NK_STYLE_PART(nk_style_property, dec_button, nk_style_button_fields),
    NK_STYLE_LAST
};
NK_GLOBAL const struct nk_style_field nk_style_chart_fields[] = {
    NK_STYLE_FIELD(nk_style_chart, background, ITEM),
    NK_STYLE_FIELD(nk_style_chart, border_color, COLOR),
    NK_STYLE_FIELD(nk_style_chart, selected_color, COLOR),
    NK_STYLE_FIELD(nk_style_chart, color, COLOR),
    NK_STYLE_FIELD(nk_style_chart, border, NUMBER),
    NK_STYLE_FIELD(nk_style_chart, rounding, NUMBER),
    NK_STYLE_FIELD(nk_style_chart, padding, PAIR),
    NK_STYLE_FIELD(nk_style_chart, color_factor, FACTOR),
    NK_STYLE_FIELD(nk_style_chart, disabled_factor, FACTOR),
    NK_STYLE_FIELD(nk_style_chart, show_markers, BOOL),
    NK_STYLE_LAST
};
NK_GLOBAL const struct nk_style_field nk_style_combo_fields[] = {
    NK_STYLE_FIELD(nk_style_combo, normal, ITEM),
    NK_STYLE_FIELD(nk_style_combo, hover, ITEM),
    NK_STYLE_FIELD(nk_style_combo, active, ITEM),
    NK_STYLE_FIELD(nk_style_combo, border_color, COLOR),
    NK_STYLE_FIELD(nk_style_combo, label_normal, COLOR),
    NK_STYLE_FIELD(nk_style_combo, label_hover, COLOR),
    NK_STYLE_FIELD(nk_style_combo, label_active, COLOR),
    NK_STYLE_FIELD(nk_style_combo, symbol_normal, COLOR),
    NK_STYLE_FIELD(nk_style_combo, symbol_hover, COLOR),
    NK_STYLE_FIELD(nk_style_combo, symbol_active, COLOR),
    NK_STYLE_PART(nk_style_combo, button, nk_style_button_fields),
    NK_STYLE_FIELD(nk_style_combo, sym_normal, SYMBOL),
    NK_STYLE_FIELD(nk_style_combo, sym_hover, SYMBOL),
    NK_STYLE_FIELD(nk_style_combo, sym_active, SYMBOL),
    NK_STYLE_FIELD(nk_style_combo, border, NUMBER),
    NK_STYLE_FIELD(nk_style_combo, rounding, NUMBER),
    NK_STYLE_FIELD(nk_style_combo, content_padding, PAIR),
    NK_STYLE_FIELD(nk_style_combo, button_padding, PAIR),
    NK_STYLE_FIELD(nk_style_combo, spacing, PAIR),
    NK_STYLE_FIELD(nk_style_combo, color_factor, FACTOR),
    NK_STYLE_FIELD(nk_style_combo, disabled_factor, FACTOR),
    NK_STYLE_LAST
};
NK_GLOBAL const struct nk_style_field nk_style_tab_fields[] = {
    NK_STYLE_FIELD(nk_style_tab, background, ITEM),
    NK_STYLE_FIELD(nk_style_tab, border_color, COLOR),
    NK_STYLE_FIELD(nk_style_tab, text, COLOR),
    NK_STYLE_PART(nk_style_tab, tab_maximize_button, nk_style_button_fields),
    NK_STYLE_PART(nk_style_tab, tab_minimize_button, nk_style_button_fields),
    NK_STYLE_PART(nk_style_tab, node_maximize_button, nk_style_button_fields),
    NK_STYLE_PART(nk_style_tab, node_minimize_button, nk_style_button_fields),
    NK_STYLE_FIELD(nk_style_tab, sym_minimize, SYMBOL),
    NK_STYLE_FIELD(nk_style_tab, sym_maximize, SYMBOL),
    NK_STYLE_FIELD(nk_style_tab, border, NUMBER),
    NK_STYLE_FIELD(nk_style_tab, rounding, NUMBER),
    NK_STYLE_FIELD(nk_style_tab, indent, NUMBER),
    NK_STYLE_FIELD(nk_style_tab, padding, PAIR),
    NK_STYLE_FIELD(nk_style_tab, spacing, PAIR),
    NK_STYLE_FIELD(nk_style_tab, color_factor, FACTOR),
    NK_STYLE_FIELD(nk_style_tab, disabled_factor, FACTOR),
    NK_STYLE_LAST
};
NK_GLOBAL const struct nk_style_field nk_style_window_header_fields[] = {
    NK_STYLE_FIELD(nk_style_window_header, normal, ITEM),
    NK_STYLE_FIELD(nk_style_window_header, hover, ITEM),
    NK_STYLE_FIELD(nk_style_window_header, active, ITEM),
    NK_STYLE_PART(nk_style_window_header, close_button, nk_style_button_fields),
    NK_STYLE_PART(nk_style_window_header, minimize_button, nk_style_button_fields),
    NK_STYLE_FIELD(nk_style_window_header, close_symbol, SYMBOL),
    NK_STYLE_FIELD(nk_style_window_header, minimize_symbol, SYMBOL),
    NK_STYLE_FIELD(nk_style_window_header, maximize_symbol, SYMBOL),
    NK_STYLE_FIELD(nk_style_window_header, label_normal, COLOR),
    NK_STYLE_FIELD(nk_style_window_header, label_hover, COLOR),
    NK_STYLE_FIELD(nk_style_window_header, label_active, COLOR),
    NK_STYLE_FIELD(nk_style_window_header, align, HEADER_ALIGN),
    NK_STYLE_FIELD(nk_style_window_header, padding, PAIR),
    NK_STYLE_FIELD(nk_style_window_header, label_padding, PAIR),
    NK_STYLE_FIELD(nk_style_window_header, spacing, PAIR),
    NK_STYLE_LAST
};
NK_GLOBAL const struct nk_style_field nk_style_window_fields[] = {
    NK_STYLE_PART(nk_style_window, header, nk_style_window_header_fields),
    NK_STYLE_FIELD(nk_style_window, fixed_background, ITEM),
    NK_STYLE_FIELD(nk_style_window, background, COLOR),
    NK_STYLE_FIELD(nk_style_window, border_color, COLOR),
    NK_STYLE_FIELD(nk_style_window, popup_border_color, COLOR),
    NK_STYLE_FIELD(nk_style_window, combo_border_color, COLOR),
    NK_STYLE_FIELD(nk_style_window, contextual_border_color, COLOR),
    NK_STYLE_FIELD(nk_style_window, menu_border_color, COLOR),
    NK_STYLE_FIELD(nk_style_window, group_border_color, COLOR),
    NK_STYLE_FIELD(nk_style_window, tooltip_border_color, COLOR),
    NK_STYLE_FIELD(nk_style_window, scaler, ITEM),
    NK_STYLE_FIELD(nk_style_window, border, NUMBER),
    NK_STYLE_FIELD(nk_style_window, combo_border, NUMBER),
    NK_STYLE_FIELD(nk_style_window, contextual_border, NUMBER),
    NK_STYLE_FIELD(nk_style_window, menu_border, NUMBER),
    NK_STYLE_FIELD(nk_style_window, group_border, NUMBER),
    NK_STYLE_FIELD(nk_style_window, tooltip_border, NUMBER),
    NK_STYLE_FIELD(nk_style_window, popup_border, NUMBER),
    NK_STYLE_FIELD(nk_style_window, min_row_height_padding, NUMBER),
    NK_STYLE_FIELD(nk_style_window, rounding, NUMBER),
    NK_STYLE_FIELD(nk_style_window, spacing, PAIR),
    NK_STYLE_FIELD(nk_style_window, scrollbar_size, PAIR),
    NK_STYLE_FIELD(nk_style_window, min_size, PAIR),
    NK_STYLE_FIELD(nk_style_window, padding, PAIR),
    NK_STYLE_FIELD(nk_style_window, group_padding, PAIR),
    NK_STYLE_FIELD(nk_style_window, popup_padding, PAIR),
    NK_STYLE_FIELD(nk_style_window, combo_padding, PAIR),
    NK_STYLE_FIELD(nk_style_window, contextual_padding, PAIR),
    NK_STYLE_FIELD(nk_style_window, menu_padding, PAIR),
    NK_STYLE_FIELD(nk_style_window, tooltip_padding, PAIR),
    NK_STYLE_FIELD(nk_style_window, tooltip_origin, TOOLTIP_POS),
    NK_STYLE_FIELD(nk_style_window, tooltip_offset, PAIR),
    NK_STYLE_FIELD(nk_style_window, tooltip_delay, FACTOR),
    NK_STYLE_LAST
};
NK_GLOBAL const struct nk_style_field nk_style_focus_fields[] = {
    NK_STYLE_FIELD(nk_style_focus, color, COLOR),
    NK_STYLE_FIELD(nk_style_focus, border, NUMBER),
    NK_STYLE_FIELD(nk_style_focus, rounding, NUMBER),
    NK_STYLE_FIELD(nk_style_focus, spacing, NUMBER),
    NK_STYLE_LAST
};
NK_GLOBAL const struct nk_style_field nk_style_dock_fields[] = {
    NK_STYLE_FIELD(nk_style_dock, background, COLOR),
    NK_STYLE_FIELD(nk_style_dock, border_color, COLOR),
    NK_STYLE_FIELD(nk_style_dock, splitter_hover, COLOR),
    NK_STYLE_FIELD(nk_style_dock, splitter_active, COLOR),
    NK_STYLE_FIELD(nk_style_dock, float_border_color, COLOR),
    NK_STYLE_FIELD(nk_style_dock, bar, COLOR),
    NK_STYLE_FIELD(nk_style_dock, tab_normal, COLOR),
    NK_STYLE_FIELD(nk_style_dock, tab_hover, COLOR),
    NK_STYLE_FIELD(nk_style_dock, tab_active, COLOR),
    NK_STYLE_FIELD(nk_style_dock, tab_accent, COLOR),
    NK_STYLE_FIELD(nk_style_dock, text_normal, COLOR),
    NK_STYLE_FIELD(nk_style_dock, text_hover, COLOR),
    NK_STYLE_FIELD(nk_style_dock, text_active, COLOR),
    NK_STYLE_FIELD(nk_style_dock, pin_normal, COLOR),
    NK_STYLE_FIELD(nk_style_dock, pin_hover, COLOR),
    NK_STYLE_FIELD(nk_style_dock, guide_normal, COLOR),
    NK_STYLE_FIELD(nk_style_dock, guide_hover, COLOR),
    NK_STYLE_FIELD(nk_style_dock, guide_border, COLOR),
    NK_STYLE_FIELD(nk_style_dock, guide_symbol, COLOR),
    NK_STYLE_FIELD(nk_style_dock, preview, COLOR),
    NK_STYLE_FIELD(nk_style_dock, preview_border, COLOR),
    NK_STYLE_FIELD(nk_style_dock, border, NUMBER),
    NK_STYLE_FIELD(nk_style_dock, float_border, NUMBER),
    NK_STYLE_FIELD(nk_style_dock, splitter_size, NUMBER),
    NK_STYLE_FIELD(nk_style_dock, min_size, PAIR),
    NK_STYLE_FIELD(nk_style_dock, tab_padding, PAIR),
    NK_STYLE_FIELD(nk_style_dock, tab_rounding, NUMBER),
    NK_STYLE_FIELD(nk_style_dock, accent_size, NUMBER),
    NK_STYLE_FIELD(nk_style_dock, guide_size, NUMBER),
    NK_STYLE_FIELD(nk_style_dock, guide_spacing, NUMBER),
    NK_STYLE_FIELD(nk_style_dock, guide_rounding, NUMBER),
    NK_STYLE_FIELD(nk_style_dock, edge_share, FACTOR),
    NK_STYLE_FIELD(nk_style_dock, drag_distance, NUMBER),
    NK_STYLE_FIELD(nk_style_dock, slide_time, FACTOR),
    NK_STYLE_FIELD(nk_style_dock, hide_delay, FACTOR),
    NK_STYLE_LAST
};
NK_GLOBAL const struct nk_style_field nk_style_fields[] = {
    NK_STYLE_PART(nk_style, text, nk_style_text_fields),
    NK_STYLE_PART(nk_style, link, nk_style_link_fields),
    NK_STYLE_PART(nk_style, button, nk_style_button_fields),
    NK_STYLE_PART(nk_style, contextual_button, nk_style_button_fields),
    NK_STYLE_PART(nk_style, menu_button, nk_style_button_fields),
    NK_STYLE_PART(nk_style, option, nk_style_toggle_fields),
    NK_STYLE_PART(nk_style, checkbox, nk_style_toggle_fields),
    NK_STYLE_PART(nk_style, selectable, nk_style_selectable_fields),
    NK_STYLE_PART(nk_style, slider, nk_style_slider_fields),
    NK_STYLE_PART(nk_style, knob, nk_style_knob_fields),
    NK_STYLE_PART(nk_style, progress, nk_style_progress_fields),
    NK_STYLE_PART(nk_style, property, nk_style_property_fields),
    NK_STYLE_PART(nk_style, edit, nk_style_edit_fields),
    NK_STYLE_PART(nk_style, chart, nk_style_chart_fields),
    NK_STYLE_PART(nk_style, scrollh, nk_style_scrollbar_fields),
    NK_STYLE_PART(nk_style, scrollv, nk_style_scrollbar_fields),
    NK_STYLE_PART(nk_style, tab, nk_style_tab_fields),
    NK_STYLE_PART(nk_style, combo, nk_style_combo_fields),
    NK_STYLE_PART(nk_style, window, nk_style_window_fields),
    NK_STYLE_PART(nk_style, dock, nk_style_dock_fields),
    NK_STYLE_PART(nk_style, focus, nk_style_focus_fields),
    NK_STYLE_LAST
};

#undef NK_STYLE_FIELD
#undef NK_STYLE_PART
#undef NK_STYLE_LAST

/* --------------------------------------------------------------- choices */

struct nk_style_choices {const char *const *names; const int *values; int count;};

NK_GLOBAL const char *const nk_style_symbol_names[] = {
    "none", "x", "underscore", "circle-solid", "circle-outline", "rect-solid",
    "rect-outline", "triangle-up", "triangle-down", "triangle-left",
    "triangle-right", "plus", "minus", "triangle-up-outline",
    "triangle-down-outline", "triangle-left-outline", "triangle-right-outline",
    "chevron-up", "chevron-right", "chevron-down", "chevron-left", "hamburger",
    "check", "pin", "pin-lying", "folder", "file", "file-text", "file-font",
    "home", "desktop", "computer", "image", "music", "movie"
};
/* does not compile when a symbol has no name */
typedef char nk_check_symbol_names[
    (NK_LEN(nk_style_symbol_names) == NK_SYMBOL_MAX) ? 1 : -1];

NK_GLOBAL const char *const nk_style_align_names[] = {"none", "left", "center",
    "right", "top-left", "top-center", "top-right", "bottom-left",
    "bottom-center", "bottom-right"};
NK_GLOBAL const int nk_style_align_values[] = {0,
    NK_TEXT_ALIGN_LEFT|NK_TEXT_ALIGN_MIDDLE,
    NK_TEXT_ALIGN_CENTERED|NK_TEXT_ALIGN_MIDDLE,
    NK_TEXT_ALIGN_RIGHT|NK_TEXT_ALIGN_MIDDLE,
    NK_TEXT_ALIGN_LEFT|NK_TEXT_ALIGN_TOP,
    NK_TEXT_ALIGN_CENTERED|NK_TEXT_ALIGN_TOP,
    NK_TEXT_ALIGN_RIGHT|NK_TEXT_ALIGN_TOP,
    NK_TEXT_ALIGN_LEFT|NK_TEXT_ALIGN_BOTTOM,
    NK_TEXT_ALIGN_CENTERED|NK_TEXT_ALIGN_BOTTOM,
    NK_TEXT_ALIGN_RIGHT|NK_TEXT_ALIGN_BOTTOM};
NK_GLOBAL const char *const nk_style_switch_names[] = {"off", "on"};
NK_GLOBAL const char *const nk_style_underline_names[] = {"none", "hover", "always"};
NK_GLOBAL const char *const nk_style_header_align_names[] = {"left", "right"};
NK_GLOBAL const char *const nk_style_tooltip_names[] = {"top-left", "top-center",
    "top-right", "middle-left", "middle-center", "middle-right", "bottom-left",
    "bottom-center", "bottom-right"};

/* Without "values" the names stand in the order of the enumeration. */
NK_INTERN struct nk_style_choices
nk_style_choices_of(enum nk_style_value_type type)
{
    struct nk_style_choices all;
    all.names = 0; all.values = 0; all.count = 0;
    switch (type) {
    case NK_STYLE_VALUE_INT:
    case NK_STYLE_VALUE_BOOL:
        all.names = nk_style_switch_names;
        all.count = NK_LEN(nk_style_switch_names); break;
    case NK_STYLE_VALUE_SYMBOL:
        all.names = nk_style_symbol_names;
        all.count = NK_LEN(nk_style_symbol_names); break;
    case NK_STYLE_VALUE_TEXT_ALIGN:
        all.names = nk_style_align_names;
        all.values = nk_style_align_values;
        all.count = NK_LEN(nk_style_align_names); break;
    case NK_STYLE_VALUE_UNDERLINE:
        all.names = nk_style_underline_names;
        all.count = NK_LEN(nk_style_underline_names); break;
    case NK_STYLE_VALUE_HEADER_ALIGN:
        all.names = nk_style_header_align_names;
        all.count = NK_LEN(nk_style_header_align_names); break;
    case NK_STYLE_VALUE_TOOLTIP_POS:
        all.names = nk_style_tooltip_names;
        all.count = NK_LEN(nk_style_tooltip_names); break;
    case NK_STYLE_VALUE_NONE:
    case NK_STYLE_VALUE_COLOR:
    case NK_STYLE_VALUE_ITEM:
    case NK_STYLE_VALUE_NUMBER:
    case NK_STYLE_VALUE_FACTOR:
    case NK_STYLE_VALUE_PAIR:
    default: break;
    }
    return all;
}
NK_API const char*
nk_style_choice_name(enum nk_style_value_type type, int choice)
{
    const struct nk_style_choices all = nk_style_choices_of(type);
    return choice >= 0 && choice < all.count ? all.names[choice] : 0;
}
NK_API int
nk_style_get_choice(const struct nk_style_value *value)
{
    const struct nk_style_choices all = nk_style_choices_of(value->type);
    int i, number;
    switch (value->type) {
    case NK_STYLE_VALUE_INT: number = *(const int*)value->data != 0; break;
    case NK_STYLE_VALUE_BOOL: number = *(const nk_bool*)value->data != 0; break;
    case NK_STYLE_VALUE_SYMBOL:
        number = (int)*(const enum nk_symbol_type*)value->data; break;
    case NK_STYLE_VALUE_TEXT_ALIGN:
        number = (int)*(const nk_flags*)value->data; break;
    case NK_STYLE_VALUE_UNDERLINE:
        number = (int)*(const enum nk_link_underline*)value->data; break;
    case NK_STYLE_VALUE_HEADER_ALIGN:
        number = (int)*(const enum nk_style_header_align*)value->data; break;
    case NK_STYLE_VALUE_TOOLTIP_POS:
        number = (int)*(const enum nk_tooltip_pos*)value->data; break;
    case NK_STYLE_VALUE_NONE:
    case NK_STYLE_VALUE_COLOR:
    case NK_STYLE_VALUE_ITEM:
    case NK_STYLE_VALUE_NUMBER:
    case NK_STYLE_VALUE_FACTOR:
    case NK_STYLE_VALUE_PAIR:
    default: return -1;
    }
    for (i = 0; i < all.count; ++i)
        if (number == (all.values ? all.values[i] : i)) return i;
    return -1;
}
NK_API void
nk_style_set_choice(const struct nk_style_value *value, int choice)
{
    const struct nk_style_choices all = nk_style_choices_of(value->type);
    int number;
    if (choice < 0 || choice >= all.count) return;
    number = all.values ? all.values[choice] : choice;
    switch (value->type) {
    case NK_STYLE_VALUE_INT: *(int*)value->data = number; break;
    case NK_STYLE_VALUE_BOOL: *(nk_bool*)value->data = number != 0; break;
    case NK_STYLE_VALUE_SYMBOL:
        *(enum nk_symbol_type*)value->data = (enum nk_symbol_type)number; break;
    case NK_STYLE_VALUE_TEXT_ALIGN:
        *(nk_flags*)value->data = (nk_flags)number; break;
    case NK_STYLE_VALUE_UNDERLINE:
        *(enum nk_link_underline*)value->data = (enum nk_link_underline)number; break;
    case NK_STYLE_VALUE_HEADER_ALIGN:
        *(enum nk_style_header_align*)value->data = (enum nk_style_header_align)number; break;
    case NK_STYLE_VALUE_TOOLTIP_POS:
        *(enum nk_tooltip_pos*)value->data = (enum nk_tooltip_pos)number; break;
    case NK_STYLE_VALUE_NONE:
    case NK_STYLE_VALUE_COLOR:
    case NK_STYLE_VALUE_ITEM:
    case NK_STYLE_VALUE_NUMBER:
    case NK_STYLE_VALUE_FACTOR:
    case NK_STYLE_VALUE_PAIR:
    default: break;
    }
}
NK_API struct nk_color*
nk_style_value_color(const struct nk_style_value *value)
{
    struct nk_style_item *item;
    if (value->type == NK_STYLE_VALUE_COLOR) return (struct nk_color*)value->data;
    if (value->type != NK_STYLE_VALUE_ITEM) return 0;
    item = (struct nk_style_item*)value->data;
    return item->type == NK_STYLE_ITEM_COLOR ? &item->data.color : 0;
}

/* ---------------------------------------------------------------- finding */

NK_INTERN int
nk_style_count_fields(const struct nk_style_field *field)
{
    int count = 0;
    for (; field->name; ++field)
        count += field->parts ? nk_style_count_fields(field->parts) : 1;
    return count;
}
NK_INTERN void
nk_style_add_name(struct nk_style_value *value, int *len, const char *name)
{
    if (*len) value->name[(*len)++] = '.';
    while (*name && *len < NK_STYLE_NAME_SIZE - 1) value->name[(*len)++] = *name++;
    value->name[*len] = 0;
}
NK_API nk_bool
nk_style_get_value(struct nk_style *style, int index, struct nk_style_value *value)
{
    const struct nk_style_field *field = nk_style_fields;
    nk_byte *at = (nk_byte*)style;
    int len = 0;
    NK_ASSERT(style);
    NK_ASSERT(value);
    if (!style || !value || index < 0) return nk_false;
    while (field->name) {
        const int count = field->parts ? nk_style_count_fields(field->parts) : 1;
        if (index >= count) {
            index -= count;
            ++field;
            continue;
        }
        nk_style_add_name(value, &len, field->name);
        at += field->offset;
        if (!field->parts) {
            value->type = field->type;
            value->data = at;
            return nk_true;
        }
        field = field->parts;
    }
    return nk_false;
}
/* The number of a member for nk_style_get_value(), -1 if there is none. The type
 * can be asked for without a style. */
NK_LIB int
nk_style_find_member(struct nk_style *style, const char *name, int len,
    struct nk_style_value *value)
{
    const struct nk_style_field *field = nk_style_fields;
    nk_byte *at = (nk_byte*)style;
    int full = 0, index = 0;
    while (field->name) {
        int i = 0;
        while (i < len && field->name[i] && field->name[i] == name[i]) ++i;
        if (field->name[i] || (i < len && name[i] != '.')) {
            index += field->parts ? nk_style_count_fields(field->parts) : 1;
            ++field;
            continue;
        }
        nk_style_add_name(value, &full, field->name);
        if (style) at += field->offset;
        if (!field->parts) {
            value->type = field->type;
            value->data = at;
            return i == len ? index : -1;
        }
        if (i == len) return -1; /* the name of a whole part */
        field = field->parts;
        name += i + 1;
        len -= i + 1;
    }
    return -1;
}
NK_API nk_bool
nk_style_find_value(struct nk_style *style, const char *name, int len,
    struct nk_style_value *value)
{
    NK_ASSERT(style);
    NK_ASSERT(value);
    if (!style || !name || !value) return nk_false;
    return nk_style_find_member(style, name, len, value) >= 0;
}

/* ---------------------------------------------------------------- scaling */

NK_INTERN void
nk_style_scale_fields(nk_byte *owner, const struct nk_style_field *field, float scale)
{
    for (; field->name; ++field) {
        nk_byte *at = owner + field->offset;
        if (field->parts) nk_style_scale_fields(at, field->parts, scale);
        else if (field->type == NK_STYLE_VALUE_NUMBER) *(float*)at *= scale;
        else if (field->type == NK_STYLE_VALUE_PAIR) {
            struct nk_vec2 *pair = (struct nk_vec2*)at;
            pair->x *= scale;
            pair->y *= scale;
        }
    }
}
NK_API void
nk_style_scale(struct nk_style *style, float scale)
{
    NK_ASSERT(style);
    if (style) nk_style_scale_fields((nk_byte*)style, nk_style_fields, scale);
}
