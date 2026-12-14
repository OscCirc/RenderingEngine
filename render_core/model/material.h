#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>

enum class MaterialTextureUsage
{
    Diffuse,
    Specular
};

enum class AlphaMode {
    Opaque = 0,
    AlphaMask = 1,
    AlphaBlend = 2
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

    glm::vec3 diffuseColor{ 1.0f };
    glm::vec3 specularColor{ 0.0f };
    float shininess = 32.0f;

    AlphaMode alphaMode = AlphaMode::Opaque;
    float alphaCutoff = 0.5f;
    float opacity = 1.0f;
    bool doubleSided = false;

    float reflectivity = 0.0f;
};