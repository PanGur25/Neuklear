/* The window of the style editor. */

/* "scrollbar_vertical" becomes "Scrollbar vertical". */
static void
nkse_title(char *title, const char *name)
{
    int i;
    for (i = 0; name[i]; ++i) title[i] = (char)(name[i] == '_' ? ' ' : name[i]);
    title[i] = 0;
    if (title[0] >= 'a' && title[0] <= 'z') title[0] = (char)(title[0] - 'a' + 'A');
}

/* ------------------------------------------------------------------- the look */

/* The part that a part takes its values from. */
static void
nkse_like(struct nk_context *ctx, struct nk_style_editor *e, const struct nk_style_entry *part)
{
    char path[NK_STYLE_NAME_SIZE + 8], now[NK_STYLE_EDITOR_VALUE];
    int i;
    for (i = 0; i < e->entry_count; ++i) /* there may be no other of its kind */
        if (e->entries[i].is_part && e->entries[i].kind == part->kind &&
            &e->entries[i] != part) break;
    if (i == e->entry_count) return;
    sprintf(path, "%s.like", part->name);
    nkse_get(e, path, now);
    nk_layout_row_begin(ctx, NK_DYNAMIC, nkse_row(ctx), 2);
    nk_layout_row_push(ctx, NKSE_LABEL);
    nk_label(ctx, "like", NK_TEXT_LEFT);
    nk_layout_row_push(ctx, 1 - NKSE_LABEL);
    if (nk_combo_begin_label(ctx, now[0] ? now : "-", nk_vec2(260, 300))) {
        nk_layout_row_dynamic(ctx, nkse_row(ctx), 1);
        if (nk_combo_item_label(ctx, "-", NK_TEXT_LEFT) && now[0]) nkse_set(e, path, 0);
        for (i = 0; i < e->entry_count; ++i) {
            const struct nk_style_entry *entry = &e->entries[i];
            if (!entry->is_part || entry->kind != part->kind || entry == part) continue;
            if (nk_combo_item_label(ctx, entry->name, NK_TEXT_LEFT)) nkse_set(e, path, entry->name);
        }
        nk_combo_end(ctx);
    }
    nk_layout_row_end(ctx);
}
static void
nkse_entry(struct nk_context *ctx, struct nk_style_editor *e, const struct nk_style_entry *entry,
    const char *label)
{
    struct nk_style_value value, color, width;
    nk_bool has_color = nk_false, has_width = nk_false;
    int i;
    if (entry->type != NK_STYLE_VALUE_NONE) {
        if (nk_style_entry_value(&e->style, entry->name, 0, &value))
            nkse_value(ctx, e, entry->name, label, &value);
        return;
    }
    for (i = 0; nk_style_entry_value(&e->style, entry->name, i, &value); ++i) {
        if (nk_style_value_color(&value) && !has_color) {
            color = value;
            has_color = nk_true;
        } else if (value.type == NK_STYLE_VALUE_NUMBER && !has_width) {
            width = value;
            has_width = nk_true;
        }
    }
    nkse_border(ctx, e, entry->name, label, has_width ? &width : 0, has_color ? &color : 0);
}
/* The values of a part and a node for every part in it. Returns the place behind. */
static int
nkse_part(struct nk_context *ctx, struct nk_style_editor *e, int index)
{
    const struct nk_style_entry *part = &e->entries[index];
    const char *own = strrchr(part->name, '.');
    char title[NK_STYLE_NAME_SIZE];
    int at = index + 1;
    nkse_title(title, own ? own + 1 : part->name);
    if (!nk_tree_push_id(ctx, part->depth ? NK_TREE_NODE : NK_TREE_TAB, title,
        NK_MINIMIZED, index)) {
        while (at < e->entry_count && e->entries[at].depth > part->depth) ++at;
        return at;
    }
    nkse_like(ctx, e, part);
    while (at < e->entry_count && e->entries[at].depth > part->depth) {
        const struct nk_style_entry *entry = &e->entries[at];
        if (entry->is_part) at = nkse_part(ctx, e, at);
        else {
            nkse_entry(ctx, e, entry, strrchr(entry->name, '.') + 1);
            ++at;
        }
    }
    nk_tree_pop(ctx);
    return at;
}

/* ------------------------------------------------------------------ the colors */

