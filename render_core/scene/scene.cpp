#include "scene/scene.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

Model& Scene::LoadModel(const std::string& path)
{
	return models_.emplace_back(path);
}

void Scene::LoadEnvironment(const Cubemap::Faces& faces)
{
	environment_ = Cubemap(faces);
}

bool Scene::hasEnvironment() const
{
	return environment_.isValid();
}

void Scene::updateCenter()
{
	glm::vec3 low(std::numeric_limits<float>::max());
	glm::vec3 high(std::numeric_limits<float>::lowest());
	bool hasMesh = false;

	for (const RenderInstance& instance : instances_)
	{
		for (const ModelPart& part : instance.model->parts)
		{
			const Mesh& mesh = part.mesh;
			const glm::vec3 center(
				instance.transform * glm::vec4(mesh.localCenter, 1.0f));

			low = glm::min(low, center);
			high = glm::max(high, center);
			hasMesh = true;
		}
	}

	if (!hasMesh)
		return ;

	center_ = (low + high) * 0.5f;
}

const glm::mat4 Scene::getDirectionalLightVP() const
{
	glm::vec3 direction = glm::normalize(mainLight_.direction);
	glm::vec3 eye = getCenter() - direction * 10.0f;
	glm::vec3 up = std::abs(direction.y) > 0.99f ?
		glm::vec3(0.0f, 0.0f, 1.0f) : glm::vec3(0.0f, 1.0f, 0.0f);

	glm::mat4 view = glm::lookAt(eye, getCenter(), up);
	glm::mat4 projection = glm::ortho(-6.0f, 6.0f, -6.0f, 6.0f, 1.0f, 20.0f);
	return projection * view;
}

void Scene::update()
{
	updateCenter();
}