#include "model/mesh.h"

#include <cstddef>
#include <utility>

Mesh::Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices,
           std::vector<Texture> textures)
    : vertices(std::move(vertices)), indices(std::move(indices)), textures(std::move(textures))
{
    setupMesh();
}

Mesh::~Mesh() { release(); }

Mesh::Mesh(Mesh&& other) noexcept { *this = std::move(other); }

Mesh& Mesh::operator=(Mesh&& other) noexcept
{
    if (this != &other)
    {
        release();

        vertices = std::move(other.vertices);
        indices = std::move(other.indices);
        textures = std::move(other.textures);

        diffuseColor = other.diffuseColor;
        specularColor = other.specularColor;
        shininess = other.shininess;
        
        alphaMode = other.alphaMode;
        alphaCutoff = other.alphaCutoff;
        opacity = other.opacity;
        doubleSided = other.doubleSided;

        reflectivity = other.reflectivity;

        localCenter = other.localCenter;
        
        VAO = std::exchange(other.VAO, 0);
        VBO = std::exchange(other.VBO, 0);
        EBO = std::exchange(other.EBO, 0);
    }
    return *this;
}

void Mesh::release()
{
    if (VAO) glDeleteVertexArrays(1, &VAO);
    if (VBO) glDeleteBuffers(1, &VBO);
    if (EBO) glDeleteBuffers(1, &EBO);
    VAO = VBO = EBO = 0;
}

size_t Mesh::bindMaterial(Shader& shader) const
{
    GLint maxUnits = 0;
    glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &maxUnits);

    // bind textures
    unsigned int diffuseNr = 1, specularNr = 1;
    size_t usedCount = 0;
    for (const Texture& texture : textures)
    {
        if (usedCount >= static_cast<size_t>(maxUnits - 2))  break;

        unsigned int number = texture.type == "texture_diffuse" ? diffuseNr++ : specularNr++;
        const std::string name = "material." + texture.type + std::to_string(number);
        shader.setInt(name, usedCount);

        glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(usedCount));
        glBindTexture(GL_TEXTURE_2D, texture.id);
        
        usedCount++;
    }

    // bind properties
    shader.setBool("material.hasDiffuseMap", diffuseNr > 1);
    shader.setBool("material.hasSpecularMap", specularNr > 1);
    shader.setVec3("material.diffuseColor", diffuseColor);
    shader.setVec3("material.specularColor", specularColor);
    shader.setFloat("material.shininess", shininess);

    shader.setInt("material.alphaMode", static_cast<int>(alphaMode));
    shader.setFloat("material.alphaCutoff", alphaCutoff);
    shader.setFloat("material.opacity", opacity);

    shader.setFloat("material.reflectivity", reflectivity);

    return usedCount;
}

void Mesh::DrawGeometry() const
{
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

void Mesh::setupMesh()
{
    const auto& points = vertices;
    if (!points.empty())
    {
        glm::vec3 low = points.front().Position;
        glm::vec3 high = low;

        for (const auto& v : points)
        {
            low = glm::min(low, v.Position);
            high = glm::max(high, v.Position);
        }

        localCenter = (low + high) * 0.5f;
    }

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, Position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, Normal)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, TexCoords)));
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Mesh::Draw(Shader& shader) const
{
    size_t count = bindMaterial(shader);

    DrawGeometry();

    for (size_t i = 0; i < count; ++i)
    {
        glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(i));
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    glActiveTexture(GL_TEXTURE0);
}
