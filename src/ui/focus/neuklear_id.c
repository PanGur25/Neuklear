#include "../../neuklear.h"
#include "../../neuklear_internal.h"

/* ===============================================================
 *
 *                      NUMBERS OF THE ELEMENTS
 *
 * ===============================================================*/
NK_INTERN nk_hash
nk_id_hash(const void *data, int len, nk_hash scope)
{
    const nk_hash id = nk_murmur_hash(data, len, scope);
    return id ? id : 1; /* 0 stands for none */
}
NK_INTERN nk_hash
nk_id_scope(const struct nk_context *ctx)
{
    return (ctx->current && ctx->current->layout) ?
        ctx->current->layout->scope : 0;
}
NK_API nk_hash
nk_id(const struct nk_context *ctx, const char *name)
{
    NK_ASSERT(ctx);
    NK_ASSERT(name);
    if (!ctx || !name) return 0;
    return nk_id_hash(name, nk_strlen(name), nk_id_scope(ctx));
}
NK_API void
nk_id_next(struct nk_context *ctx, const char *name)
{
    NK_ASSERT(ctx);
    if (!ctx) return;
    ctx->next_id = nk_id(ctx, name);
}
NK_API nk_hash
nk_widget_id(const struct nk_context *ctx)
{
    NK_ASSERT(ctx);
    return ctx ? ctx->item_id : 0;
}
/* The number of the next element, made of whatever does not change about it. */
NK_LIB nk_hash
nk_item_data(struct nk_context *ctx, const void *data, int len)
{
    ctx->item_named = ctx->next_id != 0;
    ctx->item_id = ctx->item_named ? ctx->next_id :
        nk_id_hash(data, len, nk_id_scope(ctx));
    ctx->next_id = 0;
    ctx->item_edited = 0;
    ctx->edit_finished = ctx->item_changed = nk_false;
    if (ctx->current) {
        struct nk_item *edited = ctx->current->edited;
        const nk_bool first = nk_item_find(&edited[0], ctx->item_id);
        const nk_bool second = nk_item_find(&edited[1], ctx->item_id);
        if (first || second) ctx->item_edited = &edited[first ? 0 : 1];
    }
    return ctx->item_id;
}
NK_LIB nk_hash
nk_item_address(struct nk_context *ctx, const void *address)
{
    if (ctx->item_address) address = ctx->item_address;
    ctx->item_address = 0;
    return nk_item_data(ctx, &address, (int)sizeof(address));
}
NK_LIB nk_hash
nk_item_image(struct nk_context *ctx, const struct nk_image *img)
{
    /* the unused part of the handle has no certain value */
    struct {nk_size handle; unsigned short region[4];} data;
    int i;
    nk_zero_struct(data);
    data.handle = (nk_size)img->handle.id;
    for (i = 0; i < 4; ++i) data.region[i] = img->region[i];
    return nk_item_data(ctx, &data, (int)sizeof(data));
}

/* ----------------------------------------------------------------- parts */
NK_LIB void
nk_id_push_hash(struct nk_context *ctx, nk_hash part)
{
    struct nk_panel *layout;
    if (!ctx->current || !ctx->current->layout) return;
    layout = ctx->current->layout;
    if (ctx->scope_count < NK_ID_STACK_SIZE) {
        ctx->scopes[ctx->scope_count] = layout->scope;
        layout->scope = nk_id_hash(&part, (int)sizeof(part), layout->scope);
    }
    ctx->scope_count++;
}
NK_API void
nk_id_push(struct nk_context *ctx, const char *name)
{
    NK_ASSERT(ctx);
    if (!ctx) return;
    nk_id_push_hash(ctx, nk_id(ctx, name));
}
NK_API void
nk_id_push_int(struct nk_context *ctx, int number)
{
    NK_ASSERT(ctx);
    if (!ctx) return;
    nk_id_push_hash(ctx, nk_id_hash(&number, (int)sizeof(number), 0));
}
NK_API void
nk_id_push_ptr(struct nk_context *ctx, const void *address)
{
    NK_ASSERT(ctx);
    if (!ctx) return;
    nk_id_push_hash(ctx, nk_id_hash(&address, (int)sizeof(address), 0));
}
NK_API void
nk_id_pop(struct nk_context *ctx)
{
    NK_ASSERT(ctx);
    if (!ctx || !ctx->current || !ctx->current->layout) return;
    NK_ASSERT(ctx->scope_count > 0 && "nk_id_pop without nk_id_push");
    if (ctx->scope_count <= 0) return;
    ctx->scope_count--;
    if (ctx->scope_count < NK_ID_STACK_SIZE)
        ctx->current->layout->scope = ctx->scopes[ctx->scope_count];
}

/* ----------------------------------------------- finding an element again */
/* Has to be called once for every element of the kind, also for invisible ones:
 * equal numbers are told apart by counting them. */
NK_LIB nk_bool
nk_item_find(struct nk_item *item, nk_hash id)
{
    const unsigned int index = item->count++;
    nk_bool mine = nk_false;
    if (!item->id || item->found) return nk_false;
    if (item->by_order) {
        mine = index == item->order;
    } else if (id == item->id) {
        item->same++;
        if (item->fresh) {
            mine = index == item->order;
            if (mine) item->nth = item->same - 1;
        } else mine = item->same - 1 == item->nth;
    }
    if (mine) {
        item->fresh = nk_false;
        item->found = nk_true;
        item->now = index;
    } else if (index == item->order) item->instead = id;
    return mine;
}
/* From now on it is this one. */
NK_LIB void
nk_item_pick(struct nk_item *item, nk_hash id, unsigned int order, nk_bool named)
{
    item->id = id;
    item->order = item->now = order;
    item->named = named;
    item->fresh = nk_true;
    item->by_order = nk_false;
    item->found = nk_true;
}
/* The frame of the window is over. Returns false if the element was not there but
 * is expected in the next frame. */
NK_LIB nk_bool
nk_item_end(struct nk_item *item)
{
    nk_bool there = nk_true;
    if (item->id && item->found) {
        item->order = item->now;
    } else if (item->id && item->fresh && item->same) {
        /* it moved right after it was picked: the first with that number */
        item->fresh = nk_false;
        item->nth = 0;
        there = nk_false;
    } else if (item->id && !item->named && item->instead &&
        item->count == item->old_count) {
        /* nothing but its number has changed, this can happen again */
        item->id = item->instead;
        item->by_order = nk_true;
        there = nk_false;
    } else item->id = 0;
    item->old_count = item->count;
    item->count = item->same = 0;
    item->instead = 0;
    item->found = nk_false;
    return there;
}
