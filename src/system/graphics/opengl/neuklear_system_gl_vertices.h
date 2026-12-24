/*
 * neuklear_system_gl_vertices.h - the interface drawn with OpenGL by the
 * graphics card. neuklear_system_gl.h includes this file itself, it is not meant
 * to be included by programs.
 */

struct nkp_gl {
    struct nkp_card card;
    struct nkp_gl_functions call;
    struct nkp_gl_context context;
    unsigned program, vertices, points, indices;
    int place_place, straight_place; /* of the uniforms */

    /* a view that goes into memory is drawn into this buffer */
    unsigned framebuffer, renderbuffer;
    int width, height; /* of the renderbuffer */

    struct nkp_gl_state state; /* of the program, while a view is drawn */
    struct nkp_view view;
    int is_in_memory; /* then the first row is the low one for OpenGL */
};

/* ----------------------------------------------------------------- set up */

static void
nkp_gl_stop(struct nkp_gl *gl)
{
    const struct nkp_gl_functions *f = &gl->call;
    nkp_stop_card(&gl->card);
    if (gl->framebuffer) f->DeleteFramebuffers(1, &gl->framebuffer);
    if (gl->renderbuffer) f->DeleteRenderbuffers(1, &gl->renderbuffer);
    if (gl->points) f->DeleteBuffers(1, &gl->points);
    if (gl->indices) f->DeleteBuffers(1, &gl->indices);
    if (gl->vertices) f->DeleteVertexArrays(1, &gl->vertices);
    if (gl->program) f->DeleteProgram(gl->program);
}

static int
nkp_gl_add_program(struct nkp_gl *gl)
{
    const struct nkp_gl_functions *f = &gl->call;
    gl->program = f->CreateProgram();
    nkp_gl_add_shader(f, gl->program, NKP_GL_VERTEX_SHADER,
        "#version 150\n"
        "uniform vec4 place;\n"
        "in vec2 at;\n"
        "in vec2 uv;\n"
        "in vec4 color;\n"
        "out vec2 where;\n"
        "out vec4 ink;\n"
        "void main() {\n"
        "    where = uv;\n"
        "    ink = vec4(color.rgb * color.a, color.a);\n"
        "    gl_Position = vec4(at * place.xy + place.zw, 0.0, 1.0);\n"
        "}\n");
    nkp_gl_add_shader(f, gl->program, NKP_GL_FRAGMENT_SHADER,
        "#version 150\n"
        "uniform sampler2D picture;\n"
        "uniform int straight;\n"
        "in vec2 where;\n"
        "in vec4 ink;\n"
        "out vec4 result;\n"
        "void main() {\n"
        "    vec4 c = texture(picture, where);\n"
        "    if (straight != 0) c.rgb *= c.a;\n"
        "    result = c * ink;\n"
        "}\n");
    f->BindAttribLocation(gl->program, 0, "at");
    f->BindAttribLocation(gl->program, 1, "uv");
    f->BindAttribLocation(gl->program, 2, "color");
    if (!nkp_gl_link(f, gl->program)) return 0;
    /* "picture" stays 0, the first texture unit */
    gl->place_place = f->GetUniformLocation(gl->program, "place");
    gl->straight_place = f->GetUniformLocation(gl->program, "straight");
    return 1;
}

static void
nkp_gl_add_vertices(struct nkp_gl *gl)
{
    const struct nkp_gl_functions *f = &gl->call;
    const int size = (int)sizeof(struct nkp_vertex);
    int vertices = 0, points = 0;
    f->GetIntegerv(NKP_GL_VERTEX_ARRAY_BINDING, &vertices);
    f->GetIntegerv(NKP_GL_ARRAY_BUFFER_BINDING, &points);
    f->GenVertexArrays(1, &gl->vertices);
    f->GenBuffers(1, &gl->points);
    f->GenBuffers(1, &gl->indices);
    f->BindVertexArray(gl->vertices);
    f->BindBuffer(NKP_GL_ARRAY_BUFFER, gl->points);
    f->BindBuffer(NKP_GL_ELEMENT_ARRAY_BUFFER, gl->indices);
    f->EnableVertexAttribArray(0);
    f->EnableVertexAttribArray(1);
    f->EnableVertexAttribArray(2);
    f->VertexAttribPointer(0, 2, NKP_GL_FLOAT, 0, size,
        (const void*)NK_OFFSETOF(struct nkp_vertex, at));
    f->VertexAttribPointer(1, 2, NKP_GL_FLOAT, 0, size,
        (const void*)NK_OFFSETOF(struct nkp_vertex, uv));
    f->VertexAttribPointer(2, 4, NKP_GL_UNSIGNED_BYTE, 1, size,
        (const void*)NK_OFFSETOF(struct nkp_vertex, color));
    f->BindVertexArray((unsigned)vertices);
    f->BindBuffer(NKP_GL_ARRAY_BUFFER, (unsigned)points);
}

