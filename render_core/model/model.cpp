#include "model.h"
#include "image/stb_image.h"

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <utility>

Model::Model(const std::string& path)
{
    try { loadModel(path); }
    catch (...) { releaseTextures(); throw; }
}

Model::~Model() { releaseTextures(); }

void Model::releaseTextures()
{
    for (const Texture& texture : textures_loaded)
        glDeleteTextures(1, &texture.id);
    textures_loaded.clear();
}

void Model::Draw(Shader& shader) const
{
    for (const Mesh& mesh : meshes) mesh.Draw(shader);
}

void Model::DrawGeometry() const
{
    for (const Mesh& mesh : meshes) mesh.DrawGeometry();
}

void Model::loadModel(const std::string& path)
{
    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(path,
        aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_GenSmoothNormals);
    if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode)
        throw std::runtime_error("ASSIMP: " + path + ": " + importer.GetErrorString());

    directory = std::filesystem::path(path).parent_path();
    processNode(scene->mRootNode, scene, aiMatrix4x4());
    if (meshes.empty()) throw std::runtime_error("Model contains no triangle meshes: " + path);
    std::cout << "Loaded model: " << path << " (" << meshes.size() << " meshes, "
              << textures_loaded.size() << " textures)\n";
}

void Model::processNode(const aiNode* node, const aiScene* scene, const aiMatrix4x4& parentTransform)
{
    const aiMatrix4x4 transform = parentTransform * node->mTransformation;
    for (unsigned int i = 0; i < node->mNumMeshes; ++i)
    {
        const aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
        if (mesh->mPrimitiveTypes & aiPrimitiveType_TRIANGLE)
            meshes.push_back(processMesh(mesh, scene, transform));
    }
    for (unsigned int i = 0; i < node->mNumChildren; ++i)
        processNode(node->mChildren[i], scene, transform);
}

Mesh Model::processMesh(const aiMesh* mesh, const aiScene* scene, const aiMatrix4x4& transform)
{
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    std::vector<Texture> textures;
    vertices.reserve(mesh->mNumVertices);
    indices.reserve(mesh->mNumFaces * 3);
    aiMatrix3x3 normalTransform(transform);
    normalTransform.Inverse().Transpose();
    for (unsigned int i = 0; i < mesh->mNumVertices; ++i)
    {
        Vertex vertex;
        const aiVector3D position = transform * mesh->mVertices[i];
        vertex.Position = {position.x, position.y, position.z};
        if (mesh->HasNormals())
        {
            aiVector3D normal = normalTransform * mesh->mNormals[i];
            if (normal.SquareLength() > 0.0f) normal.Normalize();
            vertex.Normal = {normal.x, normal.y, normal.z};
        }
        if (mesh->HasTextureCoords(0))
            vertex.TexCoords = {mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y};
        vertices.push_back(vertex);
    }
    for (unsigned int i = 0; i < mesh->mNumFaces; ++i)
    {
        const aiFace& face = mesh->mFaces[i];
        if (face.mNumIndices == 3)
            indices.insert(indices.end(), face.mIndices, face.mIndices + 3);
    }

    const aiMaterial* material = mesh->mMaterialIndex < scene->mNumMaterials
        ? scene->mMaterials[mesh->mMaterialIndex] : nullptr;
    if (material)
    {
        textures = loadMaterialTextures(material, aiTextureType_DIFFUSE, "texture_diffuse", scene);
        auto specular = loadMaterialTextures(material, aiTextureType_SPECULAR, "texture_specular", scene);
        textures.insert(textures.end(), specular.begin(), specular.end());
    }
    Mesh result(std::move(vertices), std::move(indices), std::move(textures));
    if (material)
    {
        aiColor3D color;
        if (material->Get(AI_MATKEY_COLOR_DIFFUSE, color) == AI_SUCCESS)
            result.diffuseColor = {color.r, color.g, color.b};
        if (material->Get(AI_MATKEY_COLOR_SPECULAR, color) == AI_SUCCESS)
            result.specularColor = {color.r, color.g, color.b};
        float shininess = 32.0f;
        if (material->Get(AI_MATKEY_SHININESS, shininess) == AI_SUCCESS)
            result.shininess = std::max(shininess, 1.0f);
    }
    return result;
}

std::vector<Texture> Model::loadMaterialTextures(const aiMaterial* material, aiTextureType type,
                                                const std::string& typeName, const aiScene* scene)
{
    std::vector<Texture> textures;
    for (unsigned int i = 0; i < material->GetTextureCount(type); ++i)
    {
        aiString texturePath;
        if (material->GetTexture(type, i, &texturePath) != AI_SUCCESS) continue;
        std::string path = texturePath.C_Str();
        std::replace(path.begin(), path.end(), '\\', '/');
        const auto cached = std::find_if(textures_loaded.begin(), textures_loaded.end(),
            [&path](const Texture& texture) { return texture.path == path; });
        if (cached != textures_loaded.end())
        {
            // The same image can serve different material roles.
            textures.push_back({cached->id, typeName, path});
            continue;
        }

        const GLint internalFormat = type == aiTextureType_DIFFUSE ? GL_SRGB8_ALPHA8 : GL_RGBA;

        const unsigned int id = loadTexture(path, scene, internalFormat);
        if (id)
        {
            Texture texture{id, typeName, path};
            textures_loaded.push_back(texture);
            textures.push_back(std::move(texture));
        }
    }
    return textures;
}

unsigned int Model::loadTexture(const std::string& path, const aiScene* scene, const GLint format)
{
    int width = 0, height = 0, channels = 0;
    unsigned char* pixels = nullptr;
    const aiTexture* embedded = scene->GetEmbeddedTexture(path.c_str());
    // UVs are already flipped by Assimp; do not flip image rows a second time.
    stbi_set_flip_vertically_on_load(false);
    if (embedded && embedded->mHeight == 0)
        pixels = stbi_load_from_memory(reinterpret_cast<const unsigned char*>(embedded->pcData),
            static_cast<int>(embedded->mWidth), &width, &height, &channels, STBI_rgb_alpha);
    else if (!embedded)
        pixels = stbi_load((directory / path).string().c_str(), &width, &height, &channels, STBI_rgb_alpha);

    if (!pixels && !(embedded && embedded->mHeight > 0))
    {
        std::cerr << "Texture load failed: " << (directory / path).string()
                  << "; using material color instead.\n";
        return 0;
    }
    unsigned int id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    if (embedded && embedded->mHeight > 0)
        glTexImage2D(GL_TEXTURE_2D, 0, format, embedded->mWidth, embedded->mHeight,
                     0, GL_BGRA, GL_UNSIGNED_BYTE, embedded->pcData);
    else
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);
    stbi_image_free(pixels);
    return id;
}
