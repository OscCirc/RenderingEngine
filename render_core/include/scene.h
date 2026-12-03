#pragma once
#include "model.h"
#include "cubemap.h"

#include <glm/glm.hpp>
#include <vector>
#include <deque>
#include <functional>
#include <optional>

struct RenderInstance
{
	std::reference_wrapper<const Model> model;
	glm::mat4 transform{ 1.0f };
	bool outlined = false;
};

class Scene
{
private:
	std::deque<Model> models_;
	std::optional<Cubemap> environment_;
public:
	std::vector<RenderInstance> instances;
	glm::vec3 lightPosition{ 1.2f, 2.0f, 3.0f };

	Model& LoadModel(const std::string& path)
	{
		return models_.emplace_back(path);
	}

	void LoadEnvironment(const Cubemap::Faces& faces)
	{
		environment_.emplace(faces);
	}

	bool hasEnvironment() const
	{
		return environment_.has_value();
	}

	const Cubemap& getEnvironment() const
	{
		return environment_.value();
	}
};