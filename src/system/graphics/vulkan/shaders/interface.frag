#version 450
/* STRAIGHT is defined for a texture of the program: its colours are not yet
 * multiplied by their opacity. */
layout(binding = 0) uniform sampler2D picture;
layout(location = 0) in vec4 ink;
layout(location = 1) in vec2 where;
layout(location = 0) out vec4 result;

void main()
{
    vec4 c = texture(picture, where);
#ifdef STRAIGHT
    c.rgb *= c.a;
#endif
    result = c * ink;
}
