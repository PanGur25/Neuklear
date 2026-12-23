/*
 * neuklear_system_gl.h - the part of neuklear_system.h for windows with
 * OpenGL that is the same on every system. neuklear_system.h includes this
 * file itself, it is not meant to be included by programs.
 *
 * The interface is drawn by neuklear_software.h into a transparent picture. Here
 * that picture is laid over what the program has drawn with OpenGL. The state
 * of OpenGL is afterwards the one that the program has left.
 *
 * The functions of OpenGL are asked from the system while the program runs, so
 * no header and no library of OpenGL is needed to build.
 */

#ifdef _WIN32
#define NKP_GL_CALL __stdcall
#else
#define NKP_GL_CALL
#endif

/* Everything used here is part of OpenGL 3.2 core. */
#define NKP_GL_FUNCTIONS(F) \
    F(void, GetIntegerv, (unsigned name, int *values)) \
    F(void, GetBooleanv, (unsigned name, unsigned char *values)) \
    F(unsigned char, IsEnabled, (unsigned what)) \
    F(void, Enable, (unsigned what)) \
    F(void, Disable, (unsigned what)) \
    F(void, Viewport, (int x, int y, int width, int height)) \
    F(void, ColorMask, (unsigned char r, unsigned char g, unsigned char b, \
        unsigned char a)) \
    F(void, PolygonMode, (unsigned face, unsigned mode)) \
    F(void, BlendFuncSeparate, (unsigned from, unsigned to, \
        unsigned from_alpha, unsigned to_alpha)) \
    F(void, BlendEquationSeparate, (unsigned color, unsigned alpha)) \
    F(void, BindFramebuffer, (unsigned target, unsigned framebuffer)) \
    F(void, BindBuffer, (unsigned target, unsigned buffer)) \
    F(void, PixelStorei, (unsigned name, int value)) \
    F(void, ActiveTexture, (unsigned unit)) \
    F(void, GenTextures, (int count, unsigned *textures)) \
    F(void, DeleteTextures, (int count, const unsigned *textures)) \
    F(void, BindTexture, (unsigned target, unsigned texture)) \
    F(void, TexParameteri, (unsigned target, unsigned name, int value)) \
    F(void, TexImage2D, (unsigned target, int level, int inside, int width, \
        int height, int border, unsigned format, unsigned type, \
        const void *pixels)) \
    F(void, TexSubImage2D, (unsigned target, int level, int x, int y, \
        int width, int height, unsigned format, unsigned type, \
        const void *pixels)) \
    F(unsigned, CreateShader, (unsigned type)) \
    F(void, ShaderSource, (unsigned shader, int count, \
        const char *const *text, const int *lengths)) \
    F(void, CompileShader, (unsigned shader)) \
    F(void, DeleteShader, (unsigned shader)) \
    F(unsigned, CreateProgram, (void)) \
    F(void, AttachShader, (unsigned program, unsigned shader)) \
    F(void, LinkProgram, (unsigned program)) \
    F(void, GetProgramiv, (unsigned program, unsigned name, int *value)) \
    F(void, DeleteProgram, (unsigned program)) \
    F(void, UseProgram, (unsigned program)) \
    F(int, GetUniformLocation, (unsigned program, const char *name)) \
    F(void, Uniform1i, (int place, int value)) \
    F(void, GenVertexArrays, (int count, unsigned *arrays)) \
    F(void, DeleteVertexArrays, (int count, const unsigned *arrays)) \
    F(void, BindVertexArray, (unsigned array)) \
    F(void, DrawArrays, (unsigned mode, int first, int count))

struct nkp_gl {
#define NKP_GL_MEMBER(result, name, arguments) \
    result (NKP_GL_CALL *name) arguments;
    NKP_GL_FUNCTIONS(NKP_GL_MEMBER)
#undef NKP_GL_MEMBER
    unsigned program, texture, vertices;
    int height_place; /* of the uniform */
    int width, height; /* of the texture */
};

