#pragma once

#include "scene/light.h"
#include "model/material.h"
#include "model/model.h"
#include "render_resources/cubemap.h"

#include <glm/glm.hpp>
#include <vector>
#include <unordered_map>
#include <deque>
#include <functional>
#include <optional>

struct RenderInstance
{
	const Model* model;
	glm::mat4 transform{ 1.0f };
	bool outlined = false;

	// The following code allows overrides of materials
	std::unordered_map<unsigned int, Material> materialOverrides;

	const Material& materialFor(unsigned int slot) const
	{
		const auto it = materialOverrides.find(slot);
		if (it != materialOverrides.end())
			return it->second;

		return model->materials[slot];
	}

	Material& editMaterial(unsigned int slot)
	{
		auto result = materialOverrides.try_emplace(slot, model->materials[slot]);
		return result.first->second;
	}
};

class Scene
{
private:
	DirectionalLight mainLight_;

	Cubemap environment_;

	std::deque<Model> models_;

	std::vector<RenderInstance> instances_;

	glm::vec3 center_{ 0.0f, 0.0f, 0.0f };
	void updateCenter();
public:
	// Loader
	Model& LoadModel(const std::string& path);
	void LoadEnvironment(const Cubemap::Faces& faces);

	bool hasEnvironment() const;
	
	// getter
	const Cubemap& getEnvironment() const { return environment_; }

	DirectionalLight& getMainLight() { return mainLight_; }
	const DirectionalLight& getMainLight() const { return mainLight_; }

	const glm::vec3& getCenter() const { return center_; }

	std::vector<RenderInstance>& getInstances() { return instances_; }
	const std::vector<RenderInstance>& getInstances() const { return instances_; }

	const glm::mat4 getDirectionalLightVP() const;

	void update();
};