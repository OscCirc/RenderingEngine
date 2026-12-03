#version 330 core

out vec2 uv;

const vec2 corners[4] = vec2[4](
    vec2(-1.0, -1.0), vec2(1.0, -1.0),
    vec2(-1.0, 1.0), vec2(1.0, 1.0)
);

void main()
{
    vec2 p = corners[gl_VertexID];
    gl_Position = vec4(p, 0.0, 1.0);
    uv = p * 0.5 + 0.5;
}