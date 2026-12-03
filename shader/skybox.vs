#version 330 core

uniform mat4 projection;
uniform mat4 viewRotation;
out vec3 sampleDirection;

const vec3 corners[8] = vec3[8](
    vec3(-1, -1, -1), vec3( 1, -1, -1),
    vec3( 1,  1, -1), vec3(-1,  1, -1),
    vec3(-1, -1,  1), vec3( 1, -1,  1),
    vec3( 1,  1,  1), vec3(-1,  1,  1)
);

const int indices[36] = int[36](
    0, 3, 2,  0, 2, 1,  // -Z
    4, 5, 6,  4, 6, 7,  // +Z
    0, 4, 7,  0, 7, 3,  // -X
    1, 2, 6,  1, 6, 5,  // +X
    0, 1, 5,  0, 5, 4,  // -Y
    3, 7, 6,  3, 6, 2   // +Y
);

void main()
{
    vec3 p = corners[indices[gl_VertexID]];
    sampleDirection = p;

    vec4 clip = projection * viewRotation * vec4(p, 1.0);
    gl_Position = clip.xyww;
}