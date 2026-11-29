#pragma once
#include <model.h>
#include <glm/glm.hpp>
#include <vector>
#include <functional>

struct RenderInstance
{
	std::reference_wrapper<const Model> model;
	glm::mat4 transform{ 1.0f };
	bool outlined = false;
};

struct Scene
{
	std::vector<RenderInstance> instances;
	glm::vec3 lightPosition{ 1.2f, 2.0f, 3.0f };
};