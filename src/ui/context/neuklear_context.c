#include "../../neuklear.h"
#include "../../neuklear_internal.h"

/* ==============================================================
 *
 *                          CONTEXT
 *
 * ===============================================================*/
NK_INTERN void
nk_setup(struct nk_context *ctx, const struct nk_user_font *font)
{
    NK_ASSERT(ctx);
    if (!ctx) return;
    nk_zero_struct(*ctx);
    nk_style_default(ctx);
    ctx->seq = 1;
    if (font) ctx->style.font = font;
#ifdef NK_INCLUDE_VERTEX_BUFFER_OUTPUT
    nk_draw_list_init(&ctx->draw_list);
#endif
}
#ifdef NK_INCLUDE_DEFAULT_ALLOCATOR
NK_API nk_bool
nk_init_default(struct nk_context *ctx, const struct nk_user_font *font)
{
    struct nk_allocator alloc;
    alloc.userdata.ptr = 0;
    alloc.alloc = nk_malloc;
    alloc.free = nk_mfree;
    return nk_init(ctx, &alloc, font);
}
#endif
NK_API nk_bool
nk_init_fixed(struct nk_context *ctx, void *memory, nk_size size,
    const struct nk_user_font *font)
{
    NK_ASSERT(memory);
    if (!memory) return 0;
    nk_setup(ctx, font);
    nk_buffer_init_fixed(&ctx->memory, memory, size);
    ctx->use_pool = nk_false;
    return 1;
}
NK_API nk_bool
nk_init_custom(struct nk_context *ctx, struct nk_buffer *cmds,
    struct nk_buffer *pool, const struct nk_user_font *font)
{
    NK_ASSERT(cmds);
    NK_ASSERT(pool);
    if (!cmds || !pool) return 0;

