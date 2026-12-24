/*
 * neuklear_system_ask.h - a finished window with a question or a message.
 * neuklear_system.h includes this file itself, it is not meant to be included by
 * programs.
 */

/* Its look: that of the owner without what the owner has pushed for a moment, for
 * the question may come between two buttons of different colours. */
#define NKP_TAKE_BACK(stack) \
    for (i = from->stacks.stack.head; i-- > 0;) { \
        const char *at = (const char*)from->stacks.stack.elements[i].address; \
        const char *style = (const char*)&from->style; \
        if (at < style || at >= style + sizeof(from->style)) continue; \
        memcpy((char*)&to->style + (at - style), \
            &from->stacks.stack.elements[i].old_value, \
            sizeof(from->stacks.stack.elements[i].old_value)); \
    }
static void
nkp_take_back_style(struct nk_context *to, const struct nk_context *from)
{
    int i;
    NKP_TAKE_BACK(style_items)
    NKP_TAKE_BACK(floats)
    NKP_TAKE_BACK(vectors)
    NKP_TAKE_BACK(flags)
    NKP_TAKE_BACK(colors)
}
#undef NKP_TAKE_BACK

struct nkp_question {
    const char *text;
    const char *const *buttons;
    int count;
    float button_width, button_height;
    double held; /* the key that has asked is still down: until this time, or 0 */
};

/* The lines of the text, one paragraph under the other. Without a context to draw in
 * it only counts their height. The widest one is as wide as "widest". */
static float
nkp_ask_text(const struct nk_context *look, struct nk_context *ctx,
    const char *text, float width, float *widest)
{
    const struct nk_user_font *f = look->style.font;
    float all = 0;
    for (;;) {
        const int len = (int)strcspn(text, "\n");
        const float height = len ? nk_text_wrap_height(look, text, len, width) :
            f->height;
        if (ctx) {
            nk_layout_row_dynamic(ctx, height, 1);
            nk_text_wrap(ctx, text, len);
        }
        if (widest) *widest = NK_MAX(*widest, f->width(f->userdata, f->height, text,
            len) + 2 * look->style.text.padding.x + 1);
        all += height;
        if (!text[len]) return all;
        text += len + 1;
    }
}

static void
nkp_ask_set_look(struct nk_context *ctx)
{
    struct nk_style_window *style = &ctx->style.window;
    const float line = ctx->style.font->height;
    style->padding = nk_vec2(line, line);
    style->spacing = nk_vec2(line / 2, line);
    style->group_padding = nk_vec2(0, 0);
}

static const enum nk_scans nkp_answers[] = {NK_SCAN_ENTER, NK_SCAN_PAD_ENTER,
    NK_SCAN_ESCAPE};

/* The size of the window, with the font that the question will have. */
static void
nkp_ask_measure(struct nk_context *ctx, const struct nk_user_font *f,
    struct nkp_question *q, int *wide, int *high)
{
    const struct nk_user_font *pushed = ctx->style.font;
    const float line = f->height;
    float width = 0, buttons, height;
    int i;
    ctx->style.font = f;
    q->button_width = 6 * line;
    for (i = 0; i < q->count; ++i)
        q->button_width = NK_MAX(q->button_width, 2 * line + f->width(f->userdata,
            f->height, q->buttons[i], nk_strlen(q->buttons[i])));
    q->button_height = 2 * line;
    buttons = (float)q->count * (q->button_width + line / 2);
    nkp_ask_text(ctx, 0, q->text, 1000 * line, &width);
    width = NK_MAX(NK_CLAMP(16 * line, width, 34 * line), buttons);
    height = NK_MIN(nkp_ask_text(ctx, 0, q->text, width, 0), 24 * line);
    ctx->style.font = pushed;
    *wide = rfb_int(width + 2 * line) + 1;
    *high = rfb_int(height + 3 * line + q->button_height) + 2;
}

static struct nk_system*
nkp_ask_open(struct nk_system *owner, const char *title, struct nkp_question *q)
{
    struct nk_context *ctx = &owner->gui->ctx;
    struct nk_system *p;
    nk_bool held[3];
    int i, width, height;
    /* before it is opened: then the owner lets go of all keys */
    for (i = 0; i < 3; ++i) {
        held[i] = ctx->input.keyboard.scans[nkp_answers[i]].down;
        if (held[i]) q->held = 1;
    }
    nkp_ask_measure(ctx, nk_system_get_font(owner, 0), q, &width, &height);
    p = nk_system_open_owned(owner, title, width, height, nk_true);
    if (!p) return 0;
    nkp_take_back_style(&p->gui->ctx, ctx);
    p->gui->ctx.style.font = nk_system_get_font(p, 0);
    for (i = 0; i < 3; ++i)
        p->gui->ctx.input.keyboard.scans[nkp_answers[i]].down = held[i];
    if (q->held > 0) q->held = nk_system_time() + 1;
    return p;
}

/* A font that is there without the program, for the built-in one has only the letters
 * of English. Without any of them that one stays. */
