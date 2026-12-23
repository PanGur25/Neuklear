/* The window of the style editor. */

/* ---------------------------------------------------------------- the copy */

static void
nkse_find_colors(struct nk_style_editor *e)
{
    int i, k;
    e->palette_count = 0;
    for (i = 0; i < e->value_count; ++i) {
        const struct nk_color *color = nk_style_value_color(&e->values[i]);
        e->palette_index[i] = -1;
        if (!color || !color->a) continue; /* what is invisible stays so */
        for (k = 0; k < e->palette_count; ++k)
            if (!memcmp(&e->palette[k], color, sizeof(*color))) break;
        if (k == e->palette_count) {
            e->palette[k] = *color;
            e->palette_count++;
        }
        e->palette_index[i] = k;
    }
}

/* Call it at the start and whenever another style has been loaded. */
NK_API void
nk_style_editor_take(struct nk_style_editor *e, const struct nk_context *ctx)
{
    e->style = ctx->style;
    e->changed = e->apply = nk_false;
    for (e->value_count = 0; e->value_count < NK_STYLE_EDITOR_VALUES &&
        nk_style_get_value(&e->style, e->value_count, &e->values[e->value_count]);)
        e->value_count++;
    nkse_find_colors(e);
}

/* Somebody else has changed the style, such as the list of themes in
 * overview(): take that over instead of undoing it with the next change. */
NK_API void
nk_style_editor_notice(struct nk_style_editor *e, struct nk_context *ctx)
{
    struct nk_style_value now;
    int i;
    for (i = 0; i < e->value_count; ++i) {
        const struct nk_style_value *value = &e->values[i];
        nk_size size = 0;
        now = *value;
        now.data = (char*)&ctx->style + ((char*)value->data - (char*)&e->style);
        if (nk_style_value_color(value)) {
            const struct nk_color *color = nk_style_value_color(&now);
            if (!color || memcmp(color, nk_style_value_color(value), sizeof(*color))) break;
        } else if (value->type == NK_STYLE_VALUE_NUMBER ||
            value->type == NK_STYLE_VALUE_FACTOR) size = sizeof(float);
        else if (value->type == NK_STYLE_VALUE_PAIR) size = sizeof(struct nk_vec2);
        else if (nk_style_get_choice(&now) != nk_style_get_choice(value)) break;
        if (size && memcmp(now.data, value->data, size)) break;
    }
    if (i == e->value_count) return;
    nk_style_editor_take(e, ctx);
    e->changed = nk_true;
}

/* Gives the changes to the interface. Font and cursors stay as they are. */
NK_API void
nk_style_editor_apply(struct nk_style_editor *e, struct nk_context *ctx)
{
    const struct nk_style now = ctx->style;
    if (!e->apply) return;
    e->apply = nk_false;
    ctx->style = e->style;
    ctx->style.font = now.font;
    memcpy((void*)ctx->style.cursors, now.cursors, sizeof(now.cursors));
    ctx->style.cursor_active = now.cursor_active;
    ctx->style.cursor_last = now.cursor_last;
    ctx->style.cursor_visible = now.cursor_visible;
}

/* ------------------------------------------------------------------ values */

static float
nkse_row(const struct nk_context *ctx)
{
    return ctx->style.font->height + 12;
}

static nk_bool
nkse_color(struct nk_context *ctx, struct nk_color *color)
{
    const struct nk_color before = *color;
    if (nk_combo_begin_color(ctx, *color, nk_vec2(230, 400))) {
        nk_layout_row_dynamic(ctx, 140, 1);
        {
            /* only a move in the picker counts: on the way through it a color
             * may get rounded */
            const struct nk_colorf old = nk_color_cf(before);
            struct nk_colorf picked = old;
            if (nk_color_pick(ctx, &picked, NK_RGBA) || memcmp(&picked, &old, sizeof(old)))
                *color = nk_rgba_cf(picked);
        }
        nk_layout_row_dynamic(ctx, nkse_row(ctx), 1);
        color->r = (nk_byte)nk_propertyi(ctx, "Red", 0, color->r, 255, 1, 1);
        color->g = (nk_byte)nk_propertyi(ctx, "Green", 0, color->g, 255, 1, 1);
        color->b = (nk_byte)nk_propertyi(ctx, "Blue", 0, color->b, 255, 1, 1);
        color->a = (nk_byte)nk_propertyi(ctx, "Alpha", 0, color->a, 255, 1, 1);
        nk_combo_end(ctx);
    }
    return memcmp(&before, color, sizeof(before)) != 0;
}

