#pragma once

#include <glm/glm.hpp>

class DirectionalLight
{
public:
	glm::vec3 direction{ -0.6f, -1.0f, -0.4f };
	glm::vec3 color{ 1.0f };
	float intensity = 3.0f;

	glm::vec3 getRadiance() const
	{
		return intensity * color;
	}

	glm::vec3 getDirection() const
	{
		return glm::normalize(direction);
	}
};