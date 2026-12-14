#pragma once
#include <memory>

#include "scene/scene.h"
#include "model/model.h"
#include <glm/glm.hpp>

void Add_basic(Scene& scene, const std::string& modelPath)
{
    Model& model = scene.LoadModel(modelPath);

    const glm::mat4 left = glm::translate(
        glm::mat4(1.0f), glm::vec3(-1.1f, 0.0f, -1.5f));
    const glm::mat4 right = glm::translate(
        glm::mat4(1.0f), glm::vec3(1.1f, 0.0f, -1.5f));

    scene.getInstances().push_back({&model, left, true});
    
    RenderInstance mirrorInstance{ &model, right, false };
    for (const ModelPart& part : model.parts)
    {
        Material& mirrorMat = mirrorInstance.editMaterial(part.materialSlot);
        mirrorMat.reflectivity = 1.0f;
    }
    
    scene.getInstances().push_back(std::move(mirrorInstance));
}

void Add_grass(Scene& scene)
{
    const std::filesystem::path root(OPENGL_PRACTICE_SOURCE_DIR);
    Model& grass = scene.LoadModel((root / "resources/models/grass/grass.obj").string());
    for (Material& material: grass.materials)
    {
        material.alphaMode = AlphaMode::AlphaMask;
        material.doubleSided = true;
    }

    const glm::mat4 grassTransform = glm::translate(glm::mat4(1.0f), glm::vec3(0.85f, -0.10f, -0.70f));
    scene.getInstances().push_back({ &grass, grassTransform, false });
}

void Add_glass(Scene& scene, const Model& pane)
{
    const unsigned int slot = pane.parts.front().materialSlot;

    auto addGlass = [&](const glm::mat4& transform, const glm::vec3& color)
        {
            RenderInstance glass{ &pane, transform, false };

            Material& material = glass.editMaterial(slot);
            material.alphaMode = AlphaMode::AlphaBlend;
            material.opacity = 0.5f;
            material.diffuseColor = color;
            material.specularColor = glm::vec3(0.0f);
            material.doubleSided = true;

            scene.getInstances().push_back(std::move(glass));
        };

    const glm::mat4 redTransform = glm::translate(
        glm::mat4(1.0f), glm::vec3(-0.18f, 0.1f, -0.25f));
    const glm::mat4 blueTransform = glm::translate(
        glm::mat4(1.0f), glm::vec3(0.18f, 0.1f, -0.65f));

    addGlass(redTransform, glm::vec3(1.0f, 0.0f, 0.0f));
    addGlass(blueTransform, glm::vec3(0.0f, 0.0f, 1.0f));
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

void Add_Ground(Scene& scene, const Model& pane)
{
    const std::filesystem::path root(OPENGL_PRACTICE_SOURCE_DIR);

    glm::mat4 floorTransform = glm::translate(
        glm::mat4(1.0f), glm::vec3(0.0f, -0.51f, -1.5f));
    floorTransform = glm::rotate(floorTransform, glm::radians(-90.0f),
        glm::vec3(1.0f, 0.0f, 0.0f));
    floorTransform = glm::scale(floorTransform, glm::vec3(8.0f, 8.0f, 1.0f));

    RenderInstance ground{ &pane, floorTransform, false };

    Material& material = ground.editMaterial(pane.parts.front().materialSlot);
    material.diffuseColor = glm::vec3(0.55f);
    material.specularColor = glm::vec3(0.0f);

    scene.getInstances().push_back(std::move(ground));
}