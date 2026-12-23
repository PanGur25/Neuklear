/* test_graphics_gl.h - the part of test_graphics.c for OpenGL. */

static const struct nkp_gl_functions*
gl_functions(void)
{
    return &((struct nkp_gl*)window_card())->call;
}

static struct nk_system*
open_gl(void)
{
    return nk_system_open_gl("test", WIDTH, HEIGHT, 3, 2);
}

static void
check_gl(void)
{
    CHECK(gl_functions()->GetError() == 0);
}

static struct nk_image
add_gl_texture(const nk_byte *rgba)
{
    const struct nkp_gl_functions *f = gl_functions();
    unsigned texture = 0;
    int before = 0;
    f->GetIntegerv(NKP_GL_TEXTURE_BINDING_2D, &before);
    f->GenTextures(1, &texture);
    f->BindTexture(NKP_GL_TEXTURE_2D, texture);
    f->TexParameteri(NKP_GL_TEXTURE_2D, NKP_GL_TEXTURE_MAX_LEVEL, 0);
    f->TexImage2D(NKP_GL_TEXTURE_2D, 0, NKP_GL_RGBA8, 64, 64, 0, NKP_GL_RGBA,
        NKP_GL_UNSIGNED_BYTE, rgba);
    f->BindTexture(NKP_GL_TEXTURE_2D, (unsigned)before);
    return nk_image_id((int)texture);
}

/* A number that is no texture any more must not do any harm. */
static void
remove_gl_texture(struct nk_image image)
{
    const unsigned texture = (unsigned)image.handle.id;
    struct nk_command_buffer *b;
    gl_functions()->DeleteTextures(1, &texture);
    b = begin_canvas();
    nk_draw_image(b, nk_rect(20, 20, 200, 200), &image, nk_white);
    end_canvas();
    nkp_card_draw_surface(window->renderer, window->gui, 0, by_card, WIDTH, HEIGHT,
        WIDTH * 4, 0, 0, nk_rgb(BACK_R, BACK_G, BACK_B));
    CHECK(at(by_card, 120, 60) == 0x283C50);
    end_frame();
    check_gl();
}

static void
fill_gl(void)
{
    typedef void (NKP_GL_CALL *color_type)(float, float, float, float);
    typedef void (NKP_GL_CALL *clear_type)(unsigned);
    ((color_type)nk_system_gl_function("glClearColor"))(BACK_R / 255.0f,
        BACK_G / 255.0f, BACK_B / 255.0f, 1);
    ((clear_type)nk_system_gl_function("glClear"))(0x4000);
}

static void
read_gl(nk_uint *pixels)
{
    int i;
    gl_functions()->ReadPixels(0, 0, WIDTH, HEIGHT, NKP_GL_BGRA,
        NKP_GL_UNSIGNED_INT_8_8_8_8_REV, pixels);
    for (i = 0; i < WIDTH * HEIGHT / 2; ++i) { /* the upper row first */
        const int other = (HEIGHT - 1 - i / WIDTH) * WIDTH + i % WIDTH;
        const nk_uint keep = pixels[i];
        pixels[i] = pixels[other];
        pixels[other] = keep;
    }
}

/* A program that has set everything in its own way finds it unchanged. */
static void
test_gl_state(void)
{
    const struct nkp_gl_functions *f = gl_functions();
    struct nkp_gl_state before, after;
    unsigned names[4];
    f->GenVertexArrays(1, &names[0]);
    f->GenBuffers(2, &names[1]);
    f->GenTextures(1, &names[3]);
    f->BindVertexArray(names[0]);
    f->BindBuffer(NKP_GL_ARRAY_BUFFER, names[1]);
    f->BindBuffer(NKP_GL_ELEMENT_ARRAY_BUFFER, names[2]);
    f->ActiveTexture(NKP_GL_TEXTURE0 + 3);
    f->BindTexture(NKP_GL_TEXTURE_2D, names[3]);
    f->Enable(NKP_GL_DEPTH_TEST);
    f->Enable(NKP_GL_CULL_FACE);
    f->Enable(NKP_GL_SCISSOR_TEST);
    f->Scissor(1, 2, 3, 4);
    f->Viewport(5, 6, 7, 8);
    f->ColorMask(1, 0, 1, 0);
    f->PixelStorei(NKP_GL_UNPACK_ALIGNMENT, 1);
    f->PixelStorei(NKP_GL_PACK_ROW_LENGTH, 77);
    f->BlendFuncSeparate(NKP_GL_ONE_MINUS_SRC_ALPHA, NKP_GL_SRC_ONE,
        NKP_GL_SRC_ONE, NKP_GL_SRC_ONE);
    nkp_gl_save_state(f, &before);
    f->ActiveTexture(NKP_GL_TEXTURE0 + 3);
    CHECK(nk_system_begin_frame(window));
    build_widgets();
    draw_both(0, 0);
    compare("state");
    end_frame();
    nkp_gl_save_state(f, &after);
    CHECK(!memcmp(&before, &after, sizeof(before)));
    CHECK(before.vertices == (int)names[0] && before.points == (int)names[1]);
    check_gl();
}

static const struct way way_gl = {"opengl", open_gl, add_gl_texture,
    remove_gl_texture, fill_gl, read_gl, check_gl, test_gl_state};
