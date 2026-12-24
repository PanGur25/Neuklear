#include "../../neuklear.h"
#include "../../neuklear_internal.h"

/* ===============================================================
 *
 *                             CANCEL
 *
 * One press does one thing: whoever takes it clears the wish. Fields, lists and
 * menus take it by themselves while they are built, everything else asks here.
 * ===============================================================*/
NK_INTERN nk_bool
nk_cancel_is_covered(const struct nk_context *ctx, const struct nk_window *win)
{
    const struct nk_popup_state *popup = &win->popup;
    if (win->focus.adjust) return nk_true;
    return popup->win && popup->active && popup->type != NK_PANEL_TOOLTIP &&
        popup->win->seq + 1 >= ctx->seq;
}
NK_API nk_bool
nk_cancel(struct nk_context *ctx)
{
    const struct nk_window *win, *root;
    NK_ASSERT(ctx);
    if (!ctx || !ctx->focus.cancel) return nk_false;
    if (ctx->is_typing) return nk_false; /* the field comes first */
    win = ctx->current ? ctx->current : ctx->active;
    if (win) {
        for (root = win; root->parent;) root = root->parent;
        if (root != ctx->active) return nk_false;
        if (ctx->current && (win->flags | root->flags) & NK_WINDOW_NO_CANCEL) return nk_false;
        if (nk_cancel_is_covered(ctx, win)) return nk_false;
    }
    ctx->focus.cancel = nk_false;
    return nk_true;
}
