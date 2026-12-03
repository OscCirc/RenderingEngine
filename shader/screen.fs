#version 330 core

in vec2 uv;
out vec4 FragColor;

uniform sampler2D sceneColor;
uniform bool grayscale;
uniform bool depthView;

void main()
{
    vec4 sampleValue = texture(sceneColor, uv);
    if(depthView)
    {
        FragColor = vec4(vec3(sampleValue.r), 1.0);
        return;
    }
    
    vec3 color = sampleValue.rgb;

    if(grayscale)
    {
        float gray = dot(color, vec3(0.2126, 0.7152, 0.0722));
        color = vec3(gray);
    }
    
    FragColor = vec4(color, 1.0);
}