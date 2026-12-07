#pragma once
#include "model/model.h"
#include "render_resources/cubemap.h"

#include <glm/glm.hpp>
#include <vector>
#include <deque>
#include <functional>
#include <optional>

struct RenderInstance
{
	const Model* model;
	glm::mat4 transform{ 1.0f };
	bool outlined = false;
};

class Scene
{
private:
	std::deque<Model> models_;
	std::optional<Cubemap> environment_;

	glm::vec3 lightPosition_{ 1.2f, 2.0f, 3.0f };
	glm::vec3 lightDirection_{ -0.6f, -1.0f, -0.4f };
	glm::vec3 center_{ 0.0f, 0.0f, 0.0f };

	std::vector<RenderInstance> instances_;

	void updateCenter();
public:
	// Loader
	Model& LoadModel(const std::string& path);
	void LoadEnvironment(const Cubemap::Faces& faces);

	bool hasEnvironment() const;
	

	// getter
	const Cubemap& getEnvironment() const { return environment_.value(); }
	const glm::vec3& getLightPosition() const { return lightPosition_; }
	const glm::vec3& getLightDirection() const { return lightDirection_; }
	const glm::vec3& getCenter() const { return center_; }
	std::vector<RenderInstance>& getInstances() { return instances_; }
	const std::vector<RenderInstance>& getInstances() const { return instances_; }
	const glm::mat4 getDirectionalLightVP() const;

	void update();
};