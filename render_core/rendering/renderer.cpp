#include "rendering/renderer.h"

#include "model/material.h"
#include "model/mesh.h"
#include "scene/camera.h"
#include "scene/scene.h"

#include <algorithm>

Renderer::Renderer(const std::filesystem::path& shaderDirectory)
	:litShader((shaderDirectory / "shader.vs").string(), (shaderDirectory / "model.fs").string()),
     outlineShader((shaderDirectory / "shader.vs").string(), (shaderDirectory / "outline.fs").string()),
	screenShader((shaderDirectory / "screen.vs").string(), (shaderDirectory / "screen.fs").string()),
	skyboxShader((shaderDirectory / "skybox.vs").string(),	(shaderDirectory / "skybox.fs").string()),
	shadowShader((shaderDirectory / "shadow.vs").string(), (shaderDirectory / "shadow.fs").string())
{
	glGenVertexArrays(1, &screenVAO);

	GLint maxUnits = 0;
	glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &maxUnits);
	skyboxUnit = maxUnits - 1;
	shadowUnit = maxUnits - 2;
}

Renderer::~Renderer()
{
	glDeleteVertexArrays(1, &screenVAO);
}

void Renderer::render(const Scene & scene, const Camera& camera, int framebufferWidth, int framebufferHeight)
{
	// face culling
	glFrontFace(GL_CCW);
	glCullFace(GL_BACK);

	glDepthMask(GL_TRUE);
	glStencilMask(0xFF);
	glClearColor(0.1f, 0.12f, 0.15f, 1.0f);
	glClearStencil(0);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

	const float aspect = static_cast<float>(framebufferWidth) / framebufferHeight;
	const RenderView renderView{
		camera.GetProjectionMatrix(aspect),
		camera.GetViewMatrix(),
		camera.Position,
		scene.getDirectionalLightVP()
	};

	const DrawLists drawLists = buildDrawLists(scene, renderView);

	shadowMap.bindForDrawing();
	drawShadowDepth(scene, drawLists.opaque, renderView);

	// test depth view
	if (0)
	{
		drawToWindow(framebufferWidth, framebufferHeight, shadowMap.getDepthTexture(), true);
		return;
	}

	screenRenderTarget.bindForDrawing(framebufferWidth, framebufferHeight);

	drawOpaque(scene, drawLists.opaque, renderView);
	drawSkybox(scene, renderView);
	drawOutlines(scene, drawLists.outlines, renderView);
	drawTransparent(scene, drawLists.transparent, renderView);
	drawToWindow(framebufferWidth, framebufferHeight, screenRenderTarget.colorTexture());
}

Renderer::DrawLists Renderer::buildDrawLists(const Scene& scene, const RenderView& renderView)
{
	DrawLists lists;

	for (const RenderInstance& instance : scene.getInstances())
	{
		for (const ModelPart& part : instance.model->parts)
		{
			const Mesh& mesh = part.mesh;
			const Material& material = instance.materialFor(part.materialSlot);
			DrawItem item{ &mesh, &material, instance.transform };
			item.writeOutlineStencil = instance.outlined && material.alphaMode != AlphaMode::AlphaBlend;

			if (item.writeOutlineStencil)
				lists.outlines.push_back(item);

			if (material.alphaMode == AlphaMode::AlphaBlend)
			{
				const glm::mat4 viewModel = renderView.view * instance.transform;
				const glm::vec4 center = viewModel * glm::vec4(mesh.localCenter, 1.0f);
				item.viewDepth = -center.z;

				lists.transparent.push_back(item);
			}
			else
				lists.opaque.push_back(item);
		}
	}

	std::stable_sort(lists.transparent.begin(), lists.transparent.end(),
		[](const DrawItem& a, const DrawItem& b) {
			return a.viewDepth > b.viewDepth;
		});
	
	return lists;
}

void Renderer::drawShadowDepth(const Scene& scene, const std::vector<DrawItem>& items, const RenderView& renderView)
{
	if (items.empty())	return;

	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LESS);
	glDepthMask(GL_TRUE);
	glDisable(GL_BLEND);
	glDisable(GL_STENCIL_TEST);
	glFrontFace(GL_CCW);
	glCullFace(GL_BACK);

	shadowShader.use();
	shadowShader.setMat4("lightSpace", renderView.directionalLightVP);

	for (const DrawItem& item : items)
	{
		shadowShader.setMat4("model", item.transform);
		applyFaceCulling(*item.material);
		drawWithMaterial(shadowShader, item);
	}
}

