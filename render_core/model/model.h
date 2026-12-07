#pragma once

#include "model/mesh.h"
#include <assimp/scene.h>
#include <filesystem>

// Static models: node transforms are baked into vertices during import.
// As with Mesh, the OpenGL context must outlive this object.
class Model
{
public:
    std::vector<Mesh> meshes;
    std::vector<Texture> textures_loaded;   // 避免重复加载并方便统一管理

    explicit Model(const std::string& path);
    ~Model();
    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;

    void Draw(Shader& shader) const;
    void DrawGeometry() const;

private:
    std::filesystem::path directory;
    void loadModel(const std::string& path);
    void processNode(const aiNode* node, const aiScene* scene, const aiMatrix4x4& parentTransform);
    Mesh processMesh(const aiMesh* mesh, const aiScene* scene, const aiMatrix4x4& transform);
    std::vector<Texture> loadMaterialTextures(const aiMaterial* material, aiTextureType type,
                                             const std::string& typeName, const aiScene* scene);
    unsigned int loadTexture(const std::string& path, const aiScene* scene, const GLint format);
    void releaseTextures();
};
