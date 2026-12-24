/* One row for every name of a style: the name, what can be changed, and a button
 * that gives the value back to the base. Each control writes the text that belongs
 * into the sheet. */

static float
nkse_row(const struct nk_context *ctx)
{
    return ctx->style.font->height + 12;
}
/* The value in front, up to a blank outside of brackets. Returns the rest. */
static const char*
nkse_take_word(const char *text, char *word)
{
    int depth = 0, len = 0;
    while (*text == ' ' || *text == '\t') ++text;
    for (; *text && (depth || (*text != ' ' && *text != '\t')); ++text) {
        if (*text == '(') ++depth;
        else if (*text == ')') --depth;
        word[len++] = *text;
    }
    word[len] = 0;
    return text;
}

/* ------------------------------------------------------------------- colors */

/* Puts a function around a color again. */
static void
nkse_tint_text(char *text, const char *color, enum nk_style_tint_type how, float percent)
{
    static const char *const names[] = {"", "lighter", "darker", "alpha"};
    char number[32];
    if (how == NK_STYLE_TINT_NONE) {
        strcpy(text, color);
        return;
    }
    nkse_number_text(number, percent);
    sprintf(text, "%s(%.64s, %s%%)", names[how], color, number);
}
/* The names of the sheet, and how the color is made from one of them. "from" is what
 * stands in the text now, "to" what shall stand there. */
static nk_bool
nkse_named_colors(struct nk_context *ctx, struct nk_style_editor *e, const char *from,
    char *to)
{
    static const char *const labels[] = {"as it is", "lighter", "darker", "alpha"};
    struct nk_style_tint tint;
    char color[NK_STYLE_EDITOR_VALUE];
    nk_bool changed = nk_false;
    int i;
    memset(&tint, 0, sizeof(tint));
    color[0] = 0;
    if (from[0] && nk_style_read_tint(from, (int)strlen(from), &tint)) {
        memcpy(color, tint.color, (size_t)tint.color_len);
        color[tint.color_len] = 0;
    }
    if (color[0]) {
        nk_layout_row_dynamic(ctx, nkse_row(ctx), 2);
        for (i = 0; i < 4; ++i) {
            if (!nk_option_label(ctx, labels[i], (int)tint.how == i) || (int)tint.how == i) continue;
            tint.how = (enum nk_style_tint_type)i;
            if (tint.percent <= 0) tint.percent = i == NK_STYLE_TINT_ALPHA ? 50.0f : 10.0f;
            changed = nk_true;
        }
        if (tint.how != NK_STYLE_TINT_NONE) {
            const float before = tint.percent;
            nk_layout_row_dynamic(ctx, nkse_row(ctx), 1);
            nk_property_float(ctx, "Percent", 0, &tint.percent, 100, 1, 0.5f);
            changed |= before != tint.percent;
        }
    }
    nk_layout_row_template_begin(ctx, nkse_row(ctx));
    nk_layout_row_template_push_static(ctx, 2 * nkse_row(ctx));
    nk_layout_row_template_push_dynamic(ctx);
    nk_layout_row_template_end(ctx);
    for (i = 0; i < e->color_count; ++i) {
        const nk_bool chosen = !strcmp(color, e->colors[i].name);
        const nk_bool pressed = nk_button_color(ctx, e->colors[i].color);
        if (!nk_select_label(ctx, e->colors[i].name, NK_TEXT_LEFT, chosen) == !chosen && !pressed)
            continue;
        strcpy(color, e->colors[i].name);
        changed = nk_true;
    }
    if (changed && color[0]) nkse_tint_text(to, color, tint.how, tint.percent);
    return changed && color[0];
}
static nk_bool
nkse_color(struct nk_context *ctx, struct nk_style_editor *e, struct nk_color color,
    const char *from, char *to)
{
    const struct nk_color before = color;
    nk_bool changed = nk_false;
    if (!nk_combo_begin_color(ctx, color, nk_vec2(270, 420))) return nk_false;
    nk_layout_row_dynamic(ctx, 140, 1);
    {
        /* only a move in the picker counts: on the way through it a color may get
         * rounded */
        const struct nk_colorf old = nk_color_cf(before);
        struct nk_colorf picked = old;
        if (nk_color_pick(ctx, &picked, NK_RGBA) || memcmp(&picked, &old, sizeof(old)))
            color = nk_rgba_cf(picked);
    }
    nk_layout_row_dynamic(ctx, nkse_row(ctx), 2);
    color.r = (nk_byte)nk_propertyi(ctx, "Red", 0, color.r, 255, 1, 1);
    color.g = (nk_byte)nk_propertyi(ctx, "Green", 0, color.g, 255, 1, 1);
    color.b = (nk_byte)nk_propertyi(ctx, "Blue", 0, color.b, 255, 1, 1);
    color.a = (nk_byte)nk_propertyi(ctx, "Alpha", 0, color.a, 255, 1, 1);
    if (memcmp(&before, &color, sizeof(before))) {
        nkse_color_text(to, color);
        changed = nk_true;
    }
    changed |= nkse_named_colors(ctx, e, from, to);
    nk_combo_end(ctx);
    return changed;
}

