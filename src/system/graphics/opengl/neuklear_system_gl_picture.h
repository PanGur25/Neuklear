/*
 * neuklear_system_gl_picture.h - the interface over OpenGL, drawn by the
 * processor. neuklear_system_gl.h includes this file itself, it is not meant
 * to be included by programs.
 *
 * neuklear_software.h draws the interface into a transparent picture as large
 * as the window. Here that picture is laid over what the program has drawn.
 */

struct nkp_gl {
    struct nkp_card card;
    struct nkp_gl_functions call;
    struct nkp_gl_context context;
    unsigned program, texture, vertices;
    int height_place; /* of the uniform */
    int width, height; /* of the texture */
};

static void
nkp_gl_stop(struct nkp_gl *gl)
{
    const struct nkp_gl_functions *f = &gl->call;
    if (gl->program) f->DeleteProgram(gl->program);
    if (gl->texture) f->DeleteTextures(1, &gl->texture);
    if (gl->vertices) f->DeleteVertexArrays(1, &gl->vertices);
}

static int
nkp_gl_start(struct nkp_gl *gl)
{
    const struct nkp_gl_functions *f = &gl->call;
    int before = 0;

    /* one triangle that is larger than the window */
    gl->program = f->CreateProgram();
    nkp_gl_add_shader(f, gl->program, NKP_GL_VERTEX_SHADER,
        "#version 150\n"
        "void main() {\n"
        "    vec2 at = vec2((gl_VertexID & 1) * 4 - 1, (gl_VertexID >> 1) * 4 - 1);\n"
        "    gl_Position = vec4(at, 0.0, 1.0);\n"
        "}\n");
    /* the first row of the picture is the upper one */
    nkp_gl_add_shader(f, gl->program, NKP_GL_FRAGMENT_SHADER,
        "#version 150\n"
        "uniform sampler2D picture;\n"
        "uniform int height;\n"
        "out vec4 color;\n"
        "void main() {\n"
        "    ivec2 at = ivec2(gl_FragCoord.xy);\n"
        "    color = texelFetch(picture, ivec2(at.x, height - 1 - at.y), 0);\n"
        "}\n");
    if (!nkp_gl_link(f, gl->program)) return 0;
    /* "picture" stays 0, the first texture unit */
    gl->height_place = f->GetUniformLocation(gl->program, "height");

    f->GenVertexArrays(1, &gl->vertices);
    f->GenTextures(1, &gl->texture);
    f->GetIntegerv(NKP_GL_TEXTURE_BINDING_2D, &before);
    f->BindTexture(NKP_GL_TEXTURE_2D, gl->texture);
    f->TexParameteri(NKP_GL_TEXTURE_2D, NKP_GL_TEXTURE_MAX_LEVEL, 0);
    f->BindTexture(NKP_GL_TEXTURE_2D, (unsigned)before);
    return 1;
}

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

static void
nkp_card_draw(struct nkp_renderer *r, struct nk_software_context *gui,
    struct nk_color background)
{
    struct nkp_gl *gl = (struct nkp_gl*)r;
    /* 32 bits per pixel, opacity in the highest ones, then red or blue */
    const struct rfb_target *from = &gui->target;
    const unsigned format = from->pl.rshift == 16 ? NKP_GL_BGRA : NKP_GL_RGBA;
    const struct nkp_gl_functions *f = &gl->call;
    struct nkp_gl_state state;

    nk_software_render(gui, nkp_gl_background(background), 1);
    if (!from->pixels) return;
    nkp_gl_use_context(&gl->context);
    nkp_gl_save_state(f, &state);
    nkp_gl_set_state(f, (int)(from->pitch / 4));
    f->BindTexture(NKP_GL_TEXTURE_2D, gl->texture);
    if (from->width != gl->width || from->height != gl->height) {
        f->TexImage2D(NKP_GL_TEXTURE_2D, 0, NKP_GL_RGBA8, from->width,
            from->height, 0, format, NKP_GL_UNSIGNED_INT_8_8_8_8_REV,
            from->pixels);
        gl->width = from->width;
        gl->height = from->height;
    } else {
        f->TexSubImage2D(NKP_GL_TEXTURE_2D, 0, 0, 0, from->width, from->height,
            format, NKP_GL_UNSIGNED_INT_8_8_8_8_REV, from->pixels);
    }
    f->BindFramebuffer(NKP_GL_DRAW_FRAMEBUFFER, 0);
    f->Viewport(0, 0, from->width, from->height);
    f->UseProgram(gl->program);
    f->Uniform1i(gl->height_place, from->height);
    f->BindVertexArray(gl->vertices);
    f->DrawArrays(NKP_GL_TRIANGLES, 0, 3);
    nkp_gl_restore_state(f, &state);
}

static void
nkp_card_draw_surface(struct nkp_renderer *r, struct nk_software_context *gui,
    int surface, void *pixels, int width, int height, unsigned pitch, int left,
    int top, struct nk_color background)
{
    (void)r;
    nk_software_draw_surface(gui, surface, pixels, (unsigned)width,
        (unsigned)height, pitch, left, top, background);
}

static void
nkp_card_remove_image(struct nkp_renderer *r, struct nk_software_context *gui,
    struct nk_image image)
{
    (void)r;
    nk_software_remove_image(gui, image);
}
