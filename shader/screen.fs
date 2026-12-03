#version 330 core

in vec2 uv;
out vec4 FragColor;

uniform sampler2D sceneColor;
uniform bool grayscale;

void main()
{
    vec3 color = texture(sceneColor, uv).rgb;

    if(grayscale)
    {
        float gray = dot(color, vec3(0.2126, 0.7152, 0.0722));
        color = vec3(gray);
    }
    
    FragColor = vec4(color, 1.0);
}