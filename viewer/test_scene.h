#pragma once
#include <memory>

#include "scene/scene.h"
#include "model/model.h"
#include <glm/glm.hpp>

void Add_basic(Scene& scene, const std::string& modelPath)
{
    Model& model = scene.LoadModel(modelPath);
    Model& mirrorModel = scene.LoadModel(modelPath);
    for (Mesh& mesh : mirrorModel.meshes)
        mesh.reflectivity = 1.0f;

    const glm::mat4 left = glm::translate(
        glm::mat4(1.0f), glm::vec3(-1.1f, 0.0f, -1.5f));
    const glm::mat4 right = glm::translate(
        glm::mat4(1.0f), glm::vec3(1.1f, 0.0f, -1.5f));
    scene.getInstances().push_back({&model, left, true});
    scene.getInstances().push_back({&mirrorModel, right, false});
}

void Add_grass(Scene& scene)
{
    const std::filesystem::path root(OPENGL_PRACTICE_SOURCE_DIR);
    Model& grass = scene.LoadModel((root / "resources/models/grass/grass.obj").string());
    for (Mesh& mesh : grass.meshes)
    {
        mesh.alphaMode = AlphaMode::AlphaMask;
        mesh.doubleSided = true;
    }

    const glm::mat4 grassTransform = glm::translate(glm::mat4(1.0f), glm::vec3(0.85f, -0.10f, -0.70f));
    scene.getInstances().push_back({ &grass, grassTransform, false });
}

void Add_glass(Scene& scene)
{
    const std::filesystem::path root(OPENGL_PRACTICE_SOURCE_DIR);
    const auto panePath = (root / "resources/models/glass/pane.obj").string();
    Model& redPane = scene.LoadModel(panePath);
    Model& bluePane = scene.LoadModel(panePath);

    auto setGlass = [](Model& pane, const glm::vec3& color) {
        for (Mesh& mesh : pane.meshes)
        {
            mesh.alphaMode = AlphaMode::AlphaBlend;
            mesh.opacity = 0.5f;
            mesh.diffuseColor = color;
            mesh.specularColor = glm::vec3(0.0f);
            mesh.doubleSided = true;
        }
        };

    setGlass(redPane, glm::vec3(1.0f, 0.0f, 0.0f));
    setGlass(bluePane, glm::vec3(0.0f, 0.0f, 1.0f));

    const glm::mat4 redTransform = glm::translate(
        glm::mat4(1.0f), glm::vec3(-0.18f, 0.1f, -0.25f));
    const glm::mat4 blueTransform = glm::translate(
        glm::mat4(1.0f), glm::vec3(0.18f, 0.1f, -0.65f));

    scene.getInstances().push_back({ &redPane,  redTransform,  false });
    scene.getInstances().push_back({ &bluePane, blueTransform, false });
}

void Add_Sky(Scene& scene)
{
    const std::filesystem::path root(OPENGL_PRACTICE_SOURCE_DIR);
    const auto sky = root / "resources/skyboxes/day";
    scene.LoadEnvironment(Cubemap::Faces{
        sky / "right.jpg", sky / "left.jpg",
        sky / "top.jpg",   sky / "bottom.jpg",
        sky / "front.jpg", sky / "back.jpg"
        });
}

void Add_Ground(Scene& scene)
{
    const std::filesystem::path root(OPENGL_PRACTICE_SOURCE_DIR);
    Model& ground = scene.LoadModel((root / "resources/models/glass/pane.obj").string());
    for (Mesh& mesh : ground.meshes)
    {
        mesh.diffuseColor = glm::vec3(0.55f);
        mesh.specularColor = glm::vec3(0.0f);
    }

    glm::mat4 floorTransform = glm::translate(
        glm::mat4(1.0f), glm::vec3(0.0f, -0.51f, -1.5f));
    floorTransform = glm::rotate(floorTransform, glm::radians(-90.0f),
        glm::vec3(1.0f, 0.0f, 0.0f));
    floorTransform = glm::scale(floorTransform, glm::vec3(8.0f, 8.0f, 1.0f));
    scene.getInstances().push_back({ &ground, floorTransform, false });
}