static int
nkp_gl_start(struct nkp_gl *gl)
{
    nkp_start_card(&gl->card);
    if (!nkp_gl_add_program(gl)) return 0;
    nkp_gl_add_vertices(gl);
    return 1;
}

/* --------------------------------------------------------------- textures */

static nk_handle
nkp_gl_add_texture(struct nkp_card *card, const nk_byte *rgba, int width,
    int height, int has_smaller)
{
    const struct nkp_gl_functions *f = &((struct nkp_gl*)card)->call;
    unsigned name = 0;
    int limit = 0;
    f->GetIntegerv(NKP_GL_MAX_TEXTURE_SIZE, &limit);
    if (width > limit || height > limit) return nk_handle_ptr(0);
    f->GenTextures(1, &name);
    f->BindTexture(NKP_GL_TEXTURE_2D, name);
    f->PixelStorei(NKP_GL_UNPACK_ROW_LENGTH, 0);
    f->TexImage2D(NKP_GL_TEXTURE_2D, 0, NKP_GL_RGBA8, width, height, 0,
        NKP_GL_RGBA, NKP_GL_UNSIGNED_BYTE, rgba);
    f->TexParameteri(NKP_GL_TEXTURE_2D, NKP_GL_TEXTURE_WRAP_S,
        NKP_GL_CLAMP_TO_EDGE);
    f->TexParameteri(NKP_GL_TEXTURE_2D, NKP_GL_TEXTURE_WRAP_T,
        NKP_GL_CLAMP_TO_EDGE);
    f->TexParameteri(NKP_GL_TEXTURE_2D, NKP_GL_TEXTURE_MIN_FILTER,
        has_smaller ? NKP_GL_LINEAR_MIPMAP_LINEAR : NKP_GL_LINEAR);
    if (has_smaller) f->GenerateMipmap(NKP_GL_TEXTURE_2D);
    return nk_handle_id((int)name);
}

static int
nkp_gl_update_texture(struct nkp_card *card, nk_handle texture, const nk_byte *rgba,
    int width, int height, int with_smaller)
{
    const struct nkp_gl_functions *f = &((struct nkp_gl*)card)->call;
    f->BindTexture(NKP_GL_TEXTURE_2D, (unsigned)texture.id);
    f->PixelStorei(NKP_GL_UNPACK_ROW_LENGTH, 0);
    f->TexSubImage2D(NKP_GL_TEXTURE_2D, 0, 0, 0, width, height, NKP_GL_RGBA,
        NKP_GL_UNSIGNED_BYTE, rgba);
    if (with_smaller) f->GenerateMipmap(NKP_GL_TEXTURE_2D);
    return 1;
}

static void
nkp_gl_remove_texture(struct nkp_card *card, nk_handle texture)
{
    const unsigned name = (unsigned)texture.id;
    ((struct nkp_gl*)card)->call.DeleteTextures(1, &name);
}

static nk_handle
nkp_gl_find_texture(struct nkp_card *card, nk_handle image)
{
    /* the number of a texture and nothing else, see nk_image_id() */
    if (nk_handle_id(image.id).ptr == image.ptr &&
        ((struct nkp_gl*)card)->call.IsTexture((unsigned)image.id))
        return image;
    return nk_handle_ptr(0);
}

/* ------------------------------------------------------------------- draw */

