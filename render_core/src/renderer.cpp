#include <renderer.h>
#include <camera.h>
#include <scene.h>

Renderer::Renderer(const std::filesystem::path& shaderDirectory)
	:litShader((shaderDirectory / "shader.vs").string(), (shaderDirectory / "model.fs").string()),
     outlineShader((shaderDirectory / "shader.vs").string(), (shaderDirectory / "outline.fs").string())
{

}

void Renderer::render(const Scene & scene, const Camera& camera, int framebufferWidth, int framebufferHeight)
{
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, framebufferWidth, framebufferHeight);

	glDepthMask(GL_TRUE);
	glStencilMask(0xFF);
	glClearColor(0.1f, 0.12f, 0.15f, 1.0f);
	glClearStencil(0);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

	const float aspect = static_cast<float>(framebufferWidth) / framebufferHeight;
	const glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), aspect, 0.1f, 100.f);
	const glm::mat4 view = camera.GetViewMatrix();

	drawOpaque(scene, camera.Position, view, projection);
	drawOutlines(scene, view, projection);
}

void Renderer::drawOpaque(const Scene & scene, const glm::vec3 & cameraPosition, const glm::mat4 & view, const glm::mat4 & projection)
{
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_STENCIL_TEST);
	glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

	litShader.use();
	litShader.setMat4("projection", projection);
	litShader.setMat4("view", view);
	litShader.setVec3("cameraPosition", cameraPosition);
	litShader.setVec3("lightPosition", scene.lightPosition);

	for (const RenderInstance& instance : scene.instances)
	{
		glStencilFunc(GL_ALWAYS, instance.outlined ? 1 : 0, 0xFF);
		litShader.setMat4("model", instance.transform);
		instance.model.get().Draw(litShader);
	}
}

void Renderer::drawOutlines(const Scene & scene, const glm::mat4 & view, const glm::mat4 & projection)
{
	glEnable(GL_STENCIL_TEST);
	glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
	glStencilMask(0x00);
	glDisable(GL_DEPTH_TEST);

	outlineShader.use();
	outlineShader.setMat4("projection", projection);
	outlineShader.setMat4("view", view);
	for (const RenderInstance& instance : scene.instances)
	{
		if (!instance.outlined)	continue;

		glm::mat4 transform = glm::scale(instance.transform, glm::vec3(1.05f));
		outlineShader.setMat4("model", transform);
		instance.model.get().DrawGeometry();
	}
}

