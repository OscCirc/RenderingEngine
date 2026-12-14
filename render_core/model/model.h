#pragma once
#include <glad/glad.h>
#include "model/material.h"
#include "model/mesh.h"
#include <assimp/scene.h>
#include <filesystem>

struct ModelPart
{
    Mesh mesh;
    unsigned int materialSlot;
};

struct CachedTexture
{
    std::string path;
    GLint internalFormat;
    unsigned int id;
};

// Static models: node transforms are baked into vertices during import.
// As with Mesh, the OpenGL context must outlive this object.
class Model
{
public:
    std::vector<ModelPart> parts;
    std::vector<Material> materials;

    explicit Model(const std::string& path);
    ~Model();
    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;

private:
    std::filesystem::path directory;
    std::vector<CachedTexture> textures_loaded;

    void loadModel(const std::string& path);
    void processNode(const aiNode* node, const aiScene* modelScene, const aiMatrix4x4& parentTransform);
    Mesh processMesh(const aiMesh* mesh, const aiMatrix4x4& transform);
    Material processMaterial(const aiMaterial* source, const aiScene* modelScene);
    std::vector<MaterialTexture> loadMaterialTextures(const aiMaterial* source, MaterialTextureUsage usage, const aiScene* modelScene);
    unsigned int loadTexture(const std::string& path, const aiScene* modelScene, const GLint format);
    void releaseTextures();

};
