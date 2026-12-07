#pragma once

#include "render_resources/shader.h"

#include <string>
#include <vector>

struct Vertex
{
    glm::vec3 Position{0.0f};
    glm::vec3 Normal{0.0f};
    glm::vec2 TexCoords{0.0f};
};

struct Texture
{
    unsigned int id = 0;
    std::string type; // texture_diffuse / texture_specular
    std::string path;
};

enum class AlphaMode{
    Opaque,
    AlphaMask,
    AlphaBlend
};

// Mesh owns its buffers; Model owns the textures shared by its meshes.
// Construct, draw and destroy while an OpenGL context is current.
class Mesh
{
public:
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    std::vector<Texture> textures;

    glm::vec3 diffuseColor{1.0f};
    glm::vec3 specularColor{0.0f};
    float shininess = 32.0f;

    AlphaMode alphaMode = AlphaMode::Opaque;
    float alphaCutoff = 0.5f;
    float opacity = 1.0f;
    bool doubleSided = false;

    float reflectivity = 0.0f;

    glm::vec3 localCenter{ 0.0f };

    Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices,
         std::vector<Texture> textures);
    ~Mesh();
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    // Call shader.use() and set model/view/projection before Draw.
    void Draw(Shader& shader) const;
    void DrawGeometry() const;

private:
    unsigned int VAO = 0, VBO = 0, EBO = 0;

    size_t bindMaterial(Shader& shader) const;

    void setupMesh();
    void release();
};
