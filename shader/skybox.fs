#version 330 core

in vec3 sampleDirection;
out vec4 FragColor;

uniform samplerCube environment;

void main()
{
    FragColor = vec4(texture(environment, sampleDirection).rgb, 1.0);
}