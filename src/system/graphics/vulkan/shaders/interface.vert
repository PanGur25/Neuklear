#version 450
/* The interface. "python src/build_shaders.py" makes
 * neuklear_system_vk_shaders.h out of this. */
layout(push_constant) uniform constants { vec4 place; };
layout(location = 0) in vec2 at;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec4 color;
layout(location = 0) out vec4 ink;
layout(location = 1) out vec2 where;

void main()
{
    ink = vec4(color.rgb * color.a, color.a);
    where = uv;
    gl_Position = vec4(at * place.xy + place.zw, 0.0, 1.0);
}
