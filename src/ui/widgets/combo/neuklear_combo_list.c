#include "../../../neuklear.h"
#include "../../../neuklear_internal.h"

/* ===============================================================
 *
 *                          LIST OF A COMBO
 *
 * The rows, and whole lists made from texts of the program.
 * ===============================================================*/
NK_API nk_bool
nk_combo_item_text(struct nk_context *ctx, const char *text, int len,nk_flags align)
{
    return nk_contextual_item_text(ctx, text, len, align);
}
NK_API nk_bool
nk_combo_item_label(struct nk_context *ctx, const char *label, nk_flags align)
{
    return nk_contextual_item_label(ctx, label, align);
}
NK_API nk_bool
nk_combo_item_image_text(struct nk_context *ctx, struct nk_image img, const char *text,
    int len, nk_flags alignment)
{
    return nk_contextual_item_image_text(ctx, img, text, len, alignment);
}
NK_API nk_bool
nk_combo_item_image_label(struct nk_context *ctx, struct nk_image img,
    const char *text, nk_flags alignment)
{
    return nk_contextual_item_image_label(ctx, img, text, alignment);
}
NK_API nk_bool
nk_combo_item_symbol_text(struct nk_context *ctx, enum nk_symbol_type sym,
    const char *text, int len, nk_flags alignment)
{
    return nk_contextual_item_symbol_text(ctx, sym, text, len, alignment);
}
NK_API nk_bool
nk_combo_item_symbol_label(struct nk_context *ctx, enum nk_symbol_type sym,
    const char *label, nk_flags alignment)
{
    return nk_contextual_item_symbol_label(ctx, sym, label, alignment);
}
NK_API void nk_combo_end(struct nk_context *ctx)
{
    nk_contextual_end(ctx);
}
NK_API void nk_combo_close(struct nk_context *ctx)
{
    nk_contextual_close(ctx);
}
/* The first entry tells one list from another; the selected one changes. */
NK_INTERN void
nk_combo_name(struct nk_context *ctx, const char *first, int len)
{
    if (ctx->next_id) return;
    nk_item_data(ctx, first, len);
    ctx->next_id = ctx->item_id;
}
NK_API int
nk_combo(struct nk_context *ctx, const char *const *items, int count,
    int selected, int item_height, struct nk_vec2 size)
{
    const int old = selected;
    int i = 0;
    float max_height;

    NK_ASSERT(ctx);
    NK_ASSERT(items);
    NK_ASSERT(ctx->current);
    if (!ctx || !items ||!count)
        return selected;

    max_height = nk_combo_calc_max_height(ctx, count, item_height);
    size.y = NK_MIN(size.y, max_height);
    nk_combo_name(ctx, items[0], nk_strlen(items[0]));
    if (nk_combo_begin_label(ctx, items[selected], size)) {
        nk_layout_row_dynamic(ctx, (float)item_height, 1);
        for (i = 0; i < count; ++i) {
            if (nk_combo_item_label(ctx, items[i], NK_TEXT_LEFT))
                selected = i;
        }
        nk_combo_end(ctx);
    }
    nk_edit_watch(ctx, selected != old, nk_false);
    return selected;
}
NK_API int
nk_combo_separator(struct nk_context *ctx, const char *items_separated_by_separator,
    int separator, int selected, int count, int item_height, struct nk_vec2 size)
{
    const int old = selected;
    int i;
    float max_height;
    const char *current_item;
    const char *iter;
    int length = 0;

    NK_ASSERT(ctx);
    NK_ASSERT(items_separated_by_separator);
    if (!ctx || !items_separated_by_separator)
        return selected;

    max_height = nk_combo_calc_max_height(ctx, count, item_height);
    size.y = NK_MIN(size.y, max_height);

    /* find selected item */
    current_item = items_separated_by_separator;
    while (current_item[length] && current_item[length] != separator) length++;
    nk_combo_name(ctx, current_item, length);
    length = 0;
    for (i = 0; i < count; ++i) {
        iter = current_item;
        while (*iter && *iter != separator) iter++;
        length = (int)(iter - current_item);
        if (i == selected) break;
        current_item = iter + 1;
    }

    if (nk_combo_begin_text(ctx, current_item, length, size)) {
        current_item = items_separated_by_separator;
        nk_layout_row_dynamic(ctx, (float)item_height, 1);
        for (i = 0; i < count; ++i) {
            iter = current_item;
            while (*iter && *iter != separator) iter++;
            length = (int)(iter - current_item);
            if (nk_combo_item_text(ctx, current_item, length, NK_TEXT_LEFT))
                selected = i;
            current_item = current_item + length + 1;
        }
        nk_combo_end(ctx);
    }
    nk_edit_watch(ctx, selected != old, nk_false);
    return selected;
}
NK_API int
nk_combo_string(struct nk_context *ctx, const char *items_separated_by_zeros,
    int selected, int count, int item_height, struct nk_vec2 size)
{
    return nk_combo_separator(ctx, items_separated_by_zeros, '\0', selected, count, item_height, size);
}
NK_API int
nk_combo_callback(struct nk_context *ctx, void(*item_getter)(void*, int, const char**),
    void *userdata, int selected, int count, int item_height, struct nk_vec2 size)
{
    const int old = selected;
    int i;
    float max_height;
    const char *item;

    NK_ASSERT(ctx);
    NK_ASSERT(item_getter);
    if (!ctx || !item_getter)
        return selected;

    max_height = nk_combo_calc_max_height(ctx, count, item_height);
    size.y = NK_MIN(size.y, max_height);

    item_getter(userdata, 0, &item);
    nk_combo_name(ctx, item, nk_strlen(item));
    item_getter(userdata, selected, &item);
    if (nk_combo_begin_label(ctx, item, size)) {
        nk_layout_row_dynamic(ctx, (float)item_height, 1);
        for (i = 0; i < count; ++i) {
            item_getter(userdata, i, &item);
            if (nk_combo_item_label(ctx, item, NK_TEXT_LEFT))
                selected = i;
        }
        nk_combo_end(ctx);
    }
    nk_edit_watch(ctx, selected != old, nk_false);
    return selected;
}
NK_API nk_bool
nk_combobox(struct nk_context *ctx, const char *const *items, int count,
    int *selected, int item_height, struct nk_vec2 size)
{
    int tmp = *selected;
    *selected = nk_combo(ctx, items, count, *selected, item_height, size);
    return tmp != *selected;
}
NK_API nk_bool
nk_combobox_string(struct nk_context *ctx, const char *items_separated_by_zeros,
    int *selected, int count, int item_height, struct nk_vec2 size)
{
    int tmp = *selected;
    *selected = nk_combo_string(ctx, items_separated_by_zeros, *selected, count, item_height, size);
    return tmp != *selected;
}
NK_API nk_bool
nk_combobox_separator(struct nk_context *ctx, const char *items_separated_by_separator,
    int separator, int *selected, int count, int item_height, struct nk_vec2 size)
{
    int tmp = *selected;
    *selected = nk_combo_separator(ctx, items_separated_by_separator, separator,
                                    *selected, count, item_height, size);
    return tmp != *selected;
}
NK_API nk_bool
nk_combobox_callback(struct nk_context *ctx,
    void(*item_getter)(void* data, int id, const char **out_text),
    void *userdata, int *selected, int count, int item_height, struct nk_vec2 size)
{
    int tmp = *selected;
    *selected = nk_combo_callback(ctx, item_getter, userdata,  *selected, count, item_height, size);
    return tmp != *selected;
}