void Renderer::drawOpaque(const Scene& scene, const std::vector<DrawItem>& items, const RenderView& renderView)
{
	if (items.empty())	return;

	glEnable(GL_DEPTH_TEST);
	glDepthMask(GL_TRUE);

	glDisable(GL_BLEND);

	glEnable(GL_STENCIL_TEST);
	glStencilMask(0xFF);
	glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

	glActiveTexture(GL_TEXTURE0 + skyboxUnit);
	scene.getEnvironment().bind();
	glActiveTexture(GL_TEXTURE0);

	glActiveTexture(GL_TEXTURE0 + shadowUnit);
	glBindTexture(GL_TEXTURE_2D, shadowMap.getDepthTexture());
	glActiveTexture(GL_TEXTURE0);

	litShader.use();
	litShader.setMat4("projection", renderView.projection);
	litShader.setMat4("view", renderView.view);
	litShader.setVec3("cameraPosition", renderView.cameraPosition);
	litShader.setVec3("lightDirection", glm::normalize(scene.getMainLight().direction));

	// skybox
	litShader.setBool("hasEnvironment", scene.hasEnvironment());
	litShader.setInt("environmentMap", skyboxUnit);

	// shadow
	litShader.setMat4("lightSpace", renderView.directionalLightVP);
	litShader.setInt("shadowDepthMap", shadowUnit);

	for (const DrawItem& item : items)
	{
		glStencilFunc(GL_ALWAYS, item.writeOutlineStencil ? 1 : 0, 0xFF);
		litShader.setMat4("model", item.transform);
		applyFaceCulling(*item.material);
		drawWithMaterial(litShader, item);
	}
}

void Renderer::drawOutlines(const Scene & scene, const std::vector<DrawItem>& items, const RenderView& renderView)
{
	if (items.empty())	return;

	glDisable(GL_DEPTH_TEST);
	
	glDisable(GL_BLEND);

	glEnable(GL_STENCIL_TEST);
	glStencilMask(0x00);
	glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
	glStencilFunc(GL_NOTEQUAL, 1, 0xFF);

	outlineShader.use();
	outlineShader.setMat4("projection", renderView.projection);
	outlineShader.setMat4("view", renderView.view);

	for (const DrawItem& item : items)
	{
		glm::mat4 transform = glm::scale(item.transform, glm::vec3(1.05f));
		outlineShader.setMat4("model", transform);
		applyFaceCulling(*item.material);
		item.mesh->DrawGeometry();
	}
}

void Renderer::drawTransparent(const Scene &scene, const std::vector<DrawItem>& items, const RenderView& renderView)
{
	if (items.empty())	return;

	glEnable(GL_DEPTH_TEST);
	glDepthMask(GL_FALSE);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	glDisable(GL_STENCIL_TEST);

	glActiveTexture(GL_TEXTURE0 + skyboxUnit);
	scene.getEnvironment().bind();
	glActiveTexture(GL_TEXTURE0);

	glActiveTexture(GL_TEXTURE0 + shadowUnit);
	glBindTexture(GL_TEXTURE_2D, shadowMap.getDepthTexture());
	glActiveTexture(GL_TEXTURE0);

	litShader.use();
	litShader.setMat4("projection", renderView.projection);
	litShader.setMat4("view", renderView.view);
	litShader.setVec3("cameraPosition", renderView.cameraPosition);
	litShader.setVec3("lightDirection", glm::normalize(scene.getMainLight().direction));

	// skybox
	litShader.setBool("hasEnvironment", scene.hasEnvironment());
	litShader.setInt("environmentMap", skyboxUnit);

	// shadow
	litShader.setMat4("lightSpace", renderView.directionalLightVP);
	litShader.setInt("shadowDepthMap", shadowUnit);

	for (const DrawItem& item : items)
	{
		litShader.setMat4("model", item.transform);
		applyFaceCulling(*item.material);
		drawWithMaterial(litShader, item);
	}

	glDepthMask(GL_TRUE);
	glDisable(GL_BLEND);
}