static void
nkse_color_rows(struct nk_context *ctx, struct nk_style_editor *e, nk_bool classic)
{
    int i;
    for (i = 0; i < e->color_count; ++i) {
        char path[NK_STYLE_NAME_SIZE + 8];
        struct nk_style_value value;
        if ((e->colors[i].layer < 0) != classic) continue;
        sprintf(path, "colors.%s", e->colors[i].name);
        value.name[0] = 0;
        value.type = NK_STYLE_VALUE_COLOR;
        value.data = &e->colors[i].color;
        nkse_value(ctx, e, path, e->colors[i].name, &value);
    }
}
/* A name for the language: letters, digits and _, no digit in front. */
static nk_bool
nkse_is_color_name(const struct nk_style_editor *e, const char *name)
{
    int i;
    if (!name[0] || (name[0] >= '0' && name[0] <= '9') || !strcmp(name, "transparent"))
        return nk_false;
    for (i = 0; name[i]; ++i)
        if ((name[i] < 'a' || name[i] > 'z') && (name[i] < 'A' || name[i] > 'Z') &&
            (name[i] < '0' || name[i] > '9') && name[i] != '_') return nk_false;
    for (i = 0; i < e->color_count; ++i)
        if (!strcmp(e->colors[i].name, name)) return nk_false;
    return nk_true;
}
/* Colors with a name: a change goes to all places where it is used. */
static void
nkse_colors(struct nk_context *ctx, struct nk_style_editor *e)
{
    if (nk_tree_push(ctx, NK_TREE_TAB, "Colors", NK_MAXIMIZED)) {
        nk_bool good;
        nkse_color_rows(ctx, e, nk_false);
        good = nkse_is_color_name(e, e->new_color);
        nk_layout_row_dynamic(ctx, nkse_row(ctx), 2);
        nk_edit_string_zero_terminated(ctx, NK_EDIT_FIELD, e->new_color,
            sizeof(e->new_color), nk_filter_default);
        if (!good) nk_widget_disable_begin(ctx);
        if (nk_button_label(ctx, "Add color") && good) {
            char path[NK_STYLE_NAME_SIZE + 8];
            sprintf(path, "colors.%s", e->new_color);
            if (nkse_set(e, path, "#808080")) e->new_color[0] = 0;
        }
        nk_widget_disable_end(ctx);
        nk_tree_pop(ctx);
    }
    if (nk_tree_push(ctx, NK_TREE_TAB, "Colors of the classic look", NK_MINIMIZED)) {
        nkse_color_rows(ctx, e, nk_true);
        nk_tree_pop(ctx);
    }
}

/* -------------------------------------------------------- programs and modules */

static void
nkse_program(struct nk_context *ctx, struct nk_style_editor *e, const struct nk_style_own *own,
    int id)
{
    const struct nk_style_own_value *known;
    char title[NK_STYLE_NAME_SIZE], path[2 * NK_STYLE_NAME_SIZE + 16];
    nkse_title(title, own->name);
    if (!nk_tree_push_id(ctx, NK_TREE_TAB, title, NK_MINIMIZED, id)) return;
    for (known = own->values; known->name; ++known) {
        /* every row anew: the one before may have changed the text */
        char *values = nkse_own_values(e, own);
        struct nk_style_value value;
        if (!values) break;
        value.name[0] = 0;
        value.type = known->type;
        value.data = values + known->offset;
        sprintf(path, "%s %s.%s", own->is_module ? "module" : "program", own->name, known->name);
        nkse_value(ctx, e, path, known->name, &value);
    }
    nk_tree_pop(ctx);
}
static nk_bool
nkse_name(const struct nk_style_editor *e, const char *block, int index, char *name)
{
    nk_size len;
    const char *text = nkse_text(e, &len);
    return nk_style_sheet_name(text, len, block, index, name);
}
static void
nkse_programs(struct nk_context *ctx, struct nk_style_editor *e)
{
    const struct nk_style_own *own;
    char block[NK_STYLE_NAME_SIZE], name[NK_STYLE_NAME_SIZE];
    int i, k;
    for (i = 0; (own = nk_style_get_own(ctx, i)) != 0; ++i) nkse_program(ctx, e, own, i);
    for (i = 0; nkse_name(e, "", i, block); ++i) {
        char title[NK_STYLE_NAME_SIZE], path[2 * NK_STYLE_NAME_SIZE];
        if (!nkse_is_own(block)) continue;
        for (k = 0; (own = nk_style_get_own(ctx, k)) != 0; ++k)
            if (!strcmp(own->name, strchr(block, ' ') + 1)) break;
        if (own) continue;
        nkse_title(title, block);
        if (!nk_tree_push_id(ctx, NK_TREE_TAB, title, NK_MINIMIZED, NK_STYLE_OWN_MAX + i)) continue;
        for (k = 0; nkse_name(e, block, k, name); ++k) {
            sprintf(path, "%s.%s", block, name);
            nkse_unknown(ctx, e, path, name);
        }
        nk_tree_pop(ctx);
    }
}

