#pragma once

#include <glm/glm.hpp>
#include <vector>

struct Vertex
{
    glm::vec3 Position{0.0f};
    glm::vec3 Normal{0.0f};
    glm::vec2 TexCoords{0.0f};
};

// Mesh owns its buffers; Model owns the textures shared by its meshes.
// Construct, draw and destroy while an OpenGL context is current.
class Mesh
{
public:
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    glm::vec3 localCenter{ 0.0f };

    Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices);
    ~Mesh();
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    void drawGeometry() const;

private:
    unsigned int VAO = 0, VBO = 0, EBO = 0;

    void setupMesh();
    void release();
};
