#version 330 core

in vec2 uv;
out vec4 FragColor;

uniform sampler2D sceneColor;
uniform bool grayscale;
uniform bool depthView;

uniform float exposure;

vec3 linearToSRGB(vec3 x)
{
    vec3 low  = 12.92 * x;
    vec3 high = 1.055 * pow(x, vec3(1.0 / 2.4)) - 0.055;
    return mix(high, low, lessThanEqual(x, vec3(0.0031308)));
}

void main()
{
    vec4 sampleValue = texture(sceneColor, uv);
    if(depthView)
    {
        FragColor = vec4(vec3(sampleValue.r), 1.0);
        return;
    }
    
    vec3 hdr = max(sampleValue.rgb, vec3(0.0));

    if(grayscale)
    {
        float gray = dot(hdr, vec3(0.2126, 0.7152, 0.0722));
        hdr = vec3(gray);
    }
    
    vec3 mapped = vec3(1.0) - exp(-hdr * exposure);
    FragColor = vec4(linearToSRGB(mapped), 1.0);
}