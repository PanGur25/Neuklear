/*
 * neuklear_system_gl_state.h - keeps the state of OpenGL as the program has left
 * it. neuklear_system_gl.h includes this file itself, it is not meant to be
 * included by programs.
 */

static const unsigned nkp_gl_switches[] = {
    NKP_GL_BLEND, NKP_GL_CULL_FACE, NKP_GL_DEPTH_TEST, NKP_GL_STENCIL_TEST,
    NKP_GL_SCISSOR_TEST, NKP_GL_COLOR_LOGIC_OP, NKP_GL_RASTERIZER_DISCARD,
    NKP_GL_FRAMEBUFFER_SRGB, NKP_GL_PRIMITIVE_RESTART
};
#define NKP_GL_SWITCHES \
    ((int)(sizeof(nkp_gl_switches) / sizeof(nkp_gl_switches[0])))

/* How pixels lie in memory when they are sent and when they are read. */
static const unsigned nkp_gl_stores[] = {
    NKP_GL_UNPACK_ALIGNMENT, NKP_GL_UNPACK_ROW_LENGTH, NKP_GL_UNPACK_SKIP_ROWS,
    NKP_GL_UNPACK_SKIP_PIXELS, NKP_GL_PACK_ALIGNMENT, NKP_GL_PACK_ROW_LENGTH,
    NKP_GL_PACK_SKIP_ROWS, NKP_GL_PACK_SKIP_PIXELS
};
#define NKP_GL_STORES \
    ((int)(sizeof(nkp_gl_stores) / sizeof(nkp_gl_stores[0])))

/* What drawing the interface changes. */
struct nkp_gl_state {
    unsigned char on[sizeof(nkp_gl_switches) / sizeof(nkp_gl_switches[0])];
    int store[sizeof(nkp_gl_stores) / sizeof(nkp_gl_stores[0])];
    unsigned char mask[4];
    int viewport[4], scissor[4], polygon[2];
    int framebuffer, read_framebuffer, renderbuffer;
    int program, vertices, points, unpack, pack, unit, texture, sampler;
    int from, to, from_alpha, to_alpha, equation, equation_alpha;
};

static void
nkp_gl_save_state(const struct nkp_gl_functions *f, struct nkp_gl_state *s)
{
    int i;
    memset(s, 0, sizeof(*s));
    for (i = 0; i < NKP_GL_SWITCHES; ++i)
        s->on[i] = f->IsEnabled(nkp_gl_switches[i]);
    for (i = 0; i < NKP_GL_STORES; ++i)
        f->GetIntegerv(nkp_gl_stores[i], &s->store[i]);
    f->GetBooleanv(NKP_GL_COLOR_WRITEMASK, s->mask);
    f->GetIntegerv(NKP_GL_VIEWPORT, s->viewport);
    f->GetIntegerv(NKP_GL_SCISSOR_BOX, s->scissor);
    f->GetIntegerv(NKP_GL_POLYGON_MODE, s->polygon);
    f->GetIntegerv(NKP_GL_DRAW_FRAMEBUFFER_BINDING, &s->framebuffer);
    f->GetIntegerv(NKP_GL_READ_FRAMEBUFFER_BINDING, &s->read_framebuffer);
    f->GetIntegerv(NKP_GL_RENDERBUFFER_BINDING, &s->renderbuffer);
    f->GetIntegerv(NKP_GL_CURRENT_PROGRAM, &s->program);
    f->GetIntegerv(NKP_GL_VERTEX_ARRAY_BINDING, &s->vertices);
    f->GetIntegerv(NKP_GL_ARRAY_BUFFER_BINDING, &s->points);
    f->GetIntegerv(NKP_GL_PIXEL_UNPACK_BUFFER_BINDING, &s->unpack);
    f->GetIntegerv(NKP_GL_PIXEL_PACK_BUFFER_BINDING, &s->pack);
    f->GetIntegerv(NKP_GL_BLEND_SRC_RGB, &s->from);
    f->GetIntegerv(NKP_GL_BLEND_DST_RGB, &s->to);
    f->GetIntegerv(NKP_GL_BLEND_SRC_ALPHA, &s->from_alpha);
    f->GetIntegerv(NKP_GL_BLEND_DST_ALPHA, &s->to_alpha);
    f->GetIntegerv(NKP_GL_BLEND_EQUATION_RGB, &s->equation);
    f->GetIntegerv(NKP_GL_BLEND_EQUATION_ALPHA, &s->equation_alpha);
    f->GetIntegerv(NKP_GL_ACTIVE_TEXTURE, &s->unit);
    f->ActiveTexture(NKP_GL_TEXTURE0);
    f->GetIntegerv(NKP_GL_TEXTURE_BINDING_2D, &s->texture);
    if (f->BindSampler) f->GetIntegerv(NKP_GL_SAMPLER_BINDING, &s->sampler);
}