static nk_bool
nkse_number(struct nk_context *ctx, enum nk_style_value_type type, float *number)
{
    const float before = *number;
    if (type == NK_STYLE_VALUE_FACTOR) nk_property_float(ctx, "#", 0, number, 10, 0.05f, 0.005f);
    else nk_property_float(ctx, "#", -100, number, 1000, 1, 0.25f);
    return before != *number;
}

static nk_bool
nkse_choice(struct nk_context *ctx, const struct nk_style_value *value)
{
    const int before = nk_style_get_choice(value);
    const char *shown = nk_style_choice_name(value->type, before);
    const char *name;
    int i, choice = before;
    if (value->type == NK_STYLE_VALUE_INT || value->type == NK_STYLE_VALUE_BOOL) {
        nk_bool on = before == 1;
        nk_checkbox_label(ctx, on ? "on" : "off", &on);
        choice = on ? 1 : 0;
    } else if (nk_combo_begin_label(ctx, shown ? shown : "?", nk_vec2(230, 300))) {
        nk_layout_row_dynamic(ctx, nkse_row(ctx), 1);
        for (i = 0; (name = nk_style_choice_name(value->type, i)) != 0; ++i) {
            const nk_bool picked = value->type == NK_STYLE_VALUE_SYMBOL ?
                nk_combo_item_symbol_label(ctx, (enum nk_symbol_type)i, name, NK_TEXT_RIGHT) :
                nk_combo_item_label(ctx, name, NK_TEXT_LEFT);
            if (picked) choice = i;
        }
        nk_combo_end(ctx);
    }
    if (choice == before) return nk_false;
    nk_style_set_choice(value, choice);
    return nk_true;
}

/* The name on the left, what can be changed on the right. */
static nk_bool
nkse_value(struct nk_context *ctx, const struct nk_style_value *value)
{
    const char *name = strrchr(value->name, '.');
    struct nk_color *color = nk_style_value_color(value);
    const nk_bool pair = value->type == NK_STYLE_VALUE_PAIR;
    char label[NK_STYLE_NAME_SIZE];
    nk_bool changed;
    int i;
    name = name ? name + 1 : value->name;
    for (i = 0; name[i]; ++i) label[i] = (char)(name[i] == '_' ? ' ' : name[i]);
    label[i] = 0;

    nk_layout_row_begin(ctx, NK_DYNAMIC, nkse_row(ctx), pair ? 3 : 2);
    nk_layout_row_push(ctx, 0.46f);
    nk_label(ctx, label, NK_TEXT_LEFT);
    nk_layout_row_push(ctx, pair ? 0.27f : 0.54f);
    if (color) changed = nkse_color(ctx, color);
    else if (value->type == NK_STYLE_VALUE_NUMBER || value->type == NK_STYLE_VALUE_FACTOR)
        changed = nkse_number(ctx, value->type, (float*)value->data);
    else if (pair) {
        struct nk_vec2 *both = (struct nk_vec2*)value->data;
        changed = nkse_number(ctx, value->type, &both->x);
        nk_layout_row_push(ctx, 0.27f);
        changed |= nkse_number(ctx, value->type, &both->y);
    } else if (value->type == NK_STYLE_VALUE_ITEM) {
        nk_label(ctx, "image", NK_TEXT_LEFT);
        changed = nk_false;
    } else changed = nkse_choice(ctx, value);
    nk_layout_row_end(ctx);
    return changed;
}

/* ---------------------------------------------------------------- sections */

/* Length of the name in front of the member itself. */
static int
nkse_owner(const struct nk_style_value *value)
{
    return (int)(strrchr(value->name, '.') - value->name);
}

static nk_bool
nkse_same_owner(const struct nk_style_value *a, const struct nk_style_value *b)
{
    const int len = nkse_owner(a);
    return len == nkse_owner(b) && !strncmp(a->name, b->name, (size_t)len);
}