/* The names of OpenGL that are used here. */
enum {
    NKP_GL_TRIANGLES = 0x0004,
    NKP_GL_SRC_ONE = 1,
    NKP_GL_ONE_MINUS_SRC_ALPHA = 0x0303,
    NKP_GL_FRONT_AND_BACK = 0x0408,
    NKP_GL_POLYGON_MODE = 0x0B40,
    NKP_GL_CULL_FACE = 0x0B44,
    NKP_GL_DEPTH_TEST = 0x0B71,
    NKP_GL_STENCIL_TEST = 0x0B90,
    NKP_GL_VIEWPORT = 0x0BA2,
    NKP_GL_BLEND = 0x0BE2,
    NKP_GL_COLOR_LOGIC_OP = 0x0BF2,
    NKP_GL_SCISSOR_TEST = 0x0C11,
    NKP_GL_COLOR_WRITEMASK = 0x0C23,
    NKP_GL_UNPACK_ROW_LENGTH = 0x0CF2,
    NKP_GL_UNPACK_SKIP_ROWS = 0x0CF3,
    NKP_GL_UNPACK_SKIP_PIXELS = 0x0CF4,
    NKP_GL_UNPACK_ALIGNMENT = 0x0CF5,
    NKP_GL_TEXTURE_2D = 0x0DE1,
    NKP_GL_RGBA = 0x1908,
    NKP_GL_FILL = 0x1B02,
    NKP_GL_FUNC_ADD = 0x8006,
    NKP_GL_BLEND_EQUATION_RGB = 0x8009,
    NKP_GL_RGBA8 = 0x8058,
    NKP_GL_TEXTURE_BINDING_2D = 0x8069,
    NKP_GL_BLEND_DST_RGB = 0x80C8,
    NKP_GL_BLEND_SRC_RGB = 0x80C9,
    NKP_GL_BLEND_DST_ALPHA = 0x80CA,
    NKP_GL_BLEND_SRC_ALPHA = 0x80CB,
    NKP_GL_BGRA = 0x80E1,
    NKP_GL_TEXTURE_MAX_LEVEL = 0x813D,
    NKP_GL_MAJOR_VERSION = 0x821B,
    NKP_GL_MINOR_VERSION = 0x821C,
    NKP_GL_UNSIGNED_INT_8_8_8_8_REV = 0x8367,
    NKP_GL_TEXTURE0 = 0x84C0,
    NKP_GL_ACTIVE_TEXTURE = 0x84E0,
    NKP_GL_VERTEX_ARRAY_BINDING = 0x85B5,
    NKP_GL_BLEND_EQUATION_ALPHA = 0x883D,
    NKP_GL_PIXEL_UNPACK_BUFFER = 0x88EC,
    NKP_GL_PIXEL_UNPACK_BUFFER_BINDING = 0x88EF,
    NKP_GL_FRAGMENT_SHADER = 0x8B30,
    NKP_GL_VERTEX_SHADER = 0x8B31,
    NKP_GL_LINK_STATUS = 0x8B82,
    NKP_GL_CURRENT_PROGRAM = 0x8B8D,
    NKP_GL_RASTERIZER_DISCARD = 0x8C89,
    NKP_GL_DRAW_FRAMEBUFFER_BINDING = 0x8CA6,
    NKP_GL_DRAW_FRAMEBUFFER = 0x8CA9,
    NKP_GL_FRAMEBUFFER_SRGB = 0x8DB9
};

/* Below 3.2 there is no core profile. */
static void
nkp_gl_raise_version(int *major, int *minor)
{
    if (*major > 3 || (*major == 3 && *minor >= 2)) return;
    *major = 3;
    *minor = 2;
}

/* ----------------------------------------------------------------- set up */

