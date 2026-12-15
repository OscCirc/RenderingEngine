#pragma once
#include <vector>
#include <filesystem>
#include <glm/glm.hpp>

#include "render_resources/shader.h"
#include "render_resources/render_target.h"
#include "render_resources/shadow_map.h"

class Material;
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

	Shader shadowShader;
	ShadowMap shadowMap;
	GLuint shadowUnit;

	float exposure = 1.0f;

	struct DrawItem
	{
		const Mesh* mesh;
		const Material* material;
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

		glm::mat4 directionalLightVP;
	};

	DrawLists buildDrawLists(const Scene& scene, const RenderView& renderView);
	
	void drawWithMaterial(Shader& shader, const DrawItem& item);
	
	void drawShadowDepth(const Scene& scene, const std::vector<DrawItem>& items, const RenderView& renderView);

	void drawOpaque(const Scene& scene, const std::vector<DrawItem>& items, const RenderView& renderView);

	void drawOutlines(const Scene& scene, const std::vector<DrawItem>& items, const RenderView& renderView);

	void drawTransparent(const Scene& scene, const std::vector<DrawItem>& items, const RenderView& renderView);

	void drawToWindow(int width, int height, GLuint texture, bool depthView = false, bool grayscale = false);

	void drawSkybox(const Scene& scene, const RenderView& renderView);

	// utils
	void applyFaceCulling(const Material& material) const;

	size_t bindMaterial(Shader& shader, const Material& material) const;

	void bindLighting(const Scene& scene, const RenderView& renderView);
};