/* Binds a buffer that is at least as large as wanted. */
static int
nkp_gl_use_buffer(struct nkp_gl *gl, int width, int height)
{
    const struct nkp_gl_functions *f = &gl->call;
    if (!gl->framebuffer) {
        f->GenFramebuffers(1, &gl->framebuffer);
        f->GenRenderbuffers(1, &gl->renderbuffer);
    }
    f->BindFramebuffer(NKP_GL_FRAMEBUFFER, gl->framebuffer);
    if (width > gl->width || height > gl->height) {
        gl->width = rfb_max(width, gl->width);
        gl->height = rfb_max(height, gl->height);
        f->BindRenderbuffer(NKP_GL_RENDERBUFFER, gl->renderbuffer);
        f->RenderbufferStorage(NKP_GL_RENDERBUFFER, NKP_GL_RGBA8, gl->width,
            gl->height);
        f->FramebufferRenderbuffer(NKP_GL_FRAMEBUFFER,
            NKP_GL_COLOR_ATTACHMENT0, NKP_GL_RENDERBUFFER, gl->renderbuffer);
    }
    if (f->CheckFramebufferStatus(NKP_GL_FRAMEBUFFER) ==
        NKP_GL_FRAMEBUFFER_COMPLETE) return 1;
    gl->width = gl->height = 0; /* try again next time */
    return 0;
}

static int
nkp_gl_start_view(struct nkp_card *card, const struct nkp_view *view,
    const struct nkp_mesh *mesh, int is_in_memory)
{
    struct nkp_gl *gl = (struct nkp_gl*)card;
    const struct nkp_gl_functions *f = &gl->call;
    float place[4];
    gl->view = *view;
    gl->is_in_memory = is_in_memory;
    nkp_gl_use_context(&gl->context);
    nkp_gl_save_state(f, &gl->state);
    nkp_gl_set_state(f, 0);
    if (!is_in_memory) {
        f->BindFramebuffer(NKP_GL_DRAW_FRAMEBUFFER, 0);
    } else if (!nkp_gl_use_buffer(gl, view->width, view->height)) {
        nkp_gl_restore_state(f, &gl->state);
        return 0;
    }
    nkp_get_place(view, is_in_memory, place);
    f->Viewport(0, 0, view->width, view->height);
    f->UseProgram(gl->program);
    f->Uniform4f(gl->place_place, place[0], place[1], place[2], place[3]);
    f->BindVertexArray(gl->vertices);
    f->BindBuffer(NKP_GL_ARRAY_BUFFER, gl->points);
    f->BufferData(NKP_GL_ARRAY_BUFFER, (nk_ptr)mesh->corners_size,
        mesh->corners, NKP_GL_STREAM_DRAW);
    f->BufferData(NKP_GL_ELEMENT_ARRAY_BUFFER, (nk_ptr)mesh->order_size,
        mesh->order, NKP_GL_STREAM_DRAW);
    f->Enable(NKP_GL_SCISSOR_TEST);
    return 1;
}

static void
nkp_gl_draw(struct nkp_card *card, const struct nkp_part *part)
{
    struct nkp_gl *gl = (struct nkp_gl*)card;
    const struct nkp_gl_functions *f = &gl->call;
    const struct rfb_box *b = &part->box;
    f->BindTexture(NKP_GL_TEXTURE_2D, (unsigned)part->texture.id);
    if (!part->straight) /* that of the program stays as it is */
        f->TexParameteri(NKP_GL_TEXTURE_2D, NKP_GL_TEXTURE_MAG_FILTER,
            part->sharp ? NKP_GL_NEAREST : NKP_GL_LINEAR);
    f->Uniform1i(gl->straight_place, part->straight);
    f->Scissor(b->x0, gl->is_in_memory ? b->y0 : gl->view.height - b->y1,
        b->x1 - b->x0, b->y1 - b->y0);
    f->DrawElements(NKP_GL_TRIANGLES, (int)part->count,
        sizeof(nk_draw_index) == 2 ? NKP_GL_UNSIGNED_SHORT :
        NKP_GL_UNSIGNED_INT,
        (const void*)((nk_size)part->first * sizeof(nk_draw_index)));
}

static void
nkp_gl_end_view(struct nkp_card *card, void *pixels, unsigned pitch,
    int is_bgra)
{
    struct nkp_gl *gl = (struct nkp_gl*)card;
    const struct nkp_gl_functions *f = &gl->call;
    if (pixels) {
        f->PixelStorei(NKP_GL_PACK_ROW_LENGTH, (int)(pitch / 4));
        f->ReadPixels(0, 0, gl->view.width, gl->view.height,
            is_bgra ? NKP_GL_BGRA : NKP_GL_RGBA,
            NKP_GL_UNSIGNED_INT_8_8_8_8_REV, pixels);
    }
    nkp_gl_restore_state(f, &gl->state);
}
