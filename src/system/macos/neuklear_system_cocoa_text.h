/*
 * neuklear_system_cocoa_text.h - text from the keyboard and from input
 * methods. neuklear_system_cocoa.h includes this file itself, it is not meant
 * to be included by programs.
 *
 * While a text field is in use, keys go to the input method of the system
 * first. It answers through methods of our view, those of the protocol
 * NSTextInputClient: finished text, text that is still being composed (an
 * accent waiting for its letter, the letters of a Chinese word) or a command,
 * which means that the key is meant for the program.
 *
 * The system asks for the text around the cursor, too. It is not known here,
 * hence the answers are about the composed text only.
 */

#include <limits.h>

#define NKP_NOWHERE ((unsigned long)LONG_MAX) /* NSNotFound */

struct nkp_range { unsigned long location, length; }; /* NSRange */

/* ------------------------------------------------------------------ text */

/* Neuklear accepts only NK_INPUT_MAX bytes of text per frame, but a whole
 * sentence can come at once. The rest waits for the next frame. */
static void
nkp_pass_text(struct nk_system *p)
{
    struct nk_context *ctx = &p->gui->ctx;
    size_t at = 0;
    while (at < p->typed_len &&
        ctx->input.keyboard.text_len + NK_UTF_SIZE < NK_INPUT_MAX) {
        nk_rune rune = 0;
        const size_t left = p->typed_len - at;
        const int n = nk_utf_decode(p->typed + at, &rune,
            left > 8 ? 8 : (int)left);
        if (n <= 0) {
            at = p->typed_len;
            break;
        }
        /* control characters come as keys, not as text; the arrows and the
         * like are characters from F700 to F8FF here */
        if (rune >= 0x20 && !(rune >= 0x7F && rune < 0xA0) &&
            !(rune >= 0xF700 && rune <= 0xF8FF))
            nk_input_unicode(ctx, rune);
        at += (size_t)n;
    }
    p->typed_len -= at;
    if (p->typed_len) memmove(p->typed, p->typed + at, p->typed_len);
}

static void
nkp_type(struct nk_system *p, const char *text)
{
    const size_t len = strlen(text);
    if (p->typed_len + len > p->typed_room) {
        const size_t room = (p->typed_len + len) * 2;
        char *longer = (char*)realloc(p->typed, room);
        if (!longer) return;
        p->typed = longer;
        p->typed_room = room;
    }
    memcpy(p->typed + p->typed_len, text, len);
    p->typed_len += len;
    nkp_pass_text(p);
}

/* Shows text that is still being composed, NULL removes it. Its length is
 * counted in units of UTF-16, as the system does. */
static void
nkp_compose(struct nk_system *p, id string)
{
    const char *text = string ? nkp_string_text(string) : 0;
    p->composed = text ? (unsigned long)nkp_get_long(string, "length") : 0;
    nk_input_compose(&p->gui->ctx, text, text ? (int)strlen(text) : 0);
}

/* The system gives a string or one with colours and the like. */
static id
nkp_plain_string(id text)
{
    return NKP_CALL(BOOL, (id, SEL, Class))(text, NKP_SEL("isKindOfClass:"),
        objc_getClass("NSAttributedString")) ? nkp_send(text, "string") : text;
}

/* --------------------------------------------- answers to the input method */

static void
nkp_insert_text(id view, SEL method, id text, struct nkp_range replaced)
{
    struct nk_system *p = nkp_of(view);
    const char *plain;
    (void)method; (void)replaced;
    if (!p || !p->gui) return;
    nkp_compose(p, 0);
    plain = nkp_string_text(nkp_plain_string(text));
    if (plain) nkp_type(p, plain);
}

static void
nkp_set_marked_text(id view, SEL method, id text, struct nkp_range selected,
    struct nkp_range replaced)
{
    struct nk_system *p = nkp_of(view);
    (void)method; (void)selected; (void)replaced;
    if (p && p->gui) nkp_compose(p, nkp_plain_string(text));
}

/* What is composed becomes text as it is. */
static void
nkp_unmark_text(id view, SEL method)
{
    struct nk_system *p = nkp_of(view);
    (void)method;
    if (!p || !p->gui || !p->composed) return;
    {const struct nk_context *ctx = &p->gui->ctx;
    char text[NK_COMPOSE_MAX + 1];
    memcpy(text, ctx->composing, (size_t)ctx->composing_len);
    text[ctx->composing_len] = 0;
    nkp_compose(p, 0);
    nkp_type(p, text);}
}

static BOOL
nkp_has_marked_text(id view, SEL method)
{
    const struct nk_system *p = nkp_of(view);
    (void)method;
    return p && p->composed ? YES : NO;
}

static struct nkp_range
nkp_marked_range(id view, SEL method)
{
    const struct nk_system *p = nkp_of(view);
    struct nkp_range range;
    (void)method;
    range.location = p && p->composed ? 0 : NKP_NOWHERE;
    range.length = p ? p->composed : 0;
    return range;
}