static void
nkp_gl_restore_state(const struct nkp_gl_functions *f,
    const struct nkp_gl_state *s)
{
    int i;
    for (i = 0; i < NKP_GL_SWITCHES; ++i) {
        if (s->on[i]) f->Enable(nkp_gl_switches[i]);
        else f->Disable(nkp_gl_switches[i]);
    }
    for (i = 0; i < NKP_GL_STORES; ++i)
        f->PixelStorei(nkp_gl_stores[i], s->store[i]);
    f->ColorMask(s->mask[0], s->mask[1], s->mask[2], s->mask[3]);
    f->Viewport(s->viewport[0], s->viewport[1], s->viewport[2],
        s->viewport[3]);
    f->Scissor(s->scissor[0], s->scissor[1], s->scissor[2], s->scissor[3]);
    f->PolygonMode(NKP_GL_FRONT_AND_BACK, (unsigned)s->polygon[0]);
    f->BindFramebuffer(NKP_GL_DRAW_FRAMEBUFFER, (unsigned)s->framebuffer);
    f->BindFramebuffer(NKP_GL_READ_FRAMEBUFFER, (unsigned)s->read_framebuffer);
    f->BindRenderbuffer(NKP_GL_RENDERBUFFER, (unsigned)s->renderbuffer);
    f->UseProgram((unsigned)s->program);
    f->BindVertexArray((unsigned)s->vertices);
    f->BindBuffer(NKP_GL_ARRAY_BUFFER, (unsigned)s->points);
    f->BindBuffer(NKP_GL_PIXEL_UNPACK_BUFFER, (unsigned)s->unpack);
    f->BindBuffer(NKP_GL_PIXEL_PACK_BUFFER, (unsigned)s->pack);
    f->BlendFuncSeparate((unsigned)s->from, (unsigned)s->to,
        (unsigned)s->from_alpha, (unsigned)s->to_alpha);
    f->BlendEquationSeparate((unsigned)s->equation,
        (unsigned)s->equation_alpha);
    f->BindTexture(NKP_GL_TEXTURE_2D, (unsigned)s->texture);
    if (f->BindSampler) f->BindSampler(0, (unsigned)s->sampler);
    f->ActiveTexture((unsigned)s->unit);
}

/* After nkp_gl_save_state(): what both ways of drawing need. Colours are
 * multiplied by their opacity already. "row" is the length of a row of the
 * pixels in memory. */
static void
nkp_gl_set_state(const struct nkp_gl_functions *f, int row)
{
    int i;
    for (i = 0; i < NKP_GL_SWITCHES; ++i) f->Disable(nkp_gl_switches[i]);
    for (i = 0; i < NKP_GL_STORES; ++i) {
        const unsigned store = nkp_gl_stores[i];
        f->PixelStorei(store, store == NKP_GL_UNPACK_ALIGNMENT ||
            store == NKP_GL_PACK_ALIGNMENT ? 4 : 0);
    }
    f->PixelStorei(NKP_GL_UNPACK_ROW_LENGTH, row);
    f->PixelStorei(NKP_GL_PACK_ROW_LENGTH, row);
    f->BindBuffer(NKP_GL_PIXEL_UNPACK_BUFFER, 0);
    f->BindBuffer(NKP_GL_PIXEL_PACK_BUFFER, 0);
    f->Enable(NKP_GL_BLEND);
    f->BlendEquationSeparate(NKP_GL_FUNC_ADD, NKP_GL_FUNC_ADD);
    f->BlendFuncSeparate(NKP_GL_SRC_ONE, NKP_GL_ONE_MINUS_SRC_ALPHA,
        NKP_GL_SRC_ONE, NKP_GL_ONE_MINUS_SRC_ALPHA);
    f->ColorMask(1, 1, 1, 1);
    f->PolygonMode(NKP_GL_FRONT_AND_BACK, NKP_GL_FILL);
    if (f->BindSampler) f->BindSampler(0, 0);
}
