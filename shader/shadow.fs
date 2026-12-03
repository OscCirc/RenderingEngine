#version 330 core

in vec2 shadowUV;

struct Material {
    sampler2D texture_diffuse1;
    sampler2D texture_specular1;

    bool hasDiffuseMap;
    bool hasSpecularMap;

    vec3 diffuseColor;
    vec3 specularColor;
    float shininess;

    int alphaMode;
    float alphaCutoff;
    float opacity;

    float reflectivity;
};

uniform Material material;

const int ALPHA_MASK = 1;

void main()
{
    vec4 baseColor = material.hasDiffuseMap ? 
        texture(material.texture_diffuse1, shadowUV) : vec4(material.diffuseColor, 1.0);

    if(material.alphaMode == ALPHA_MASK && baseColor.a < material.alphaCutoff)
        discard;
}