/* All members with the same owner as the given one. */
static nk_bool
nkse_members(struct nk_context *ctx, struct nk_style_editor *e, int owner, int end)
{
    nk_bool changed = nk_false;
    int i;
    for (i = owner; i < end; ++i)
        if (nkse_same_owner(&e->values[owner], &e->values[i]))
            changed |= nkse_value(ctx, &e->values[i]);
    return changed;
}

/* The members between "begin" and "end" belong to one kind of widget: its own
 * ones first, then a node for each part of it, such as "inc button". */
static nk_bool
nkse_section(struct nk_context *ctx, struct nk_style_editor *e, int begin, int end)
{
    const int start = (int)(strchr(e->values[begin].name, '.') - e->values[begin].name);
    nk_bool changed = nk_false;
    int i, k;
    for (i = begin; i < end; ++i) {
        if (nkse_owner(&e->values[i]) != start) continue;
        changed |= nkse_members(ctx, e, i, end);
        break;
    }
    for (i = begin; i < end; ++i) {
        const int len = nkse_owner(&e->values[i]);
        char title[NK_STYLE_NAME_SIZE];
        if (len == start) continue;
        for (k = begin; k < i; ++k)
            if (nkse_same_owner(&e->values[k], &e->values[i])) break;
        if (k < i) continue; /* had its node already */
        for (k = 0; k < len - start - 1; ++k) {
            const char c = e->values[i].name[start + 1 + k];
            title[k] = (char)(c == '_' || c == '.' ? ' ' : c);
        }
        title[k] = 0;
        if (nk_tree_push_id(ctx, NK_TREE_NODE, title, NK_MINIMIZED, i)) {
            changed |= nkse_members(ctx, e, i, end);
            nk_tree_pop(ctx);
        }
    }
    return changed;
}

static nk_bool
nkse_sections(struct nk_context *ctx, struct nk_style_editor *e)
{
    nk_bool changed = nk_false;
    int begin, end;
    for (begin = 0; begin < e->value_count; begin = end) {
        const char *name = e->values[begin].name;
        const size_t len = (size_t)(strchr(name, '.') - name);
        char title[NK_STYLE_NAME_SIZE];
        size_t i;
        for (end = begin + 1; end < e->value_count; ++end)
            if (strncmp(e->values[end].name, name, len + 1)) break;
        for (i = 0; i < len; ++i) title[i] = (char)(name[i] == '_' ? ' ' : name[i]);
        title[len] = 0;
        if (title[0] >= 'a' && title[0] <= 'z') title[0] = (char)(title[0] - 'a' + 'A');
        if (nk_tree_push_id(ctx, NK_TREE_TAB, title, NK_MINIMIZED, begin)) {
            changed |= nkse_section(ctx, e, begin, end);
            nk_tree_pop(ctx);
        }
    }
    return changed;
}

/* Every color once: a change goes to all places where it is used. */
static nk_bool
nkse_palette(struct nk_context *ctx, struct nk_style_editor *e)
{
    nk_bool changed = nk_false;
    int i, k;
    nk_layout_row_dynamic(ctx, nkse_row(ctx), 3);
    for (k = 0; k < e->palette_count; ++k) {
        if (!nkse_color(ctx, &e->palette[k])) continue;
        changed = nk_true;
        for (i = 0; i < e->value_count; ++i)
            if (e->palette_index[i] == k)
                *nk_style_value_color(&e->values[i]) = e->palette[k];
    }
    return changed;
}

/* --------------------------------------------------------------- the window */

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
    const enum nk_style_editor_request request = nkse_files(ctx, e);
    nk_bool changed = nk_false;
    if (nk_tree_push(ctx, NK_TREE_TAB, "Palette", NK_MAXIMIZED)) {
        changed = nkse_palette(ctx, e);
        nk_tree_pop(ctx);
    }
    if (nkse_sections(ctx, e)) {
        /* not after a change of the palette: two of its colors that are the
         * same for a moment would stay together */
        nkse_find_colors(e);
        changed = nk_true;
    }
    if (changed) {
        e->changed = e->apply = nk_true;
        e->message[0] = 0;
    }
    return request;
}