static struct nkp_range
nkp_selected_range(id view, SEL method)
{
    const struct nk_system *p = nkp_of(view);
    struct nkp_range range;
    (void)method;
    range.location = p ? p->composed : 0; /* behind the composed text */
    range.length = 0;
    return range;
}

static id
nkp_marked_attributes(id view, SEL method)
{
    (void)view; (void)method;
    return nkp_send(NKP_CLASS("NSArray"), "array"); /* none */
}

static id
nkp_text_in_range(id view, SEL method, struct nkp_range range,
    struct nkp_range *actual)
{
    (void)view; (void)method; (void)range; (void)actual;
    return 0; /* not known */
}

static unsigned long
nkp_index_at_point(id view, SEL method, CGPoint point)
{
    (void)view; (void)method; (void)point;
    return NKP_NOWHERE;
}

/* Where the window with the suggestions belongs, on the screen. */
static CGRect
nkp_text_place(id view, SEL method, struct nkp_range range,
    struct nkp_range *actual)
{
    const struct nk_system *p = nkp_of(view);
    CGRect place = CGRectMake(0, 0, 0, 0);
    struct nk_rect caret;
    (void)method;
    if (actual) *actual = range;
    if (!p || !p->gui || !nk_input_caret(&p->gui->ctx, &caret)) return place;
    /* the caret may be in a window of the dock; all of them share one system
     * of coordinates, that of the main window */
    place = nkp_main_place(p);
    return nkp_flip(CGRectMake(place.origin.x + caret.x,
        place.origin.y + caret.y, caret.w, caret.h));
}

/* The input method has no use for the key. */
static void
nkp_do_command(id view, SEL method, SEL command)
{
    struct nk_system *p = nkp_of(view);
    (void)method; (void)command;
    if (p) p->key_is_ours = 1;
}

/* ------------------------------------------------------------- connection */

/* Adds the methods above to the class of our view. The strings describe
 * result, object, method name and arguments; Q is unsigned long. */
#define NKP_RANGE "{_NSRange=QQ}"
#define NKP_RECT "{CGRect={CGPoint=dd}{CGSize=dd}}"
static void
nkp_add_text_methods(Class view)
{
    Protocol *protocol = objc_getProtocol("NSTextInputClient");
    class_addMethod(view, NKP_SEL("insertText:replacementRange:"),
        (IMP)nkp_insert_text, "v@:@" NKP_RANGE);
    class_addMethod(view,
        NKP_SEL("setMarkedText:selectedRange:replacementRange:"),
        (IMP)nkp_set_marked_text, "v@:@" NKP_RANGE NKP_RANGE);
    class_addMethod(view, NKP_SEL("unmarkText"), (IMP)nkp_unmark_text, "v@:");
    class_addMethod(view, NKP_SEL("hasMarkedText"), (IMP)nkp_has_marked_text,
        "c@:");
    class_addMethod(view, NKP_SEL("markedRange"), (IMP)nkp_marked_range,
        NKP_RANGE "@:");
    class_addMethod(view, NKP_SEL("selectedRange"), (IMP)nkp_selected_range,
        NKP_RANGE "@:");
    class_addMethod(view, NKP_SEL("validAttributesForMarkedText"),
        (IMP)nkp_marked_attributes, "@@:");
    class_addMethod(view,
        NKP_SEL("attributedSubstringForProposedRange:actualRange:"),
        (IMP)nkp_text_in_range, "@@:" NKP_RANGE "^" NKP_RANGE);
    class_addMethod(view, NKP_SEL("characterIndexForPoint:"),
        (IMP)nkp_index_at_point, "Q@:{CGPoint=dd}");
    class_addMethod(view, NKP_SEL("firstRectForCharacterRange:actualRange:"),
        (IMP)nkp_text_place, NKP_RECT "@:" NKP_RANGE "^" NKP_RANGE);
    class_addMethod(view, NKP_SEL("doCommandBySelector:"),
        (IMP)nkp_do_command, "v@::");
    /* without the protocol a view has no input context */
    if (protocol) class_addProtocol(view, protocol);
}

/* Lets the input method have a key first. Returns 0 if it has used it up. */
static int
nkp_offer_key(struct nk_system *p, id event, const char *text)
{
    const int composing = p->composed != 0;
    id context = composing || nk_input_caret(&p->gui->ctx, 0) ?
        nkp_send(p->view, "inputContext") : 0;
    if (!context) { /* no text field: a key is just its letter */
        if (text) nkp_type(p, text);
        return 1;
    }
    p->key_is_ours = 0;
    NKP_CALL(BOOL, (id, SEL, id))(context, NKP_SEL("handleEvent:"), event);
    /* the answers have arrived; Enter that accepts a word is no Enter for us */
    return p->key_is_ours || (!composing && !p->composed);
}

/* Drops the composed text when the text field is left. */
static void
nkp_check_text(struct nk_system *p)
{
    if (p->composed && !nk_input_caret(&p->gui->ctx, 0)) {
        id context = nkp_send(p->view, "inputContext");
        nkp_compose(p, 0);
        if (context) nkp_send(context, "discardMarkedText");
    }
    nkp_pass_text(p);
}
