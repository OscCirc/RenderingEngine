#pragma once
#include <shader.h>
#include <filesystem>
#include <glm/glm.hpp>

class Camera;
struct Scene;

class Renderer
{
public:
	explicit Renderer(const std::filesystem::path& shaderDirectory);

	void render(const Scene& scene, const Camera& camera,
				int framebufferWidth, int framebufferHeight);

private:
	Shader litShader;
	Shader outlineShader;

	void drawOpaque(const Scene& scene, const glm::vec3& cameraPosition,
					const glm::mat4& view, const glm::mat4& projection);

	void drawOutlines(const Scene& scene,
					const glm::mat4& view, const glm::mat4& projection);
};