void Renderer::drawToWindow(int width, int height, GLuint texture, bool depthView, bool grayscale)
{
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, width, height);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

	glDisable(GL_DEPTH_TEST);
	glDisable(GL_STENCIL_TEST);
	glDisable(GL_BLEND);
	glDisable(GL_CULL_FACE);

	screenShader.use();
	screenShader.setInt("sceneColor", 0);
	screenShader.setBool("grayscale", grayscale);
	screenShader.setBool("depthView", depthView);
	screenShader.setFloat("exposure", exposure);

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, texture);
	glBindVertexArray(screenVAO);

	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

	glBindVertexArray(0);
	glBindTexture(GL_TEXTURE_2D, 0);
}

void Renderer::drawSkybox(const Scene& scene, const RenderView& renderView)
{
	if (!scene.hasEnvironment())	return;

	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LEQUAL);
	glDepthMask(GL_FALSE);

	glDisable(GL_BLEND);
	glDisable(GL_STENCIL_TEST);
	glDisable(GL_CULL_FACE);

	skyboxShader.use();
	skyboxShader.setMat4("projection", renderView.projection);
	skyboxShader.setMat4("viewRotation", glm::mat4(glm::mat3(renderView.view)));
	skyboxShader.setInt("environment", 0);

	glActiveTexture(GL_TEXTURE0);
	scene.getEnvironment().bind();
	glBindVertexArray(screenVAO);

	glDrawArrays(GL_TRIANGLES, 0, 36);

	glBindVertexArray(0);
	glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

	glDepthFunc(GL_LESS);
	glDepthMask(GL_TRUE);
}

void Renderer::applyFaceCulling(const Material& material) const
{
	if (material.doubleSided)
		glDisable(GL_CULL_FACE);
	else
		glEnable(GL_CULL_FACE);
}

size_t Renderer::bindMaterial(Shader& shader, const Material& material) const
{
	GLint maxUnits = 0;
	glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &maxUnits);

	// bind textures
	unsigned int diffuseNr = 1, specularNr = 1;
	size_t usedCount = 0;
	for (const MaterialTexture& texture : material.textures)
	{
		// two units reseved for shadow and off-screen buffer
		if (usedCount >= static_cast<size_t>(maxUnits - 2))  break;

		std::string name;
		switch (texture.usage)
		{
		case MaterialTextureUsage::Diffuse:
			name = "material.texture_diffuse" + std::to_string(diffuseNr++);
			break;
		case MaterialTextureUsage::Specular:
			name = "material.texture_specular" + std::to_string(specularNr++);
			break;
		}

		shader.setInt(name, usedCount);

		glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(usedCount));
		glBindTexture(GL_TEXTURE_2D, texture.id);

		usedCount++;
	}

	// bind properties
	shader.setInt("material.shadingModel", static_cast<int>(material.shadingModel));

	shader.setBool("material.hasDiffuseMap", diffuseNr > 1);
	shader.setBool("material.hasSpecularMap", specularNr > 1);
	shader.setVec3("material.baseColor", material.baseColor);
	shader.setVec3("material.specularColor", material.specularColor);
	shader.setFloat("material.shininess", material.shininess);

	shader.setInt("material.alphaMode", static_cast<int>(material.alphaMode));
	shader.setFloat("material.alphaCutoff", material.alphaCutoff);
	shader.setFloat("material.opacity", material.opacity);

	shader.setFloat("material.reflectivity", material.reflectivity);
	
	shader.setFloat("material.metallic", material.metallic);
	shader.setFloat("material.roughness", material.roughness);

	return usedCount;
}

void Renderer::drawWithMaterial(Shader& shader, const DrawItem& item)
{
	const size_t usedCount = bindMaterial(shader, *item.material);
	item.mesh->DrawGeometry();

	for (size_t i = 0; i < usedCount; ++i)
	{
		glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(i));
		glBindTexture(GL_TEXTURE_2D, 0);
	}

	glActiveTexture(GL_TEXTURE0);
}
