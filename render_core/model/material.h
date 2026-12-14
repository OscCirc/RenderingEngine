#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>

enum class MaterialTextureUsage
{
    Diffuse,
    Specular
};

enum class AlphaMode 
{
    Opaque      = 0,
    AlphaMask   = 1,
    AlphaBlend  = 2
};

enum class ShadingModel
{
    Phong   = 0,
    PBR     = 1
};

class MaterialTexture
{
public:
    MaterialTextureUsage usage;
    unsigned int id = 0;
};

class Material
{
public:
    std::vector<MaterialTexture> textures;

    ShadingModel shadingModel = ShadingModel::Phong;

    // Common surface properties
    glm::vec3 baseColor{ 1.0f };

    AlphaMode alphaMode = AlphaMode::Opaque;
    float alphaCutoff = 0.5f;
    float opacity = 1.0f;
    bool doubleSided = false;

    // Phong 
    glm::vec3 specularColor{ 0.0f };
    float shininess = 32.0f;
    float reflectivity = 0.0f;

    // Metallic-Roughness PBR
    float metallic = 0.0f;
    float roughness = 0.5f;
};