/* ------------------------------------------------------------ numbers and words */

static nk_bool
nkse_number(struct nk_context *ctx, enum nk_style_value_type type, float *number)
{
    const float before = *number;
    if (type == NK_STYLE_VALUE_FACTOR) nk_property_float(ctx, "#", 0, number, 10, 0.05f, 0.005f);
    else nk_property_float(ctx, "#", -100, number, 1000, 1, 0.25f);
    return before != *number;
}
static nk_bool
nkse_choice(struct nk_context *ctx, const struct nk_style_value *value, char *to)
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
    strcpy(to, nk_style_choice_name(value->type, choice));
    return nk_true;
}

/* --------------------------------------------------------------------- the row */

#define NKSE_LABEL 0.40f
#define NKSE_LABEL_TWO 0.28f /* there are two values in the row */
#define NKSE_RESET 0.10f
#define NKSE_REST 0.995f /* a little less than all: nothing may stick out */

/* The name, and the word of the sheet behind it when it is a name itself. */
static void
nkse_label(struct nk_context *ctx, const char *name, const char *written)
{
    char label[NK_STYLE_NAME_SIZE + NK_STYLE_EDITOR_VALUE + 8];
    int i;
    for (i = 0; name[i]; ++i) label[i] = (char)(name[i] == '_' ? ' ' : name[i]);
    label[i] = 0;
    if ((written[0] >= 'a' && written[0] <= 'z') || (written[0] >= 'A' && written[0] <= 'Z')) {
        strcat(label, ": ");
        strcat(label, written);
    }
    nk_label(ctx, label, NK_TEXT_LEFT);
}
static void
nkse_reset(struct nk_context *ctx, struct nk_style_editor *e, const char *path, nk_bool has_line)
{
    struct nk_style_button small = ctx->style.button; /* its place is narrow */
    small.padding = small.image_padding = nk_vec2(0, 0);
    nk_layout_row_push(ctx, NKSE_RESET);
    if (!has_line) nk_spacer(ctx);
    else if (nk_button_symbol_styled(ctx, &small, NK_SYMBOL_X)) nkse_set(e, path, 0);
}
/* A width, a color or both. */
static void
nkse_border(struct nk_context *ctx, struct nk_style_editor *e, const char *path,
    const char *label, const struct nk_style_value *width, const struct nk_style_value *color)
{
    char written[NK_STYLE_EDITOR_VALUE], first[NK_STYLE_EDITOR_VALUE], second[NK_STYLE_EDITOR_VALUE];
    char to[2 * NK_STYLE_EDITOR_VALUE];
    char *number = first, *name = second;
    const nk_bool has_line = nkse_get(e, path, written);
    const float name_share = width && color ? NKSE_LABEL_TWO : NKSE_LABEL;
    const float share = NKSE_REST - name_share - NKSE_RESET;
    nk_bool changed = nk_false;
    nkse_take_word(nkse_take_word(written, first), second);
    if (first[0] && !strchr("0123456789.-+", first[0])) { /* the color stands in front */
        number = second;
        name = first;
    }
    nk_layout_row_begin(ctx, NK_DYNAMIC, nkse_row(ctx), width && color ? 4 : 3);
    nk_layout_row_push(ctx, name_share);
    nkse_label(ctx, label, name);
    if (width) {
        float now = *(const float*)width->data;
        nk_layout_row_push(ctx, color ? share / 2 : share);
        if (nkse_number(ctx, NK_STYLE_VALUE_NUMBER, &now)) {
            nkse_number_text(number, now);
            changed = nk_true;
        }
    }
    if (color) {
        nk_layout_row_push(ctx, width ? share / 2 : share);
        changed |= nkse_color(ctx, e, *nk_style_value_color(color), name, name);
    }
    nkse_reset(ctx, e, path, has_line);
    nk_layout_row_end(ctx);
    if (!changed) return;
    sprintf(to, "%s%s%s", number, number[0] && name[0] ? " " : "", name);
    nkse_set(e, path, to);
}
/* "path" is the name in the sheet: button.hover, program space.axis */
static void
nkse_value(struct nk_context *ctx, struct nk_style_editor *e, const char *path,
    const char *label, const struct nk_style_value *value)
{
    char written[NK_STYLE_EDITOR_VALUE], to[NK_STYLE_EDITOR_VALUE];
    const nk_bool has_line = nkse_get(e, path, written);
    const nk_bool pair = value->type == NK_STYLE_VALUE_PAIR;
    const struct nk_color *color = nk_style_value_color(value);
    const float name_share = pair ? NKSE_LABEL_TWO : NKSE_LABEL;
    const float share = NKSE_REST - name_share - NKSE_RESET;
    nk_bool changed = nk_false;
    nk_layout_row_begin(ctx, NK_DYNAMIC, nkse_row(ctx), pair ? 4 : 3);
    nk_layout_row_push(ctx, name_share);
    nkse_label(ctx, label, color ? written : "");
    nk_layout_row_push(ctx, pair ? share / 2 : share);
    if (color) changed = nkse_color(ctx, e, *color, written, to);
    else if (value->type == NK_STYLE_VALUE_NUMBER || value->type == NK_STYLE_VALUE_FACTOR) {
        float number = *(const float*)value->data;
        changed = nkse_number(ctx, value->type, &number);
        nkse_number_text(to, number);
    } else if (pair) {
        struct nk_vec2 both = *(const struct nk_vec2*)value->data;
        struct nk_style_value now = *value;
        changed = nkse_number(ctx, value->type, &both.x);
        nk_layout_row_push(ctx, share / 2);
        changed |= nkse_number(ctx, value->type, &both.y);
        now.data = &both;
        nkse_value_text(to, &now);
    } else if (value->type == NK_STYLE_VALUE_ITEM) nk_label(ctx, "image", NK_TEXT_LEFT);
    else changed = nkse_choice(ctx, value, to);
    nkse_reset(ctx, e, path, has_line);
    nk_layout_row_end(ctx);
    if (changed) nkse_set(e, path, to);
}
/* A line of a program that is not running here: just its text. */
static void
nkse_unknown(struct nk_context *ctx, struct nk_style_editor *e, const char *path,
    const char *label)
{
    char written[NK_STYLE_EDITOR_VALUE];
    const nk_bool typing = !strcmp(e->typing, path);
    nk_flags state;
    nkse_get(e, path, written);
    nk_layout_row_begin(ctx, NK_DYNAMIC, nkse_row(ctx), 3);
    nk_layout_row_push(ctx, NKSE_LABEL);
    nkse_label(ctx, label, "");
    nk_layout_row_push(ctx, NKSE_REST - NKSE_LABEL - NKSE_RESET);
    state = nk_edit_string_zero_terminated(ctx, (nk_flags)NK_EDIT_FIELD | NK_EDIT_SIG_ENTER,
        typing ? e->typing_value : written, NK_STYLE_EDITOR_VALUE, nk_filter_default);
    if ((state & NK_EDIT_ACTIVE) && !typing) {
        strcpy(e->typing, path);
        strcpy(e->typing_value, written);
    }
    nkse_reset(ctx, e, path, nk_true);
    nk_layout_row_end(ctx);
    if (!typing || !(state & (NK_EDIT_COMMITED | NK_EDIT_DEACTIVATED | NK_EDIT_INACTIVE))) return;
    if (strcmp(e->typing_value, written)) nkse_set(e, path, e->typing_value);
    e->typing[0] = 0;
}
