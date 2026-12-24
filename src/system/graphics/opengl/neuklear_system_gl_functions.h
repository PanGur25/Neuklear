/*
 * neuklear_system_gl_functions.h - the names of OpenGL. neuklear_system_gl.h
 * includes this file itself, it is not meant to be included by programs.
 *
 * The functions are asked from the system while the program runs, so no header
 * and no library of OpenGL is needed to build.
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
    F(unsigned, GetError, (void)) \
    F(void, DrawArrays, (unsigned mode, int first, int count)) \
    F(void, DrawElements, (unsigned mode, int count, unsigned type, \
        const void *offset)) \
    F(void, Scissor, (int x, int y, int width, int height)) \
    F(unsigned char, IsTexture, (unsigned texture)) \
    F(void, GenerateMipmap, (unsigned target)) \
    F(void, BindAttribLocation, (unsigned program, unsigned place, \
        const char *name)) \
    F(void, Uniform4f, (int place, float x, float y, float z, float w)) \
    F(void, GenBuffers, (int count, unsigned *buffers)) \
    F(void, DeleteBuffers, (int count, const unsigned *buffers)) \
    F(void, BufferData, (unsigned target, nk_ptr size, const void *data, \
        unsigned usage)) \
    F(void, EnableVertexAttribArray, (unsigned place)) \
    F(void, VertexAttribPointer, (unsigned place, int size, unsigned type, \
        unsigned char normalized, int stride, const void *offset)) \
    F(void, GenFramebuffers, (int count, unsigned *framebuffers)) \
    F(void, DeleteFramebuffers, (int count, const unsigned *framebuffers)) \
    F(unsigned, CheckFramebufferStatus, (unsigned target)) \
    F(void, FramebufferRenderbuffer, (unsigned target, unsigned part, \
        unsigned kind, unsigned renderbuffer)) \
    F(void, GenRenderbuffers, (int count, unsigned *renderbuffers)) \
    F(void, DeleteRenderbuffers, (int count, const unsigned *renderbuffers)) \
    F(void, BindRenderbuffer, (unsigned target, unsigned renderbuffer)) \
    F(void, RenderbufferStorage, (unsigned target, unsigned format, \
        int width, int height)) \
    F(void, ReadPixels, (int x, int y, int width, int height, \
        unsigned format, unsigned type, void *pixels))

struct nkp_gl_functions {
#define NKP_GL_MEMBER(result, name, arguments) \
    result (NKP_GL_CALL *name) arguments;
    NKP_GL_FUNCTIONS(NKP_GL_MEMBER)
#undef NKP_GL_MEMBER
    /* newer than 3.2: 0 if there is none */
    void (NKP_GL_CALL *BindSampler) (unsigned unit, unsigned sampler);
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
    NKP_GL_SCISSOR_BOX = 0x0C10,
    NKP_GL_SCISSOR_TEST = 0x0C11,
    NKP_GL_COLOR_WRITEMASK = 0x0C23,
    NKP_GL_UNPACK_ROW_LENGTH = 0x0CF2,
    NKP_GL_UNPACK_SKIP_ROWS = 0x0CF3,
    NKP_GL_UNPACK_SKIP_PIXELS = 0x0CF4,
    NKP_GL_UNPACK_ALIGNMENT = 0x0CF5,
    NKP_GL_PACK_ROW_LENGTH = 0x0D02,
    NKP_GL_PACK_SKIP_ROWS = 0x0D03,
    NKP_GL_PACK_SKIP_PIXELS = 0x0D04,
    NKP_GL_PACK_ALIGNMENT = 0x0D05,
    NKP_GL_MAX_TEXTURE_SIZE = 0x0D33,
    NKP_GL_TEXTURE_2D = 0x0DE1,
    NKP_GL_UNSIGNED_BYTE = 0x1401,
    NKP_GL_UNSIGNED_SHORT = 0x1403,
    NKP_GL_UNSIGNED_INT = 0x1405,
    NKP_GL_FLOAT = 0x1406,
    NKP_GL_RGBA = 0x1908,
    NKP_GL_FILL = 0x1B02,
    NKP_GL_NEAREST = 0x2600,
    NKP_GL_LINEAR = 0x2601,
    NKP_GL_LINEAR_MIPMAP_LINEAR = 0x2703,
    NKP_GL_TEXTURE_MAG_FILTER = 0x2800,
    NKP_GL_TEXTURE_MIN_FILTER = 0x2801,
    NKP_GL_TEXTURE_WRAP_S = 0x2802,
    NKP_GL_TEXTURE_WRAP_T = 0x2803,
    NKP_GL_FUNC_ADD = 0x8006,
    NKP_GL_BLEND_EQUATION_RGB = 0x8009,
    NKP_GL_RGBA8 = 0x8058,
    NKP_GL_TEXTURE_BINDING_2D = 0x8069,
    NKP_GL_BLEND_DST_RGB = 0x80C8,
    NKP_GL_BLEND_SRC_RGB = 0x80C9,
    NKP_GL_BLEND_DST_ALPHA = 0x80CA,
    NKP_GL_BLEND_SRC_ALPHA = 0x80CB,
    NKP_GL_BGRA = 0x80E1,
    NKP_GL_CLAMP_TO_EDGE = 0x812F,
    NKP_GL_TEXTURE_MAX_LEVEL = 0x813D,
    NKP_GL_MAJOR_VERSION = 0x821B,
    NKP_GL_MINOR_VERSION = 0x821C,
    NKP_GL_UNSIGNED_INT_8_8_8_8_REV = 0x8367,
    NKP_GL_TEXTURE0 = 0x84C0,
    NKP_GL_ACTIVE_TEXTURE = 0x84E0,
    NKP_GL_VERTEX_ARRAY_BINDING = 0x85B5,
    NKP_GL_BLEND_EQUATION_ALPHA = 0x883D,
    NKP_GL_ARRAY_BUFFER = 0x8892,
    NKP_GL_ELEMENT_ARRAY_BUFFER = 0x8893,
    NKP_GL_ARRAY_BUFFER_BINDING = 0x8894,
    NKP_GL_STREAM_DRAW = 0x88E0,
    NKP_GL_PIXEL_PACK_BUFFER = 0x88EB,
    NKP_GL_PIXEL_UNPACK_BUFFER = 0x88EC,
    NKP_GL_PIXEL_PACK_BUFFER_BINDING = 0x88ED,
    NKP_GL_PIXEL_UNPACK_BUFFER_BINDING = 0x88EF,
    NKP_GL_SAMPLER_BINDING = 0x8919,
    NKP_GL_FRAGMENT_SHADER = 0x8B30,
    NKP_GL_VERTEX_SHADER = 0x8B31,
    NKP_GL_LINK_STATUS = 0x8B82,
    NKP_GL_CURRENT_PROGRAM = 0x8B8D,
    NKP_GL_RASTERIZER_DISCARD = 0x8C89,
    NKP_GL_DRAW_FRAMEBUFFER_BINDING = 0x8CA6,
    NKP_GL_RENDERBUFFER_BINDING = 0x8CA7,
    NKP_GL_READ_FRAMEBUFFER = 0x8CA8,
    NKP_GL_DRAW_FRAMEBUFFER = 0x8CA9,
    NKP_GL_READ_FRAMEBUFFER_BINDING = 0x8CAA,
    NKP_GL_FRAMEBUFFER_COMPLETE = 0x8CD5,
    NKP_GL_COLOR_ATTACHMENT0 = 0x8CE0,
    NKP_GL_FRAMEBUFFER = 0x8D40,
    NKP_GL_RENDERBUFFER = 0x8D41,
    NKP_GL_FRAMEBUFFER_SRGB = 0x8DB9,
    NKP_GL_PRIMITIVE_RESTART = 0x8F9D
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
nkp_gl_load(struct nkp_gl_functions *f)
{
    nk_system_gl_proc found;
    /* a pointer of one function type is stored in one of another type: the
     * address is the same, and it is called only as what it is */
#define NKP_GL_LOAD(result, name, arguments) \
    found = nk_system_gl_function("gl" #name); \
    if (!found) return 0; \
    f->name = (result (NKP_GL_CALL *) arguments)found;
    NKP_GL_FUNCTIONS(NKP_GL_LOAD)
#undef NKP_GL_LOAD
    return 1;
}

/* Loads the functions. Returns 0 if OpenGL is older than wanted. */
static int
nkp_gl_ask(struct nkp_gl_functions *f, int major, int minor)
{
    int has_major = 0, has_minor = 0;
    if (!nkp_gl_load(f)) return 0;
    f->GetIntegerv(NKP_GL_MAJOR_VERSION, &has_major);
    f->GetIntegerv(NKP_GL_MINOR_VERSION, &has_minor);
    if (has_major < major || (has_major == major && has_minor < minor)) return 0;
    f->BindSampler = 0;
    if (has_major > 3 || has_minor >= 3)
        f->BindSampler = (void (NKP_GL_CALL *)(unsigned, unsigned))
            nk_system_gl_function("glBindSampler");
    return 1;
}

static void
nkp_gl_add_shader(const struct nkp_gl_functions *f, unsigned program,
    unsigned type, const char *text)
{
    const unsigned shader = f->CreateShader(type);
    f->ShaderSource(shader, 1, &text, 0);
    f->CompileShader(shader);
    f->AttachShader(program, shader);
    f->DeleteShader(shader); /* it lives as long as the program */
}

static int
nkp_gl_link(const struct nkp_gl_functions *f, unsigned program)
{
    int linked = 0;
    f->LinkProgram(program);
    f->GetProgramiv(program, NKP_GL_LINK_STATUS, &linked);
    return linked;
}
