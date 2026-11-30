#include <renderer.h>
#include <camera.h>
#include <scene.h>

#include <algorithm>

Renderer::Renderer(const std::filesystem::path& shaderDirectory)
	:litShader((shaderDirectory / "shader.vs").string(), (shaderDirectory / "model.fs").string()),
     outlineShader((shaderDirectory / "shader.vs").string(), (shaderDirectory / "outline.fs").string())
{

}

void Renderer::render(const Scene & scene, const Camera& camera, int framebufferWidth, int framebufferHeight)
{
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, framebufferWidth, framebufferHeight);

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
		camera.Position
	};

	const DrawLists drawLists = buildDrawLists(scene, renderView);

	drawOpaque(scene, drawLists.opaque, renderView);
	drawOutlines(scene, drawLists.outlines, renderView);
	drawTransparent(scene, drawLists.transparent, renderView);
}

Renderer::DrawLists Renderer::buildDrawLists(const Scene& scene, const RenderView& renderView)
{
	DrawLists lists;

	for (const RenderInstance& instance : scene.instances)
	{
		for (const Mesh& mesh : instance.model.get().meshes)
		{
			DrawItem item{ &mesh, instance.transform };

			item.writeOutlineStencil = instance.outlined && mesh.alphaMode != AlphaMode::AlphaBlend;

			if (item.writeOutlineStencil)
				lists.outlines.push_back(item);

			if (mesh.alphaMode == AlphaMode::AlphaBlend)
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

void Renderer::drawOpaque(const Scene& scene, const std::vector<DrawItem>& items, const RenderView& renderView)
{
	if (items.empty())	return;

	glEnable(GL_DEPTH_TEST);
	glDepthMask(GL_TRUE);

	glDisable(GL_BLEND);

	glEnable(GL_STENCIL_TEST);
	glStencilMask(0xFF);
	glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

	auto projection = renderView.projection;
	auto view = renderView.view;
	auto cameraPosition = renderView.cameraPosition;

	litShader.use();
	litShader.setMat4("projection", projection);
	litShader.setMat4("view", view);
	litShader.setVec3("cameraPosition", cameraPosition);
	litShader.setVec3("lightPosition", scene.lightPosition);

	for (const DrawItem& item : items)
	{
		glStencilFunc(GL_ALWAYS, item.writeOutlineStencil ? 1 : 0, 0xFF);
		litShader.setMat4("model", item.transform);
		applyFaceCulling(*item.mesh);
		item.mesh->Draw(litShader);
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

	auto projection = renderView.projection;
	auto view = renderView.view;

	outlineShader.use();
	outlineShader.setMat4("projection", projection);
	outlineShader.setMat4("view", view);

	for (const DrawItem& item : items)
	{
		glm::mat4 transform = glm::scale(item.transform, glm::vec3(1.05f));
		outlineShader.setMat4("model", transform);
		applyFaceCulling(*item.mesh);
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

	auto projection = renderView.projection;
	auto view = renderView.view;
	auto cameraPosition = renderView.cameraPosition;

	litShader.use();
	litShader.setMat4("projection", projection);
	litShader.setMat4("view", view);
	litShader.setVec3("cameraPosition", cameraPosition);
	litShader.setVec3("lightPosition", scene.lightPosition);

	for (const DrawItem& item : items)
	{
		litShader.setMat4("model", item.transform);
		applyFaceCulling(*item.mesh);
		item.mesh->Draw(litShader);
	}

	glDepthMask(GL_TRUE);
	glDisable(GL_BLEND);
}

void Renderer::applyFaceCulling(const Mesh& mesh)
{
	if (mesh.doubleSided)
		glDisable(GL_CULL_FACE);
	else
		glEnable(GL_CULL_FACE);
}
