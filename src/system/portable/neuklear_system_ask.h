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

static struct nk_system*
nkp_ask_open(struct nk_system *owner, const char *title, struct nkp_question *q)
{
    struct nk_context *ctx = &owner->gui->ctx;
    const struct nk_user_font *pushed = ctx->style.font, *f;
    struct nk_system *p;
    float line, width = 0, buttons, height;
    nk_bool held[3];
    int i;
    /* before it is opened: then the owner lets go of all keys */
    for (i = 0; i < 3; ++i) {
        held[i] = ctx->input.keyboard.scans[nkp_answers[i]].down;
        if (held[i]) q->held = 1;
    }
    /* measured with the font that the question will have */
    f = ctx->style.font = nk_system_get_font(owner, 0);
    line = f->height;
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
    p = nk_system_open_owned(owner, title, rfb_int(width + 2 * line) + 1,
        rfb_int(height + 3 * line + q->button_height) + 2, nk_true);
    if (!p) return 0;
    nkp_take_back_style(&p->gui->ctx, ctx);
    p->gui->ctx.style.font = nk_system_get_font(p, 0);
    nkp_ask_set_look(&p->gui->ctx);
    for (i = 0; i < 3; ++i)
        p->gui->ctx.input.keyboard.scans[nkp_answers[i]].down = held[i];
    if (q->held > 0) q->held = nk_system_time() + 1;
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
    if (!owner || !text || !buttons || count < 1 ||
        count >= NK_MAX_LAYOUT_ROW_TEMPLATE_COLUMNS) return -1;
    memset(&q, 0, sizeof(q));
    q.text = text;
    q.buttons = buttons;
    q.count = count;
    p = nkp_ask_open(owner, title ? title : "", &q);
    if (!p) return -1;
    while (answer < 0) answer = nkp_ask_show(p, &q);
    nk_system_close(p);
    return answer;
}