/* --------------------------------------------------------------- the window */

/* The ready-made style that this one stands on. */
static void
nkse_base(struct nk_context *ctx, struct nk_style_editor *e)
{
    char now[NK_STYLE_EDITOR_VALUE];
    int i;
    if (!e->bases.find) return;
    if (!nkse_get(e, "base", now)) strcpy(now, "classic");
    nk_layout_row_begin(ctx, NK_DYNAMIC, nkse_row(ctx), 2);
    nk_layout_row_push(ctx, NKSE_LABEL);
    nk_label(ctx, "Based on", NK_TEXT_LEFT);
    nk_layout_row_push(ctx, 1 - NKSE_LABEL);
    if (nk_combo_begin_label(ctx, now, nk_vec2(nk_widget_width(ctx), 300))) {
        nk_layout_row_dynamic(ctx, nkse_row(ctx), 1);
        for (i = 0; i < e->name_count; ++i) {
            if (i && !strcmp(e->names[i], e->current)) continue;
            if (nk_combo_item_label(ctx, e->names[i], NK_TEXT_LEFT) && strcmp(e->names[i], now))
                nkse_set(e, "base", e->names[i]);
        }
        nk_combo_end(ctx);
    }
    nk_layout_row_end(ctx);
}
static enum nk_style_editor_request
nkse_files(struct nk_context *ctx, struct nk_style_editor *e)
{
    enum nk_style_editor_request request = NK_STYLE_EDITOR_NOTHING;
    const float row = nkse_row(ctx);
    char title[NK_STYLE_EDITOR_NAME + 2];
    int i;
    sprintf(title, "%s%s", e->current, e->changed ? " *" : "");

    nk_layout_row_dynamic(ctx, row, 1);
    if (nk_combo_begin_label(ctx, title, nk_vec2(nk_widget_width(ctx), 300))) {
        nk_layout_row_dynamic(ctx, row, 1);
        for (i = 0; i < e->name_count; ++i) {
            if (!nk_combo_item_label(ctx, e->names[i], NK_TEXT_LEFT)) continue;
            strcpy(e->wanted, e->names[i]);
            request = NK_STYLE_EDITOR_LOAD;
        }
        nk_combo_end(ctx);
    }
    nk_layout_row_dynamic(ctx, row, 2);
    if (!e->changed) nk_widget_disable_begin(ctx);
    if (nk_button_label(ctx, "Revert") && e->changed) {
        strcpy(e->wanted, e->current);
        request = NK_STYLE_EDITOR_LOAD;
    }
    if (e->fixed) nk_widget_disable_begin(ctx);
    if (nk_button_label(ctx, "Save") && e->changed && !e->fixed)
        request = NK_STYLE_EDITOR_SAVE;
    nk_widget_disable_end(ctx);

    nk_edit_string_zero_terminated(ctx, NK_EDIT_FIELD, e->typed,
        NK_STYLE_EDITOR_NAME, nk_filter_default);
    if (!e->typed[0]) nk_widget_disable_begin(ctx);
    if (nk_button_label(ctx, "Save as") && e->typed[0]) {
        strcpy(e->wanted, e->typed);
        request = NK_STYLE_EDITOR_SAVE_AS;
    }
    nk_widget_disable_end(ctx);
    /* always there: nothing may move while the mouse changes a value */
    nk_layout_row_dynamic(ctx, 2 * row, 1);
    nk_label_wrap(ctx, e->message[0] ? e->message : !e->fixed ? "" :
        "This style comes with the program: save changes under a name of your own.");
    return request;
}
NK_API enum nk_style_editor_request
nk_style_editor_show(struct nk_context *ctx, struct nk_style_editor *e)
{
    enum nk_style_editor_request request;
    int i;
    if (!e->entries) nk_style_editor_take(e, ctx);
    if (!e->entries) return NK_STYLE_EDITOR_NOTHING;
    nkse_sync(e);
    if (e->touched[0] && !nk_input_is_mouse_down(&ctx->input, NK_BUTTON_LEFT)) nkse_tidy(e);
    nkse_know_programs(e, ctx);
    request = nkse_files(ctx, e);
    nkse_base(ctx, e);
    nkse_colors(ctx, e);
    for (i = 0; i < e->entry_count;) i = nkse_part(ctx, e, i);
    nkse_programs(ctx, e);
    return request;
}