static int
nkp_gl_load(struct nkp_gl *gl)
{
    nk_system_gl_proc found;
    /* a pointer of one function type is stored in one of another type: the
     * address is the same, and it is called only as what it is */
#define NKP_GL_LOAD(result, name, arguments) \
    found = nk_system_gl_function("gl" #name); \
    if (!found) return 0; \
    gl->name = (result (NKP_GL_CALL *) arguments)found;
    NKP_GL_FUNCTIONS(NKP_GL_LOAD)
#undef NKP_GL_LOAD
    return 1;
}

static void
nkp_gl_add_shader(struct nkp_gl *gl, unsigned type, const char *text)
{
    const unsigned shader = gl->CreateShader(type);
    gl->ShaderSource(shader, 1, &text, 0);
    gl->CompileShader(shader);
    gl->AttachShader(gl->program, shader);
    gl->DeleteShader(shader); /* it lives as long as the program */
}

static void
nkp_gl_stop(struct nkp_gl *gl)
{
    if (gl->program) gl->DeleteProgram(gl->program);
    if (gl->texture) gl->DeleteTextures(1, &gl->texture);
    if (gl->vertices) gl->DeleteVertexArrays(1, &gl->vertices);
    gl->program = gl->texture = gl->vertices = 0;
}

/* The context has to be the current one, here and below. Returns 0 if it is
 * older than wanted or does not work. */
static int
nkp_gl_start(struct nkp_gl *gl, int major, int minor)
{
    int has_major = 0, has_minor = 0, linked = 0, before = 0;
    if (!nkp_gl_load(gl)) return 0;
    gl->GetIntegerv(NKP_GL_MAJOR_VERSION, &has_major);
    gl->GetIntegerv(NKP_GL_MINOR_VERSION, &has_minor);
    if (has_major < major || (has_major == major && has_minor < minor)) return 0;

    /* one triangle that is larger than the window */
    gl->program = gl->CreateProgram();
    nkp_gl_add_shader(gl, NKP_GL_VERTEX_SHADER,
        "#version 150\n"
        "void main() {\n"
        "    vec2 at = vec2((gl_VertexID & 1) * 4 - 1, (gl_VertexID >> 1) * 4 - 1);\n"
        "    gl_Position = vec4(at, 0.0, 1.0);\n"
        "}\n");
    /* the first row of the picture is the upper one */
    nkp_gl_add_shader(gl, NKP_GL_FRAGMENT_SHADER,
        "#version 150\n"
        "uniform sampler2D picture;\n"
        "uniform int height;\n"
        "out vec4 color;\n"
        "void main() {\n"
        "    ivec2 at = ivec2(gl_FragCoord.xy);\n"
        "    color = texelFetch(picture, ivec2(at.x, height - 1 - at.y), 0);\n"
        "}\n");
    gl->LinkProgram(gl->program);
    gl->GetProgramiv(gl->program, NKP_GL_LINK_STATUS, &linked);
    if (!linked) {
        nkp_gl_stop(gl);
        return 0;
    }
    /* "picture" stays 0, the first texture unit */
    gl->height_place = gl->GetUniformLocation(gl->program, "height");

    gl->GenVertexArrays(1, &gl->vertices);
    gl->GenTextures(1, &gl->texture);
    gl->GetIntegerv(NKP_GL_TEXTURE_BINDING_2D, &before);
    gl->BindTexture(NKP_GL_TEXTURE_2D, gl->texture);
    gl->TexParameteri(NKP_GL_TEXTURE_2D, NKP_GL_TEXTURE_MAX_LEVEL, 0);
    gl->BindTexture(NKP_GL_TEXTURE_2D, (unsigned)before);
    return 1;
}

/* ------------------------------------------------------------------ state */

static const unsigned nkp_gl_switches[] = {
    NKP_GL_BLEND, NKP_GL_CULL_FACE, NKP_GL_DEPTH_TEST, NKP_GL_STENCIL_TEST,
    NKP_GL_SCISSOR_TEST, NKP_GL_COLOR_LOGIC_OP, NKP_GL_RASTERIZER_DISCARD,
    NKP_GL_FRAMEBUFFER_SRGB
};
#define NKP_GL_SWITCHES \
    ((int)(sizeof(nkp_gl_switches) / sizeof(nkp_gl_switches[0])))

/* What drawing the picture changes. */
struct nkp_gl_state {
    unsigned char on[sizeof(nkp_gl_switches) / sizeof(nkp_gl_switches[0])];
    unsigned char mask[4];
    int viewport[4], polygon[2];
    int framebuffer, program, vertices, unit, texture, buffer;
    int from, to, from_alpha, to_alpha, equation, equation_alpha;
    int alignment, row_length, skip_rows, skip_pixels;
};

static void
nkp_gl_save_state(const struct nkp_gl *gl, struct nkp_gl_state *s)
{
    int i;
    memset(s, 0, sizeof(*s));
    for (i = 0; i < NKP_GL_SWITCHES; ++i)
        s->on[i] = gl->IsEnabled(nkp_gl_switches[i]);
    gl->GetBooleanv(NKP_GL_COLOR_WRITEMASK, s->mask);
    gl->GetIntegerv(NKP_GL_VIEWPORT, s->viewport);
    gl->GetIntegerv(NKP_GL_POLYGON_MODE, s->polygon);
    gl->GetIntegerv(NKP_GL_DRAW_FRAMEBUFFER_BINDING, &s->framebuffer);
    gl->GetIntegerv(NKP_GL_CURRENT_PROGRAM, &s->program);
    gl->GetIntegerv(NKP_GL_VERTEX_ARRAY_BINDING, &s->vertices);
    gl->GetIntegerv(NKP_GL_PIXEL_UNPACK_BUFFER_BINDING, &s->buffer);
    gl->GetIntegerv(NKP_GL_BLEND_SRC_RGB, &s->from);
    gl->GetIntegerv(NKP_GL_BLEND_DST_RGB, &s->to);
    gl->GetIntegerv(NKP_GL_BLEND_SRC_ALPHA, &s->from_alpha);
    gl->GetIntegerv(NKP_GL_BLEND_DST_ALPHA, &s->to_alpha);
    gl->GetIntegerv(NKP_GL_BLEND_EQUATION_RGB, &s->equation);
    gl->GetIntegerv(NKP_GL_BLEND_EQUATION_ALPHA, &s->equation_alpha);
    gl->GetIntegerv(NKP_GL_UNPACK_ALIGNMENT, &s->alignment);
    gl->GetIntegerv(NKP_GL_UNPACK_ROW_LENGTH, &s->row_length);
    gl->GetIntegerv(NKP_GL_UNPACK_SKIP_ROWS, &s->skip_rows);
    gl->GetIntegerv(NKP_GL_UNPACK_SKIP_PIXELS, &s->skip_pixels);
    gl->GetIntegerv(NKP_GL_ACTIVE_TEXTURE, &s->unit);
    gl->ActiveTexture(NKP_GL_TEXTURE0);
    gl->GetIntegerv(NKP_GL_TEXTURE_BINDING_2D, &s->texture);
}

static void
nkp_gl_restore_state(const struct nkp_gl *gl, const struct nkp_gl_state *s)
{
    int i;
    for (i = 0; i < NKP_GL_SWITCHES; ++i) {
        if (s->on[i]) gl->Enable(nkp_gl_switches[i]);
        else gl->Disable(nkp_gl_switches[i]);
    }
    gl->ColorMask(s->mask[0], s->mask[1], s->mask[2], s->mask[3]);
    gl->Viewport(s->viewport[0], s->viewport[1], s->viewport[2],
        s->viewport[3]);
    gl->PolygonMode(NKP_GL_FRONT_AND_BACK, (unsigned)s->polygon[0]);
    gl->BindFramebuffer(NKP_GL_DRAW_FRAMEBUFFER, (unsigned)s->framebuffer);
    gl->UseProgram((unsigned)s->program);
    gl->BindVertexArray((unsigned)s->vertices);
    gl->BindBuffer(NKP_GL_PIXEL_UNPACK_BUFFER, (unsigned)s->buffer);
    gl->BlendFuncSeparate((unsigned)s->from, (unsigned)s->to,
        (unsigned)s->from_alpha, (unsigned)s->to_alpha);
    gl->BlendEquationSeparate((unsigned)s->equation,
        (unsigned)s->equation_alpha);
    gl->PixelStorei(NKP_GL_UNPACK_ALIGNMENT, s->alignment);
    gl->PixelStorei(NKP_GL_UNPACK_ROW_LENGTH, s->row_length);
    gl->PixelStorei(NKP_GL_UNPACK_SKIP_ROWS, s->skip_rows);
    gl->PixelStorei(NKP_GL_UNPACK_SKIP_PIXELS, s->skip_pixels);
    gl->BindTexture(NKP_GL_TEXTURE_2D, (unsigned)s->texture);
    gl->ActiveTexture((unsigned)s->unit);
}

/* ------------------------------------------------------------------- draw */

/* The colour to clear the picture with: in it colours are already multiplied
 * by their opacity. */
static struct nk_color
nkp_gl_background(struct nk_color c)
{
    c.r = (nk_byte)((c.r * c.a + 127) / 255);
    c.g = (nk_byte)((c.g * c.a + 127) / 255);
    c.b = (nk_byte)((c.b * c.a + 127) / 255);
    return c;
}

/* Lays the picture over the whole window. It has 32 bits per pixel, opacity in
 * the highest ones, then red, or blue if red_first is 0. "pitch" is the number
 * of bytes from row to row. */
static void
nkp_gl_draw(struct nkp_gl *gl, const void *pixels, int width, int height,
    unsigned pitch, int red_first)
{
    const unsigned format = red_first ? NKP_GL_BGRA : NKP_GL_RGBA;
    struct nkp_gl_state state;
    int i;
    nkp_gl_save_state(gl, &state);

    gl->BindBuffer(NKP_GL_PIXEL_UNPACK_BUFFER, 0);
    gl->PixelStorei(NKP_GL_UNPACK_ALIGNMENT, 4);
    gl->PixelStorei(NKP_GL_UNPACK_ROW_LENGTH, (int)(pitch / 4));
    gl->PixelStorei(NKP_GL_UNPACK_SKIP_ROWS, 0);
    gl->PixelStorei(NKP_GL_UNPACK_SKIP_PIXELS, 0);
    gl->BindTexture(NKP_GL_TEXTURE_2D, gl->texture);
    if (width != gl->width || height != gl->height) {
        gl->TexImage2D(NKP_GL_TEXTURE_2D, 0, NKP_GL_RGBA8, width, height, 0,
            format, NKP_GL_UNSIGNED_INT_8_8_8_8_REV, pixels);
        gl->width = width;
        gl->height = height;
    } else {
        gl->TexSubImage2D(NKP_GL_TEXTURE_2D, 0, 0, 0, width, height, format,
            NKP_GL_UNSIGNED_INT_8_8_8_8_REV, pixels);
    }

    for (i = 0; i < NKP_GL_SWITCHES; ++i) gl->Disable(nkp_gl_switches[i]);
    gl->Enable(NKP_GL_BLEND);
    gl->BlendEquationSeparate(NKP_GL_FUNC_ADD, NKP_GL_FUNC_ADD);
    gl->BlendFuncSeparate(NKP_GL_SRC_ONE, NKP_GL_ONE_MINUS_SRC_ALPHA,
        NKP_GL_SRC_ONE, NKP_GL_ONE_MINUS_SRC_ALPHA);
    gl->ColorMask(1, 1, 1, 1);
    gl->PolygonMode(NKP_GL_FRONT_AND_BACK, NKP_GL_FILL);
    gl->BindFramebuffer(NKP_GL_DRAW_FRAMEBUFFER, 0);
    gl->Viewport(0, 0, width, height);
    gl->UseProgram(gl->program);
    gl->Uniform1i(gl->height_place, height);
    gl->BindVertexArray(gl->vertices);
    gl->DrawArrays(NKP_GL_TRIANGLES, 0, 3);

    nkp_gl_restore_state(gl, &state);
}
