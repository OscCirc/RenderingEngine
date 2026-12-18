#ifndef MATERIAL_GLSL
#define MATERIAL_GLSL

const int ALPHA_OPAQUE = 0;
const int ALPHA_MASK = 1;
const int ALPHA_BLEND = 2;

const int SHADING_PHONG = 0;
const int SHADING_PBR = 1;

struct Material {
    int shadingModel;

    // textures
    sampler2D texture_diffuse1;
    sampler2D texture_specular1;

    bool hasDiffuseMap;
    bool hasSpecularMap;

    // common properties
    vec3 baseColor;
    
    int alphaMode;
    float alphaCutoff;
    float opacity;

    // Phong
    vec3 specularColor;
    float shininess;
    float reflectivity;

    // pbr
    float metallic;
    float roughness;
};

vec4 sampleBaseColor(in Material material, vec2 texCoords)
{
    return material.hasDiffuseMap ? 
        texture(material.texture_diffuse1, texCoords) : vec4(material.baseColor, 1.0);
}

bool shouldDiscardAlpha(in Material material, float alpha)
{
    return material.alphaMode == ALPHA_MASK && alpha < material.alphaCutoff;
}

#endif