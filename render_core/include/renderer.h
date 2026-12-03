#pragma once
#include <vector>
#include <shader.h>
#include <filesystem>
#include <glm/glm.hpp>

#include "render_target.h"

class Mesh;
class Camera;
class Scene;

class Renderer
{
public:
	explicit Renderer(const std::filesystem::path& shaderDirectory);

	~Renderer();

	void render(const Scene& scene, const Camera& camera,
				int framebufferWidth, int framebufferHeight);

private:
	Shader litShader;
	Shader outlineShader;

	Shader screenShader;
	RenderTarget screenRenderTarget;
	GLuint screenVAO;

	Shader skyboxShader;
	GLuint skyboxUnit;

	struct DrawItem
	{
		const Mesh* mesh;
		glm::mat4 transform;
		bool writeOutlineStencil = false;
		float viewDepth = 0.0f;
	};

	struct DrawLists
	{
		std::vector<DrawItem> opaque;
		std::vector<DrawItem> outlines;
		std::vector<DrawItem> transparent;
	};

	struct RenderView
	{
		glm::mat4 projection;
		glm::mat4 view;
		glm::vec3 cameraPosition;
	};

	DrawLists buildDrawLists(const Scene& scene, const RenderView& renderView);

	void drawOpaque(const Scene& scene, const std::vector<DrawItem>& items, const RenderView& renderView);

	void drawOutlines(const Scene& scene, const std::vector<DrawItem>& items, const RenderView& renderView);

	void drawTransparent(const Scene& scene, const std::vector<DrawItem>& items, const RenderView& renderView);

	void drawToWindow(int width, int height, bool grayscale);

	void drawSkybox(const Scene& scene, const RenderView& renderView);

	// utils
	void applyFaceCulling(const Mesh& mesh);
};