    nk_setup(ctx, font);
    ctx->memory = *cmds;
    if (pool->type == NK_BUFFER_FIXED) {
        /* take memory from buffer and alloc fixed pool */
        nk_pool_init_fixed(&ctx->pool, pool->memory.ptr, pool->memory.size);
    } else {
        /* create dynamic pool from buffer allocator */
        struct nk_allocator *alloc = &pool->pool;
        nk_pool_init(&ctx->pool, alloc, NK_POOL_DEFAULT_CAPACITY);
        nk_str_init(&ctx->own.text, alloc, NK_STYLE_OWN_MEMORY);
        ctx->own.has_memory = nk_true;
    }
    ctx->use_pool = nk_true;
    return 1;
}
NK_API nk_bool
nk_init(struct nk_context *ctx, const struct nk_allocator *alloc,
    const struct nk_user_font *font)
{
    NK_ASSERT(alloc);
    if (!alloc) return 0;
    nk_setup(ctx, font);
    nk_buffer_init(&ctx->memory, alloc, NK_DEFAULT_COMMAND_BUFFER_SIZE);
    nk_pool_init(&ctx->pool, alloc, NK_POOL_DEFAULT_CAPACITY);
    nk_str_init(&ctx->own.text, alloc, NK_STYLE_OWN_MEMORY);
    ctx->own.has_memory = nk_true;
    ctx->use_pool = nk_true;
    return 1;
}
#ifdef NK_INCLUDE_COMMAND_USERDATA
NK_API void
nk_set_user_data(struct nk_context *ctx, nk_handle handle)
{
    if (!ctx) return;
    ctx->userdata = handle;
    if (ctx->current)
        ctx->current->buffer.userdata = handle;
}
#endif
NK_API void
nk_set_display_size(struct nk_context *ctx, float width, float height)
{
    NK_ASSERT(ctx);
    if (!ctx) return;
    if (width < 0) width = 0;
    if (height < 0) height = 0;
    ctx->display_bounds.x = 0;
    ctx->display_bounds.y = 0;
    ctx->display_bounds.w = width;
    ctx->display_bounds.h = height;
}
NK_API void
nk_set_display_bounds(struct nk_context *ctx, struct nk_rect bounds)
{
    NK_ASSERT(ctx);
    if (!ctx) return;
    if (bounds.w < 0) bounds.w = 0;
    if (bounds.h < 0) bounds.h = 0;
    ctx->display_bounds = bounds;
}
NK_API void
nk_free(struct nk_context *ctx)
{
    NK_ASSERT(ctx);
    if (!ctx) return;
    nk_buffer_free(&ctx->memory);
    if (ctx->use_pool)
        nk_pool_free(&ctx->pool);
    nk_style_free_own(ctx);

    nk_zero(&ctx->input, sizeof(ctx->input));
    nk_zero(&ctx->style, sizeof(ctx->style));
    nk_zero(&ctx->memory, sizeof(ctx->memory));

    ctx->seq = 0;
    ctx->build = 0;
    ctx->begin = 0;
    ctx->end = 0;
    ctx->active = 0;
    ctx->current = 0;
    ctx->freelist = 0;
    ctx->count = 0;
}
NK_API void
nk_clear(struct nk_context *ctx)
{
    struct nk_window *iter;
    struct nk_window *next;
    NK_ASSERT(ctx);

    if (!ctx) return;
    if (ctx->use_pool)
        nk_buffer_clear(&ctx->memory);
    else nk_buffer_reset(&ctx->memory, NK_BUFFER_FRONT);

    ctx->build = 0;
    ctx->surface = ctx->mouse_surface = 0;
    ctx->has_caret = ctx->caret_found;
    ctx->caret_found = nk_false;
    ctx->is_typing = ctx->typing_found;
    ctx->typing_found = nk_false;
    ctx->keeps_tab = ctx->keeps_tab_found;
    ctx->keeps_tab_found = nk_false;
    ctx->keeps_enter = ctx->keeps_enter_found;
    ctx->keeps_enter_found = nk_false;
    ctx->next_id = 0;
    ctx->item_address = 0;
    ctx->scope_count = 0;
    nk_focus_forget(ctx);
    nk_hotkey_end(ctx);
    nk_input_end_hold(ctx);
    if (!ctx->has_caret) ctx->composing_len = 0;
    ctx->memory.calls = 0;
    ctx->last_widget_state = 0;
    ctx->style.cursor_active = ctx->style.cursors[NK_CURSOR_ARROW];
    NK_MEMSET(&ctx->overlay, 0, sizeof(ctx->overlay));

    /* garbage collector */
    iter = ctx->begin;
    while (iter) {
        /* make sure valid minimized windows do not get removed */
        if ((iter->flags & NK_WINDOW_MINIMIZED) &&
            !(iter->flags & NK_WINDOW_CLOSED) &&
            iter->seq == ctx->seq) {
            iter = iter->next;
            continue;
        }
        /* remove hotness from hidden or closed windows*/
        if (((iter->flags & NK_WINDOW_HIDDEN) ||
            (iter->flags & NK_WINDOW_CLOSED)) &&
            iter == ctx->active) {
            if (iter == ctx->end) {
                ctx->active = iter->prev;
                ctx->end = iter->prev;
                if (!ctx->end)
                    ctx->begin = 0;
            } else ctx->active = ctx->end; /* one of the background */
            if (ctx->active)
                ctx->active->flags &= ~(unsigned)NK_WINDOW_ROM;
        }
        /* free unused popup windows */
        if (iter->popup.win && iter->popup.win->seq != ctx->seq) {
            nk_free_window(ctx, iter->popup.win);
            iter->popup.win = 0;
            /* nobody else gives the input back to the last window, if the popup was
             * not closed but the program does not show it any more */
            if (iter == ctx->end) iter->flags &= ~(nk_flags)NK_WINDOW_ROM;
        }
        /* remove unused window state tables */
        {struct nk_table *n, *it = iter->tables;
        while (it) {
            n = it->next;
            if (it->seq != ctx->seq) {
                nk_remove_table(iter, it);
                nk_zero(it, sizeof(union nk_page_data));
                nk_free_table(ctx, it);
                if (it == iter->tables)
                    iter->tables = n;
            } it = n;
        }}
        /* window itself is not used anymore so free */
        if (iter->seq != ctx->seq || iter->flags & NK_WINDOW_CLOSED) {
            next = iter->next;
            nk_remove_window(ctx, iter);
            nk_free_window(ctx, iter);
            iter = next;
        } else iter = iter->next;
    }
    ctx->seq++;
}
NK_LIB void
nk_start_buffer(struct nk_context *ctx, struct nk_command_buffer *buffer)
{
    NK_ASSERT(ctx);
    NK_ASSERT(buffer);
    if (!ctx || !buffer) return;
    buffer->begin = ctx->memory.allocated;
    buffer->end = buffer->begin;
    buffer->last = buffer->begin;
    buffer->clip = nk_null_rect;
}
NK_LIB void
nk_start(struct nk_context *ctx, struct nk_window *win)
{
    NK_ASSERT(ctx);
    NK_ASSERT(win);
    win->popup.buf.active = nk_false; /* that was the last frame */
    nk_start_buffer(ctx, &win->buffer);
}
NK_LIB void
nk_start_popup(struct nk_context *ctx, struct nk_window *win)
{
    struct nk_popup_buffer *buf;
    NK_ASSERT(ctx);
    NK_ASSERT(win);
    if (!ctx || !win) return;

    /* save buffer fill state for popup */
    buf = &win->popup.buf;
    buf->begin = win->buffer.end;
    buf->end = win->buffer.end;
    buf->parent = win->buffer.last;
    buf->last = buf->begin;
    buf->active = nk_true;
}
NK_LIB void
nk_finish_popup(struct nk_context *ctx, struct nk_window *win)
{
    struct nk_popup_buffer *buf;
    NK_ASSERT(ctx);
    NK_ASSERT(win);
    if (!ctx || !win) return;

    buf = &win->popup.buf;
    buf->last = win->buffer.last;
    buf->end = win->buffer.end;
}
NK_LIB void
nk_finish_buffer(struct nk_context *ctx, struct nk_command_buffer *buffer)
{
    NK_ASSERT(ctx);
    NK_ASSERT(buffer);
    if (!ctx || !buffer) return;
    buffer->end = ctx->memory.allocated;
}
NK_LIB void
nk_finish(struct nk_context *ctx, struct nk_window *win)
{
    struct nk_popup_buffer *buf;
    struct nk_command *parent_last;
    void *memory;

    NK_ASSERT(ctx);
    NK_ASSERT(win);
    if (!ctx || !win) return;
    nk_finish_buffer(ctx, &win->buffer);
    if (!win->popup.buf.active) return;

    buf = &win->popup.buf;
    if (buf->parent >= ctx->memory.allocated) return; /* no command was allocated */
    memory = ctx->memory.memory.ptr;
    parent_last = nk_ptr_add(struct nk_command, memory, buf->parent);
    parent_last->next = buf->end;
}
/* Appends a chain of commands to the list; `begin` and `last` are offsets. */
NK_INTERN void
nk_append_commands(struct nk_context *ctx, struct nk_command **end,
    nk_size begin, nk_size last)
{
    if (*end) (*end)->next = begin;
    else ctx->first = begin;
    *end = nk_ptr_add(struct nk_command, ctx->memory.memory.ptr, last);
}
NK_INTERN nk_bool
nk_window_is_drawn(const struct nk_context *ctx, const struct nk_window *win)
{
    return win->seq == ctx->seq && !(win->flags & NK_WINDOW_HIDDEN);
}
/* Popups of a window on a surface of its own are on another one again. */
NK_LIB int
nk_popup_surface(const struct nk_window *win)
{
    return win->surface ? win->surface | NK_SURFACE_POPUP : 0;
}
/* Builds one big draw command list out of everything on the selected surface.
 * Nothing else is changed, so it can be repeated for the next one. */
