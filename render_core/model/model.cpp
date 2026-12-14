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
    for (const CachedTexture& texture : textures_loaded)
        glDeleteTextures(1, &texture.id);
    textures_loaded.clear();
}

void Model::loadModel(const std::string& path)
{
    Assimp::Importer importer;
    const aiScene* modelScene = importer.ReadFile(path,
        aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_GenSmoothNormals);
    if (!modelScene || (modelScene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !modelScene->mRootNode)
        throw std::runtime_error("ASSIMP: " + path + ": " + importer.GetErrorString());

    directory = std::filesystem::path(path).parent_path();

    materials.reserve(modelScene->mNumMaterials);
    for (unsigned int i = 0; i < modelScene->mNumMaterials; ++i)
        materials.push_back(processMaterial(modelScene->mMaterials[i], modelScene));

    processNode(modelScene->mRootNode, modelScene, aiMatrix4x4());
    if (parts.empty()) throw std::runtime_error("Model contains no triangle meshes: " + path);

    std::cout << "Loaded model: " << path << " (" << parts.size() << " parts, "
        << materials.size() << " materials, "
        << textures_loaded.size() << " textures)\n";
}

void Model::processNode(const aiNode* node, const aiScene* modelScene, const aiMatrix4x4& parentTransform)
{
    const aiMatrix4x4 transform = parentTransform * node->mTransformation;
    for (unsigned int i = 0; i < node->mNumMeshes; ++i)
    {
        const aiMesh* mesh = modelScene->mMeshes[node->mMeshes[i]];
        if (!(mesh->mPrimitiveTypes & aiPrimitiveType_TRIANGLE))
            continue;

        unsigned int slot = mesh->mMaterialIndex;
        if (slot >= modelScene->mNumMaterials)
        {
            // 
            slot = modelScene->mNumMaterials;
            if (materials.size() == slot)
                materials.emplace_back();
        }
        parts.push_back({ processMesh(mesh, transform), slot });
    }
    for (unsigned int i = 0; i < node->mNumChildren; ++i)
        processNode(node->mChildren[i], modelScene, transform);
}

Mesh Model::processMesh(const aiMesh* mesh, const aiMatrix4x4& transform)
{
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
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
            aiVector3D normal = (normalTransform * mesh->mNormals[i]).Normalize();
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

    return Mesh(std::move(vertices), std::move(indices));
}

Material Model::processMaterial(const aiMaterial* source, const aiScene* modelScene)
{
    Material result;

    result.textures = loadMaterialTextures(source, MaterialTextureUsage::Diffuse, modelScene);
    auto specularMaps = loadMaterialTextures(source, MaterialTextureUsage::Specular, modelScene);
    result.textures.insert(result.textures.end(), specularMaps.begin(), specularMaps.end());

    aiColor3D color;
    if (source->Get(AI_MATKEY_COLOR_DIFFUSE, color) == AI_SUCCESS)
        result.diffuseColor = { color.r, color.g, color.b };

    if (source->Get(AI_MATKEY_COLOR_SPECULAR, color) == AI_SUCCESS)
        result.specularColor = { color.r, color.g, color.b };

    float shininess;
    if (source->Get(AI_MATKEY_SHININESS, shininess) == AI_SUCCESS)
        result.shininess = std::max(shininess, 1.0f);

    return result;
}

std::vector<MaterialTexture> Model::loadMaterialTextures(const aiMaterial* source, MaterialTextureUsage usage, const aiScene* modelScene)
{
    aiTextureType assimpType;
    GLint internalFormat;

    switch (usage)
    {
    case MaterialTextureUsage::Diffuse:
        assimpType = aiTextureType_DIFFUSE;
        internalFormat = GL_SRGB8_ALPHA8;
        break;
    case MaterialTextureUsage::Specular:
        assimpType = aiTextureType_SPECULAR;
        internalFormat = GL_RGBA;
        break;
    default:
        throw std::logic_error("Unsupported material texture usage");
    }

    std::vector<MaterialTexture> materialTextures;
    for (unsigned int i = 0; i < source->GetTextureCount(assimpType); ++i)
    {
        aiString texturePath;
        if (source->GetTexture(assimpType, i, &texturePath) != AI_SUCCESS) continue;

        std::string path = texturePath.C_Str();
        std::replace(path.begin(), path.end(), '\\', '/');

        const auto cached = std::find_if(textures_loaded.begin(), textures_loaded.end(),
            [&](const CachedTexture& cachedTexture) { return cachedTexture.path == path && cachedTexture.internalFormat == internalFormat; });
        if (cached != textures_loaded.end())
        {
            materialTextures.push_back({usage, cached->id});
            continue;
        }

        const unsigned int id = loadTexture(path, modelScene, internalFormat);
        if (id)
        {
            textures_loaded.push_back({path, internalFormat, id});
            materialTextures.push_back({usage, id});
        }
    }
    return materialTextures;
}

/*
* Due to different model types, we have to handle texture loading differently.
* For obj model, the input parameter "path" is absolute or relative path of the texture.
* For glb model, "path" is usually the index of the embedded texture.
*/
unsigned int Model::loadTexture(const std::string& path, const aiScene* scene, const GLint format)
{
    int width = 0, height = 0, channels = 0;
    unsigned char* pixels = nullptr;

    // we first assume the path is the index of the embedded texture.
    const aiTexture* embedded = scene->GetEmbeddedTexture(path.c_str());

    // UVs are already flipped by Assimp; do not flip image rows a second time.
    stbi_set_flip_vertically_on_load(false);

    if (embedded && embedded->mHeight == 0) // if the texture is embedded and compressed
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

    // if the texture is embedded and uncompressed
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
