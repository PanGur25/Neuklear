/* A turning cube in OpenGL 3.2. */

#ifndef APIENTRY /* how the functions are called; Windows has it */
#define APIENTRY
#endif

struct cube {
    void (APIENTRY *Viewport)(int x, int y, int width, int height);
    void (APIENTRY *ClearColor)(float r, float g, float b, float a);
    void (APIENTRY *Clear)(unsigned what);
    void (APIENTRY *Enable)(unsigned what);
    unsigned (APIENTRY *CreateShader)(unsigned type);
    void (APIENTRY *ShaderSource)(unsigned shader, int count,
        const char *const *text, const int *lengths);
    void (APIENTRY *CompileShader)(unsigned shader);
    void (APIENTRY *DeleteShader)(unsigned shader);
    unsigned (APIENTRY *CreateProgram)(void);
    void (APIENTRY *DeleteProgram)(unsigned program);
    void (APIENTRY *AttachShader)(unsigned program, unsigned shader);
    void (APIENTRY *LinkProgram)(unsigned program);
    void (APIENTRY *GetProgramiv)(unsigned program, unsigned name, int *value);
    void (APIENTRY *UseProgram)(unsigned program);
    int (APIENTRY *GetUniformLocation)(unsigned program, const char *name);
    void (APIENTRY *Uniform2f)(int place, float x, float y);
    void (APIENTRY *GenVertexArrays)(int count, unsigned *arrays);
    void (APIENTRY *DeleteVertexArrays)(int count, const unsigned *arrays);
    void (APIENTRY *BindVertexArray)(unsigned array);
    void (APIENTRY *DrawArrays)(unsigned mode, int first, int count);

    unsigned program, vertices;
    int view; /* place of the uniform */
};

/* The 36 corners are calculated from their number, so there is no buffer. */
static const char cube_vertex_shader[] =
    "#version 150\n"
    "uniform vec2 view;\n" /* the angle, width divided by height */
    "flat out vec3 color;\n"
    "void main() {\n"
    "    int side = gl_VertexID / 6, corner = gl_VertexID % 6;\n"
    "    vec2 flat_at = vec2(corner == 1 || corner == 2 || corner == 4,\n"
    "        corner == 2 || corner == 4 || corner == 5) * 2.0 - 1.0;\n"
    "    vec3 at = vec3(flat_at, side < 3 ? 1.0 : -1.0);\n"
    "    if (side % 3 == 1) at = at.yzx;\n"
    "    if (side % 3 == 2) at = at.zxy;\n"
    "    float c = cos(view.x), s = sin(view.x);\n"
    "    at = vec3(c * at.x + s * at.z, at.y, c * at.z - s * at.x);\n"
    "    at = vec3(at.x, 0.88 * at.y - 0.47 * at.z, 0.47 * at.y + 0.88 * at.z);\n"
    "    float away = 6.0 - at.z;\n"
    "    gl_Position = vec4(2.0 * at.x / view.y, 2.0 * at.y, 2.0 * away - 9.0, away);\n"
    "    color = vec3[6](vec3(0.90, 0.35, 0.30), vec3(0.35, 0.75, 0.40),\n"
    "        vec3(0.95, 0.75, 0.30), vec3(0.30, 0.55, 0.90),\n"
    "        vec3(0.65, 0.40, 0.80), vec3(0.85, 0.85, 0.85))[side];\n"
    "}\n";

static const char cube_fragment_shader[] =
    "#version 150\n"
    "flat in vec3 color;\n"
    "out vec4 result;\n"
    "void main() { result = vec4(color, 1.0); }\n";

static void
cube_add_shader(struct cube *c, unsigned type, const char *text)
{
    const unsigned shader = c->CreateShader(type);
    c->ShaderSource(shader, 1, &text, NULL);
    c->CompileShader(shader);
    c->AttachShader(c->program, shader);
    c->DeleteShader(shader);
}

static int
cube_create(struct cube *c)
{
    int linked = 0;
#define LOAD(name, type) \
    c->name = (type)nk_system_gl_function("gl" #name); \
    if (!c->name) return 0;
    LOAD(Viewport, void (APIENTRY*)(int, int, int, int))
    LOAD(ClearColor, void (APIENTRY*)(float, float, float, float))
    LOAD(Clear, void (APIENTRY*)(unsigned))
    LOAD(Enable, void (APIENTRY*)(unsigned))
    LOAD(CreateShader, unsigned (APIENTRY*)(unsigned))
    LOAD(ShaderSource, void (APIENTRY*)(unsigned, int, const char *const*, const int*))
    LOAD(CompileShader, void (APIENTRY*)(unsigned))
    LOAD(DeleteShader, void (APIENTRY*)(unsigned))
    LOAD(CreateProgram, unsigned (APIENTRY*)(void))
    LOAD(DeleteProgram, void (APIENTRY*)(unsigned))
    LOAD(AttachShader, void (APIENTRY*)(unsigned, unsigned))
    LOAD(LinkProgram, void (APIENTRY*)(unsigned))
    LOAD(GetProgramiv, void (APIENTRY*)(unsigned, unsigned, int*))
    LOAD(UseProgram, void (APIENTRY*)(unsigned))
    LOAD(GetUniformLocation, int (APIENTRY*)(unsigned, const char*))
    LOAD(Uniform2f, void (APIENTRY*)(int, float, float))
    LOAD(GenVertexArrays, void (APIENTRY*)(int, unsigned*))
    LOAD(DeleteVertexArrays, void (APIENTRY*)(int, const unsigned*))
    LOAD(BindVertexArray, void (APIENTRY*)(unsigned))
    LOAD(DrawArrays, void (APIENTRY*)(unsigned, int, int))
#undef LOAD
    c->program = c->CreateProgram();
    cube_add_shader(c, 0x8B31 /* GL_VERTEX_SHADER */, cube_vertex_shader);
    cube_add_shader(c, 0x8B30 /* GL_FRAGMENT_SHADER */, cube_fragment_shader);
    c->LinkProgram(c->program);
    c->GetProgramiv(c->program, 0x8B82 /* GL_LINK_STATUS */, &linked);
    c->view = c->GetUniformLocation(c->program, "view");
    c->GenVertexArrays(1, &c->vertices);
    c->Enable(0x0B71 /* GL_DEPTH_TEST */);
    return linked;
}

static void
cube_draw(const struct cube *c, int width, int height, float angle,
    struct nk_colorf back)
{
    c->Viewport(0, 0, width, height);
    c->ClearColor(back.r, back.g, back.b, 1);
    c->Clear(0x4100 /* GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT */);
    c->UseProgram(c->program);
    c->Uniform2f(c->view, angle, (float)width / (float)height);
    c->BindVertexArray(c->vertices);
    c->DrawArrays(0x0004 /* GL_TRIANGLES */, 0, 36);
}

static void
cube_destroy(struct cube *c)
{
    c->DeleteVertexArrays(1, &c->vertices);
    c->DeleteProgram(c->program);
}