NK_LIB void
nk_build(struct nk_context *ctx)
{
    struct nk_window *it;
    struct nk_command *end = 0;
    struct nk_command_buffer pointer;

    /* draw cursor; this may move the memory */
    nk_zero_struct(pointer);
    nk_command_buffer_init(&pointer, &ctx->memory, NK_CLIPPING_OFF);
    nk_start_buffer(ctx, &pointer);
    if (!ctx->style.cursor_active)
        ctx->style.cursor_active = ctx->style.cursors[NK_CURSOR_ARROW];
    if (ctx->style.cursor_active && !ctx->input.mouse.grabbed && ctx->style.cursor_visible) {
        struct nk_rect mouse_bounds;
        const struct nk_cursor *cursor = ctx->style.cursor_active;
        mouse_bounds.x = ctx->input.mouse.pos.x - cursor->offset.x;
        mouse_bounds.y = ctx->input.mouse.pos.y - cursor->offset.y;
        mouse_bounds.w = cursor->size.x;
        mouse_bounds.h = cursor->size.y;

        nk_draw_image(&pointer, mouse_bounds, &cursor->img, nk_white);
        nk_finish_buffer(ctx, &pointer);
    }

    ctx->first = ctx->memory.allocated;
    for (it = ctx->begin; it; it = it->next) {
        if (it->surface == ctx->surface && nk_window_is_drawn(ctx, it) &&
            it->buffer.last != it->buffer.begin)
            nk_append_commands(ctx, &end, it->buffer.begin, it->buffer.last);
    }
    /* popups lie above all windows */
    for (it = ctx->begin; it; it = it->next) {
        const struct nk_popup_buffer *buf = &it->popup.buf;
        if (!buf->active || !nk_window_is_drawn(ctx, it) ||
            nk_popup_surface(it) != ctx->surface) continue;
        /* without memory the window or the popup may have no commands */
        if ((!end && !ctx->surface) || buf->last < buf->begin ||
            buf->last >= ctx->memory.allocated) continue;
        nk_append_commands(ctx, &end, buf->begin, buf->last);
    }
    if (!end) return;
    /* overlay commands, the cursor lies above all */
    if (ctx->overlay.end != ctx->overlay.begin &&
        !(ctx->surface & NK_SURFACE_POPUP))
        nk_append_commands(ctx, &end, ctx->overlay.begin, ctx->overlay.last);
    end->next = pointer.end != pointer.begin ? pointer.begin : ctx->memory.allocated;
}
NK_API void
nk_select_surface(struct nk_context *ctx, int surface)
{
    NK_ASSERT(ctx);
    if (!ctx) return;
    ctx->surface = surface;
    ctx->build = nk_false;
}
NK_API const struct nk_command*
nk__begin(struct nk_context *ctx)
{
    NK_ASSERT(ctx);
    if (!ctx) return 0;
    if (!ctx->count) return 0;

    if (!ctx->build) {
        nk_build(ctx);
        ctx->build = nk_true;
    }
    if (ctx->first >= ctx->memory.allocated) return 0;
    return nk_ptr_add_const(struct nk_command, ctx->memory.memory.ptr, ctx->first);
}

NK_API const struct nk_command*
nk__next(struct nk_context *ctx, const struct nk_command *cmd)
{
    nk_byte *buffer;
    const struct nk_command *next;
    NK_ASSERT(ctx);
    if (!ctx || !cmd || !ctx->count) return 0;
    if (cmd->next >= ctx->memory.allocated) return 0;
    buffer = (nk_byte*)ctx->memory.memory.ptr;
    next = nk_ptr_add_const(struct nk_command, buffer, cmd->next);
    return next;
}
