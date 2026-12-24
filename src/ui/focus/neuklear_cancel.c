#include "../../neuklear.h"
#include "../../neuklear_internal.h"

/* ===============================================================
 *
 *                             CANCEL
 *
 * One press does one thing: whoever takes it clears the wish. Fields, lists and
 * menus take it by themselves while they are built, everything else asks here.
 * ===============================================================*/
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
        if (nk_focus_is_covered(ctx, win)) return nk_false;
    }
    ctx->focus.cancel = nk_false;
    return nk_true;
}