static void
nkp_ask_find_font(struct nk_software_context *gui)
{
    static const char *const paths[] = {
#if defined(_WIN32)
        "C:/Windows/Fonts/segoeui.ttf", "C:/Windows/Fonts/tahoma.ttf",
        "C:/Windows/Fonts/arial.ttf"
#elif defined(__APPLE__)
        "/System/Library/Fonts/Supplemental/Arial.ttf", "/Library/Fonts/Arial.ttf"
#else
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
        "/usr/share/fonts/dejavu-sans-fonts/DejaVuSans.ttf",
        "/usr/share/fonts/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf",
        "/usr/share/fonts/noto/NotoSans-Regular.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/liberation/LiberationSans-Regular.ttf"
#endif
    };
    struct nk_software_font font;
    int i, found = 0;
    memset(&font, 0, sizeof(font));
    font.height = 18;
    font.range = nk_font_cyrillic_glyph_ranges(); /* English and accents too */
    for (i = 0; i < (int)NK_LEN(paths) && !found; ++i) {
        void *file = nk_system_read_file(paths[i], &font.size);
        font.ttf = file;
        found = file && nk_software_set_fonts(gui, &font, 1);
        nk_system_free(file);
    }
}

/* Without an owner: an error before the program has a window. */
static struct nk_system*
nkp_ask_open_alone(const char *title, struct nkp_question *q)
{
    static const struct nk_software_pl format = {4, 16, 8, 0, 24, 0, 0, 0, 0};
    nk_uint pixel = 0; /* the size is known only with a font */
    struct nk_software_context *look = nk_software_init(&pixel, 0, 1, 1, 4, format);
    struct nk_system *p;
    int width, height;
    if (!look) return 0;
    nkp_ask_find_font(look);
    nkp_ask_measure(&look->ctx, nk_software_get_font(look, 0), q, &width, &height);
    p = nk_system_open(title, width, height);
    if (p) nk_software_share_fonts(p->gui, look);
    nk_software_shutdown(look);
    return p;
}

/* The key that has asked repeats while it is held, but it is no answer. Whoever gets
 * its end, it is over when it has not repeated for a second. */
static void
nkp_ask_leave_out_held(struct nk_context *ctx, struct nkp_question *q)
{
    const struct nk_keyboard *k = &ctx->input.keyboard;
    const double now = nk_system_time();
    int i, down = 0;
    if (q->held <= 0) return;
    for (i = 0; i < 3; ++i) down |= k->scans[nkp_answers[i]].down;
    if (k->keys[NK_KEY_ENTER].clicked || k->keys[NK_KEY_TEXT_RESET_MODE].clicked)
        q->held = now + 1;
    if (!down || now >= q->held) {
        q->held = 0;
        return;
    }
    ctx->focus.press = ctx->focus.confirm = ctx->focus.cancel = nk_false;
}

/* One frame. Returns the number of the answer, -1 without one. */
static int
nkp_ask_show(struct nk_system *p, struct nkp_question *q)
{
    struct nk_context *ctx = &p->gui->ctx;
    const struct nk_vec2 spacing = ctx->style.window.spacing;
    int answer = -1, i, width, height;
    if (!nk_system_begin_frame(p)) answer = q->count - 1;
    nkp_ask_leave_out_held(ctx, q);
    nk_system_get_size(p, &width, &height);
    if (nk_begin(ctx, "Question", nk_rect(0, 0, (float)width, (float)height),
        NK_WINDOW_BACKGROUND | NK_WINDOW_NO_SCROLLBAR)) {
        const float room = nk_layout_free_height(ctx, 1, q->button_height);
        float wide = (float)width - 2 * ctx->style.window.padding.x;
        const int fits = nkp_ask_text(ctx, 0, q->text, wide, 0) <= room;
        nk_layout_row_dynamic(ctx, room, 1);
        ctx->style.window.spacing = nk_vec2(0, 0);
        if (nk_group_begin(ctx, "Text", fits ? NK_WINDOW_NO_SCROLLBAR : 0)) {
            if (!fits) wide -= ctx->style.window.scrollbar_size.x;
            nkp_ask_text(ctx, ctx, q->text, wide, 0);
            nk_group_end(ctx);
        }
        ctx->style.window.spacing = spacing;

        nk_focus_default(ctx, nk_id(ctx, "#first"));
        nk_layout_row_template_begin(ctx, q->button_height);
        nk_layout_row_template_push_dynamic(ctx);
        for (i = 0; i < q->count; ++i)
            nk_layout_row_template_push_static(ctx, q->button_width);
        nk_layout_row_template_end(ctx);
        nk_spacing(ctx, 1);
        for (i = 0; i < q->count; ++i) {
            if (!i) nk_id_next(ctx, "#first");
            if (nk_button_label(ctx, q->buttons[i])) answer = i;
        }
        if (nk_cancel(ctx)) answer = q->count - 1;
    }
    nk_end(ctx);
    nk_system_end_frame(p, ctx->style.window.background);
    return answer;
}

NK_API int
nk_system_ask(struct nk_system *owner, const char *title, const char *text,
    const char *const *buttons, int count)
{
    struct nkp_question q;
    struct nk_system *p;
    int answer = -1;
    if (!text || !buttons || count < 1 ||
        count >= NK_MAX_LAYOUT_ROW_TEMPLATE_COLUMNS) return -1;
    memset(&q, 0, sizeof(q));
    q.text = text;
    q.buttons = buttons;
    q.count = count;
    title = title ? title : "";
    p = owner ? nkp_ask_open(owner, title, &q) : nkp_ask_open_alone(title, &q);
    if (!p) return -1;
    nkp_ask_set_look(&p->gui->ctx);
    while (answer < 0) answer = nkp_ask_show(p, &q);
    nk_system_close(p);
    return answer;
}
